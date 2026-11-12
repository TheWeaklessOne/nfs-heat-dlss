/* MIT. Own GPU data only; no game, capture, loader or runtime patching. */
#define COBJMACROS
#include <windows.h>
#include <d3d11_1.h>
#include <dxgi.h>
#include <stdio.h>

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
    ID3D11Device *device = NULL;
    ID3D11DeviceContext *context = NULL;
    ID3D11Device1 *device1 = NULL;
    ID3DDeviceContextState *state = NULL;
    const D3D_FEATURE_LEVEL requested = D3D_FEATURE_LEVEL_11_0;
    D3D_FEATURE_LEVEL level = 0;
    HRESULT hr = D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0,
        &requested, 1, D3D11_SDK_VERSION, &device, &level, &context);
    printf("D3D11CreateDevice=%08lx\n", (unsigned long)hr);
    if (FAILED(hr)) return 1;
    ID3D11Texture2D *target = NULL, *staging = NULL;
    ID3D11RenderTargetView *view = NULL;
    D3D11_TEXTURE2D_DESC desc = {0};
    desc.Width = 64; desc.Height = 32; desc.MipLevels = desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; desc.SampleDesc.Count = 1;
    desc.BindFlags = D3D11_BIND_RENDER_TARGET;
    hr = ID3D11Device_CreateTexture2D(device, &desc, NULL, &target);
    if (FAILED(hr)) return 2;
    hr = ID3D11Device_CreateRenderTargetView(device, (ID3D11Resource *)target, NULL, &view);
    if (FAILED(hr)) return 3;
    const float color[] = {1, 0, 0, 1};
    ID3D11DeviceContext_ClearRenderTargetView(context, view, color);
    desc.BindFlags = 0; desc.Usage = D3D11_USAGE_STAGING; desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    hr = ID3D11Device_CreateTexture2D(device, &desc, NULL, &staging);
    if (FAILED(hr)) return 4;
    ID3D11DeviceContext_CopyResource(context, (ID3D11Resource *)staging, (ID3D11Resource *)target);
    D3D11_MAPPED_SUBRESOURCE mapped = {0};
    hr = ID3D11DeviceContext_Map(context, (ID3D11Resource *)staging, 0, D3D11_MAP_READ, 0, &mapped);
    if (FAILED(hr)) return 5;
    unsigned errors = 0;
    for (unsigned y = 0; y < 32; ++y) for (unsigned x = 0; x < 64; ++x) {
        unsigned char *p = (unsigned char *)mapped.pData + y * mapped.RowPitch + x * 4;
        if (p[0] != 255 || p[1] != 0 || p[2] != 0 || p[3] != 255) ++errors;
    }
    ID3D11DeviceContext_Unmap(context, (ID3D11Resource *)staging, 0);
    printf("GPU clear/copy/readback pixels=2048 errors=%u\n", errors);
    hr = ID3D11Device_QueryInterface(device, &IID_ID3D11Device1, (void **)&device1);
    printf("Query ID3D11Device1=%08lx\n", (unsigned long)hr);
    if (FAILED(hr)) return 6;
    hr = ID3D11Device1_CreateDeviceContextState(device1, 0, &level, 1,
        D3D11_SDK_VERSION, &IID_ID3D11Device1, NULL, &state);
    printf("Bridge CreateDeviceContextState=%08lx state=%d\n", (unsigned long)hr, state != NULL);
    if (state) ID3DDeviceContextState_Release(state);
    ID3D11Device1_Release(device1);
    ID3D11RenderTargetView_Release(view); ID3D11Texture2D_Release(staging);
    ID3D11Texture2D_Release(target); ID3D11DeviceContext_Release(context); ID3D11Device_Release(device);
    return errors ? 7 : (FAILED(hr) ? 8 : 0);
}
