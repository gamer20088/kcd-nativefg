// Offline profile of the 1440p HUD-less + UIAlpha handoff (no swap chain, game, or FG inference).
// Each sample drains both queues to isolate the handoff. This does not model overlapped gameplay.
// Run from an x64 developer prompt:
//   cl /nologo /O2 /EHsc /std:c++20 /DNOMINMAX tests\encore_bridge_profile.cpp /link d3d11.lib d3d12.lib dxgi.lib
//   encore_bridge_profile.exe
#include <d3d11_4.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <wrl/client.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>

using Microsoft::WRL::ComPtr;
using Clock = std::chrono::steady_clock;
constexpr unsigned width = 2560, height = 1440;

static void check(HRESULT hr) {
    if (FAILED(hr)) {
        std::fprintf(stderr, "HRESULT %08lx\n", hr);
        std::exit(1);
    }
}

int main() {
    ComPtr<IDXGIFactory4> factory;
    ComPtr<IDXGIAdapter1> adapter;
    check(CreateDXGIFactory1(IID_PPV_ARGS(&factory)));
    check(factory->EnumAdapters1(0, &adapter));
    DXGI_ADAPTER_DESC1 adapter_desc{};
    check(adapter->GetDesc1(&adapter_desc));
    std::printf("Adapter: %ls\n", adapter_desc.Description);

    ComPtr<ID3D11Device> dev11;
    ComPtr<ID3D11Device5> modern11;
    ComPtr<ID3D11DeviceContext> context;
    ComPtr<ID3D11DeviceContext4> context4;
    check(D3D11CreateDevice(adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr, 0, nullptr, 0,
                            D3D11_SDK_VERSION, &dev11, nullptr, &context));
    check(dev11.As(&modern11));
    check(context.As(&context4));
    ComPtr<ID3D12Device> dev12;
    check(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev12)));
    D3D12_COMMAND_QUEUE_DESC queue_desc{};
    ComPtr<ID3D12CommandQueue> queue;
    check(dev12->CreateCommandQueue(&queue_desc, IID_PPV_ARGS(&queue)));

    ComPtr<ID3D12Fence> ready12, drained;
    ComPtr<ID3D11Fence> ready11;
    check(dev12->CreateFence(0, D3D12_FENCE_FLAG_SHARED, IID_PPV_ARGS(&ready12)));
    check(dev12->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&drained)));
    HANDLE shared = nullptr;
    check(dev12->CreateSharedHandle(ready12.Get(), nullptr, GENERIC_ALL, nullptr, &shared));
    check(modern11->OpenSharedFence(shared, IID_PPV_ARGS(&ready11)));
    CloseHandle(shared);
    HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!event) return 1;

    auto make_textures = [&](DXGI_FORMAT format, unsigned bytes, ComPtr<ID3D11Texture2D>& src,
                             ComPtr<ID3D11Texture2D>& dst) {
        D3D12_HEAP_PROPERTIES heap{};
        heap.Type = D3D12_HEAP_TYPE_DEFAULT;
        D3D12_RESOURCE_DESC tex{};
        tex.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        tex.Width = width;
        tex.Height = height;
        tex.DepthOrArraySize = tex.MipLevels = 1;
        tex.Format = format;
        tex.SampleDesc.Count = 1;
        tex.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET | D3D12_RESOURCE_FLAG_ALLOW_SIMULTANEOUS_ACCESS;
        ComPtr<ID3D12Resource> backing;
        check(dev12->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_SHARED, &tex, D3D12_RESOURCE_STATE_COMMON,
                                             nullptr, IID_PPV_ARGS(&backing)));
        HANDLE handle = nullptr;
        check(dev12->CreateSharedHandle(backing.Get(), nullptr, GENERIC_ALL, nullptr, &handle));
        check(modern11->OpenSharedResource1(handle, IID_PPV_ARGS(&dst)));
        CloseHandle(handle);
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = width;
        desc.Height = height;
        desc.MipLevels = desc.ArraySize = 1;
        desc.Format = format;
        desc.SampleDesc.Count = 1;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        std::vector<unsigned char> pixels(width * height * bytes, 123);
        D3D11_SUBRESOURCE_DATA init{pixels.data(), width * bytes, 0};
        check(dev11->CreateTexture2D(&desc, &init, &src));
    };
    ComPtr<ID3D11Texture2D> color_src, color_dst, alpha_src, alpha_dst;
    make_textures(DXGI_FORMAT_R8G8B8A8_UNORM, 4, color_src, color_dst);
    make_textures(DXGI_FORMAT_R8_UNORM, 1, alpha_src, alpha_dst);

    auto us = [](auto a, auto b) { return std::chrono::duration<double, std::micro>(b - a).count(); };
    std::vector<double> cpu_flush, handoff, handoff_without_flush;
    unsigned unsent = 0;
    for (UINT64 frame = 1; frame <= 520; ++frame) {
        const bool withhold_flush = (frame % 2) == 0;
        const auto begin = Clock::now();
        context->CopyResource(color_dst.Get(), color_src.Get());
        context->CopyResource(alpha_dst.Get(), alpha_src.Get());
        check(context4->Signal(ready11.Get(), frame));
        const auto flush_at = Clock::now();
        if (!withhold_flush)
            context->Flush();
        const auto flush_end = Clock::now();
        if (ready12->GetCompletedValue() < frame)
            check(queue->Wait(ready12.Get(), frame));
        check(queue->Signal(drained.Get(), frame));
        check(drained->SetEventOnCompletion(frame, event));
        DWORD result = WaitForSingleObject(event, withhold_flush ? 20 : 2000);
        if (withhold_flush && result == WAIT_TIMEOUT) {
            ++unsent;
            context->Flush();
            result = WaitForSingleObject(event, 2000);
        }
        if (result != WAIT_OBJECT_0) {
            std::fprintf(stderr, "D3D12 consumer did not complete frame %llu (wait result %lu)\n", frame, result);
            CloseHandle(event);
            return 2;
        }
        if (frame > 40) {
            if (withhold_flush)
                handoff_without_flush.push_back(us(begin, Clock::now()));
            else {
                cpu_flush.push_back(us(flush_at, flush_end));
                handoff.push_back(us(begin, Clock::now()));
            }
        }
    }
    auto report = [](const char* label, std::vector<double>& v) {
        std::sort(v.begin(), v.end());
        std::printf("%s: median %.1f us, p95 %.1f us (%zu isolated samples)\n",
                    label, v[v.size() / 2], v[v.size() * 95 / 100], v.size());
    };
    report("CPU inside D3D11 Flush", cpu_flush);
    report("Total submit-to-D3D12-completion, includes event wakeup", handoff);
    report("Total handoff without explicit Flush, includes event wakeup", handoff_without_flush);
    std::printf("Completed only after explicit Flush: %u / 260 (20 ms timeout)\n", unsent);
    CloseHandle(event);
}
