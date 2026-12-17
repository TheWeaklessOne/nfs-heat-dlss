// Offline D3D11 WARP test for TAA input resize recovery (issue #1). No game, no NGX provider.
// Build and run: tests/resize-warp.cmd
#include "../src/native-probe/bridge-final.cpp"
#include <cstdio>
#include <map>
#include <utility>
#include <vector>

namespace resize_test {
using Microsoft::WRL::ComPtr;
int failures = 0, checks = 0;
#define EXPECT(cond) do { ++resize_test::checks; if (!(cond)) { ++resize_test::failures; \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); } } while (0)

ComPtr<ID3D11Device> device;
ComPtr<ID3D11DeviceContext1> ctx;
alignas(16) unsigned char fakeFeatureStorage[64]{};   // NVSDK_NGX_Handle is opaque; never dereferenced by the stub
NVSDK_NGX_Handle* const fakeFeature = reinterpret_cast<NVSDK_NGX_Handle*>(fakeFeatureStorage);
int releaseCalls = 0;
NVSDK_NGX_Handle* releasedHandle = nullptr;
NVSDK_NGX_Result NVSDK_CONV stubRelease(NVSDK_NGX_Handle* h) { ++releaseCalls; releasedHandle = h; return NVSDK_NGX_Result_Success; }

struct Tex { ComPtr<ID3D11Texture2D> tex; ComPtr<ID3D11ShaderResourceView> srv; };
Tex makeTex(UINT w, UINT h, DXGI_FORMAT f, unsigned fill) {
    D3D11_TEXTURE2D_DESC d{}; d.Width = w; d.Height = h; d.MipLevels = d.ArraySize = d.SampleDesc.Count = 1;
    d.Format = f; d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    std::vector<unsigned> pixels(size_t(w) * h, fill);   // every format here is 32 bits per texel
    D3D11_SUBRESOURCE_DATA init{pixels.data(), w * 4, 0};
    Tex t; HeatShadow::check(device->CreateTexture2D(&d, &init, &t.tex), "test texture");
    HeatShadow::check(device->CreateShaderResourceView(t.tex.Get(), nullptr, &t.srv), "test SRV");
    return t;
}
unsigned depthBits(UINT w, UINT h) { float v = float(w * 10000 + h) * 1e-8f; unsigned u; std::memcpy(&u, &v, 4); return u; }
struct Inputs { Tex depth, motion, color; };
Inputs& inputs(UINT w, UINT h) {
    static std::map<std::pair<UINT, UINT>, Inputs> cache;
    auto& in = cache[{w, h}];
    if (!in.color.tex) in = {makeTex(w, h, DXGI_FORMAT_R32_FLOAT, depthBits(w, h)),
                             makeTex(w, h, DXGI_FORMAT_R16G16_FLOAT, 0), makeTex(w, h, DXGI_FORMAT_R11G11B10_FLOAT, 0)};
    return in;
}
void bindInputs(ID3D11ShaderResourceView* d, ID3D11ShaderResourceView* m, ID3D11ShaderResourceView* c) {
    ctx->CSSetShaderResources(0, 1, &d); ctx->CSSetShaderResources(1, 1, &m); ctx->CSSetShaderResources(3, 1, &c);
}
void bindSize(UINT w, UINT h) { auto& in = inputs(w, h); bindInputs(in.depth.srv.Get(), in.motion.srv.Get(), in.color.srv.Get()); }

// Game-visible state that prepareTaaPass must leave untouched.
struct State {
    ComPtr<ID3D11ComputeShader> cs; ComPtr<ID3D11ShaderResourceView> srv[8]; ComPtr<ID3D11UnorderedAccessView> uav[8];
    ComPtr<ID3D11Buffer> cb[4]; UINT first[4]{}, count[4]{}; ComPtr<ID3D11SamplerState> sampler;
    ComPtr<ID3D11PixelShader> ps; ComPtr<ID3D11ShaderResourceView> psSrv; ComPtr<ID3D11RenderTargetView> rtv;
    static State take() {
        State s; ctx->CSGetShader(&s.cs, nullptr, nullptr);
        for (UINT i = 0; i < 8; ++i) { ctx->CSGetShaderResources(i, 1, &s.srv[i]); ctx->CSGetUnorderedAccessViews(i, 1, &s.uav[i]); }
        for (UINT i = 0; i < 4; ++i) ctx->CSGetConstantBuffers1(i, 1, &s.cb[i], &s.first[i], &s.count[i]);
        ctx->CSGetSamplers(0, 1, &s.sampler); ctx->PSGetShader(&s.ps, nullptr, nullptr);
        ctx->PSGetShaderResources(0, 1, &s.psSrv); ctx->OMGetRenderTargets(1, &s.rtv, nullptr);
        return s;
    }
    bool operator==(const State& o) const {
        if (cs.Get() != o.cs.Get() || sampler.Get() != o.sampler.Get() || ps.Get() != o.ps.Get() ||
            psSrv.Get() != o.psSrv.Get() || rtv.Get() != o.rtv.Get()) return false;
        for (int i = 0; i < 8; ++i) if (srv[i].Get() != o.srv[i].Get() || uav[i].Get() != o.uav[i].Get()) return false;
        for (int i = 0; i < 4; ++i) if (cb[i].Get() != o.cb[i].Get() || first[i] != o.first[i] || count[i] != o.count[i]) return false;
        return true;
    }
};

bool prepare() {
    const State before = State::take(); bool r = false;
    try { r = prepareTaaPass(ctx.Get()); }
    catch (const std::exception& e) { ++failures; std::printf("FAIL prepareTaaPass threw: %s\n", e.what()); }
    ++checks; if (!(State::take() == before)) { ++failures; std::printf("FAIL context state changed by prepareTaaPass\n"); }
    return r;
}
// Expect a run of results; also checks that no feature is released while recovery is still pending.
void expectRun(std::initializer_list<bool> want, int line) {
    int n = 0;
    for (bool w : want) {
        const int releasesBefore = releaseCalls; auto* feature = HeatShadow::instance().feature;
        const bool got = prepare(); ++n; ++checks;
        if (got != w) { ++failures; std::printf("FAIL line %d call %d: prepareTaaPass=%d expected %d\n", line, n, got, w); }
        if (!got) { EXPECT(releaseCalls == releasesBefore); EXPECT(HeatShadow::instance().feature == feature); }
    }
}
#define RUN(...) expectRun({__VA_ARGS__}, __LINE__)

// Simulate a live backend at w x h: fake NGX handle, stubbed release, warm temporal history, a real D3D surface.
void armBackend(UINT w, UINT h) {
    auto& b = HeatShadow::instance();
    b.device = device;
    if (!b.isolated) HeatShadow::check(HeatBridge::CreateIsolatedContextState(device.Get(), &b.isolated), "isolated state");
    b.width = b.outputWidth = w; b.height = b.outputHeight = h; b.ldrInput = true;
    b.feature = fakeFeature; b.release = &stubRelease; b.frames = 10;
    b.passIndex = 9; b.haveK = true; b.kNow = 42; b.displaySlot = 2;
    b.depth = b.make(DXGI_FORMAT_R32_FLOAT);
}
// Real HeatFinal::capture on the bound inputs; verifies the copied depth texture on the GPU.
bool captureAt(UINT w, UINT h) {
    auto& f = HeatFinal::instance();
    try { f.capture(ctx.Get()); }
    catch (const std::exception& e) { std::printf("  capture %ux%u threw: %s\n", w, h, e.what()); return false; }
    D3D11_TEXTURE2D_DESC d{}; f.depth->GetDesc(&d);
    if (f.width != w || f.height != h || d.Width != w || d.Height != h || !f.pending) return false;
    d.Usage = D3D11_USAGE_STAGING; d.BindFlags = 0; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Texture2D> staging; HeatShadow::check(device->CreateTexture2D(&d, nullptr, &staging), "staging");
    ctx->CopyResource(staging.Get(), f.depth.Get()); D3D11_MAPPED_SUBRESOURCE map{};
    HeatShadow::check(ctx->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &map), "map");
    const auto* row = static_cast<const unsigned*>(map.pData);
    const auto* last = reinterpret_cast<const unsigned*>(static_cast<const char*>(map.pData) + (h - 1) * map.RowPitch);
    const bool ok = row[0] == depthBits(w, h) && last[w - 1] == depthBits(w, h);
    ctx->Unmap(staging.Get(), 0);
    return ok;
}
void expectFullReset(int releasesBefore) {
    auto& b = HeatShadow::instance(); auto& f = HeatFinal::instance();
    EXPECT(releaseCalls == releasesBefore + 1); EXPECT(releasedHandle == fakeFeature);
    EXPECT(b.feature == nullptr); EXPECT(b.width == 0 && b.height == 0); EXPECT(!b.depth.texture);
    EXPECT(!b.failed);
    EXPECT(f.width == 0 && f.height == 0); EXPECT(!f.depth && !f.motion && !f.depthSrv && !f.motionSrv); EXPECT(!f.pending);
}
void expectHistoryReset(int releasesBefore, UINT w, UINT h) {
    auto& b = HeatShadow::instance(); auto& f = HeatFinal::instance();
    EXPECT(releaseCalls == releasesBefore); EXPECT(b.feature == fakeFeature);
    EXPECT(b.width == w && b.height == h); EXPECT(b.depth.texture);
    EXPECT(b.passIndex == 0); EXPECT(!b.haveK); EXPECT(b.displaySlot == -1); EXPECT(!b.failed);
    EXPECT(f.width == w && f.height == h); EXPECT(f.depth); EXPECT(!f.pending);
}

int run() {
    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0};
    ComPtr<ID3D11DeviceContext> immediate;
    HeatShadow::check(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, levels, 2, D3D11_SDK_VERSION,
                                        &device, nullptr, &immediate), "WARP device");
    HeatShadow::check(immediate.As(&ctx), "context1");

    // Game-like TAA state around the inputs: shader, t2 sentinel, UAVs u2/u3, CB0 window, sampler, PS bindings.
    const char* src = "RWTexture2D<float4> o:register(u2);[numthreads(8,8,1)]void main(uint3 p:SV_DispatchThreadID){o[p.xy]=0;}";
    ComPtr<ID3DBlob> blob, err; HeatShadow::check(D3DCompile(src, strlen(src), "taa", nullptr, nullptr, "main", "cs_5_0", 0, 0, &blob, &err), "compile");
    ComPtr<ID3D11ComputeShader> taa; HeatShadow::check(device->CreateComputeShader(blob->GetBufferPointer(), blob->GetBufferSize(), nullptr, &taa), "cs");
    ctx->CSSetShader(taa.Get(), nullptr, 0);
    auto sentinel = makeTex(4, 4, DXGI_FORMAT_R8G8B8A8_UNORM, 0xff00ff00);
    ctx->CSSetShaderResources(2, 1, sentinel.srv.GetAddressOf()); ctx->PSSetShaderResources(0, 1, sentinel.srv.GetAddressOf());
    D3D11_TEXTURE2D_DESC ud{}; ud.Width = ud.Height = 64; ud.MipLevels = ud.ArraySize = ud.SampleDesc.Count = 1;
    ud.Format = DXGI_FORMAT_R16G16B16A16_FLOAT; ud.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
    ComPtr<ID3D11Texture2D> ut[2]; ComPtr<ID3D11UnorderedAccessView> uav[2];
    for (int i = 0; i < 2; ++i) { HeatShadow::check(device->CreateTexture2D(&ud, nullptr, &ut[i]), "uav tex");
        HeatShadow::check(device->CreateUnorderedAccessView(ut[i].Get(), nullptr, &uav[i]), "uav"); }
    ID3D11UnorderedAccessView* uavs[] = {uav[0].Get(), uav[1].Get()};
    ctx->CSSetUnorderedAccessViews(2, 2, uavs, nullptr);
    ud.Format = DXGI_FORMAT_R10G10B10A2_UNORM; ud.BindFlags = D3D11_BIND_RENDER_TARGET;
    ComPtr<ID3D11Texture2D> rt; HeatShadow::check(device->CreateTexture2D(&ud, nullptr, &rt), "rt tex");
    ComPtr<ID3D11RenderTargetView> rtv; HeatShadow::check(device->CreateRenderTargetView(rt.Get(), nullptr, &rtv), "rtv");
    ctx->OMSetRenderTargets(1, rtv.GetAddressOf(), nullptr);
    D3D11_BUFFER_DESC bd{}; bd.ByteWidth = 1024; bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    ComPtr<ID3D11Buffer> cb; HeatShadow::check(device->CreateBuffer(&bd, nullptr, &cb), "cb");
    UINT first = 16, count = 32; ctx->CSSetConstantBuffers1(0, 1, cb.GetAddressOf(), &first, &count);
    D3D11_SAMPLER_DESC sd{}; sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT; sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.ComparisonFunc = D3D11_COMPARISON_NEVER; sd.MaxLOD = D3D11_FLOAT32_MAX;
    ComPtr<ID3D11SamplerState> sampler; HeatShadow::check(device->CreateSamplerState(&sd, &sampler), "sampler");
    ctx->CSSetSamplers(0, 1, sampler.GetAddressOf());

    constexpr UINT AW = 1280, AH = 720, BW = 1920, BH = 1080, CW = 2560, CH = 1440;
    std::puts("[1] first valid startup");
    bindSize(AW, AH); RUN(true);
    EXPECT(captureAt(AW, AH)); armBackend(AW, AH); RUN(true, true, true);
    EXPECT(releaseCalls == 0 && HeatShadow::instance().passIndex == 9);

    std::puts("[2] baseline: without recovery capture rejects a new size");
    bindSize(BW, BH); { bool threw = false; try { HeatFinal::instance().capture(ctx.Get()); } catch (const std::exception&) { threw = true; } EXPECT(threw); }

    std::puts("[3] real resize 1280x720 -> 1920x1080 (Alt+Tab / mode change)");
    bindSize(AW, AH); EXPECT(captureAt(AW, AH)); bindSize(BW, BH);
    { int r = releaseCalls; RUN(false, false, true); expectFullReset(r); }
    EXPECT(captureAt(BW, BH)); armBackend(BW, BH); RUN(true, true);

    std::puts("[4] transient other size, back to original: keep feature, reset history");
    { int r = releaseCalls; bindSize(CW, CH); RUN(false, false); bindSize(BW, BH); RUN(false, false, true);
      expectHistoryReset(r, BW, BH); }
    EXPECT(captureAt(BW, BH)); armBackend(BW, BH);

    std::puts("[5] interrupted stabilization restarts the count");
    { int r = releaseCalls; bindSize(CW, CH); RUN(false, false); bindSize(BW, BH); RUN(false); bindSize(CW, CH); RUN(false, false, true);
      expectFullReset(r); }
    EXPECT(captureAt(CW, CH)); armBackend(CW, CH);

    std::puts("[6] missing input");
    { int r = releaseCalls; auto& in = inputs(CW, CH);
      bindInputs(in.depth.srv.Get(), nullptr, in.color.srv.Get()); RUN(false, false);
      bindInputs(nullptr, nullptr, nullptr); RUN(false);
      bindSize(CW, CH); RUN(false, false, true); expectHistoryReset(r, CW, CH); }
    EXPECT(captureAt(CW, CH)); armBackend(CW, CH);

    std::puts("[7] mixed input sizes");
    { int r = releaseCalls; auto& a = inputs(AW, AH); auto& c = inputs(CW, CH);
      bindInputs(a.depth.srv.Get(), c.motion.srv.Get(), c.color.srv.Get()); RUN(false);
      bindInputs(c.depth.srv.Get(), a.motion.srv.Get(), c.color.srv.Get()); RUN(false);
      bindInputs(c.depth.srv.Get(), c.motion.srv.Get(), a.color.srv.Get()); RUN(false);
      bindSize(CW, CH); RUN(false, false, true); expectHistoryReset(r, CW, CH); }
    EXPECT(captureAt(CW, CH)); armBackend(CW, CH);

    std::puts("[8] size bounds 64..4096");
    { int r = releaseCalls; bindSize(32, 32); RUN(false, false, false); bindSize(4100, 64); RUN(false, false, false);
      bindSize(CW, CH); RUN(false, false, true); expectHistoryReset(r, CW, CH); }
    EXPECT(captureAt(CW, CH)); armBackend(CW, CH);
    { int r = releaseCalls; bindSize(64, 64); RUN(false, false, true); expectFullReset(r); EXPECT(captureAt(64, 64)); armBackend(64, 64); }
    { int r = releaseCalls; bindSize(4096, 64); RUN(false, false, true); expectFullReset(r); EXPECT(captureAt(4096, 64)); armBackend(4096, 64); }

    std::puts("[9] missing input during a real resize restarts the count");
    { int r = releaseCalls; bindSize(AW, AH); RUN(false, false); bindInputs(nullptr, nullptr, nullptr); RUN(false);
      bindSize(AW, AH); RUN(false, false, true); expectFullReset(r); EXPECT(captureAt(AW, AH)); armBackend(AW, AH); RUN(true); }

    std::puts("[10] resized final output with unchanged inputs and F10 off");
    { auto& b = HeatShadow::instance(); int r = releaseCalls;
      bool resized = false;
      try { b.run(ctx.Get(), L"", BW, BH, true); }
      catch (const HeatShadow::FrameUnavailable& e) { resized = true; pauseTaa(e.what()); }
      EXPECT(resized && b.outputChanged);
      g_showDlss.store(false); RUN(false, false, true); expectFullReset(r);
      EXPECT(!g_showDlss.load() && !b.outputChanged); }

    std::printf("%s: %d checks, %d failures\n", failures ? "FAILED" : "PASSED", checks, failures);
    return failures ? 1 : 0;
}
} // namespace resize_test

int main() {
    try { return resize_test::run(); }
    catch (const std::exception& e) { std::printf("FATAL %s\n", e.what()); return 2; }
}
