/* MIT. Check the DX11 -> DX12 prerequisite used by OptiScaler/XeFG. */
#define WIDL_C_INLINE_WRAPPERS
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <d3d11_1.h>
#include <d3d12.h>
#include <dxgi1_2.h>
#include <stdio.h>

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
    ID3D11Device *d11 = NULL;
    ID3D11DeviceContext *c11 = NULL;
    const D3D_FEATURE_LEVEL request = D3D_FEATURE_LEVEL_11_0;
    D3D_FEATURE_LEVEL chosen = 0;
    HRESULT hr = D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0,
        &request, 1, D3D11_SDK_VERSION, &d11, &chosen, &c11);
    printf("D3D11CreateDevice=%08lx\n", (unsigned long)hr);
    if (FAILED(hr)) return 1;
    IDXGIDevice *dxgi = NULL; IDXGIAdapter *adapter = NULL;
    hr = ID3D11Device_QueryInterface(d11, &IID_IDXGIDevice, (void **)&dxgi);
    if (FAILED(hr)) return 2;
    hr = IDXGIDevice_GetAdapter(dxgi, &adapter);
    if (FAILED(hr)) return 3;
    ID3D12Device *d12 = NULL;
    hr = D3D12CreateDevice((IUnknown *)adapter, request, &IID_ID3D12Device, (void **)&d12);
    printf("D3D12CreateDevice(same adapter)=%08lx\n", (unsigned long)hr);
    if (FAILED(hr)) return 4;
    unsigned failures = 0;
    for (unsigned nt = 0; nt < 2; ++nt) {
        D3D11_TEXTURE2D_DESC desc = {0};
        desc.Width = 64; desc.Height = 32; desc.MipLevels = desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT; desc.SampleDesc.Count = 1;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;
        desc.MiscFlags = D3D11_RESOURCE_MISC_SHARED | (nt ? D3D11_RESOURCE_MISC_SHARED_NTHANDLE : 0);
        ID3D11Texture2D *texture = NULL; IDXGIResource1 *resource = NULL;
        HANDLE shared = NULL; ID3D12Resource *opened = NULL;
        hr = ID3D11Device_CreateTexture2D(d11, &desc, NULL, &texture);
        printf("shared texture (%s)=%08lx\n", nt ? "NT" : "legacy", (unsigned long)hr);
        if (SUCCEEDED(hr)) hr = ID3D11Texture2D_QueryInterface(texture, &IID_IDXGIResource1, (void **)&resource);
        if (SUCCEEDED(hr)) hr = nt
            ? IDXGIResource1_CreateSharedHandle(resource, NULL, DXGI_SHARED_RESOURCE_READ | DXGI_SHARED_RESOURCE_WRITE, NULL, &shared)
            : IDXGIResource1_GetSharedHandle(resource, &shared);
        printf("shared handle (%s)=%08lx valid=%d\n", nt ? "NT" : "legacy", (unsigned long)hr, shared != NULL);
        if (SUCCEEDED(hr) && shared) {
            hr = ID3D12Device_OpenSharedHandle(d12, shared, &IID_ID3D12Resource, (void **)&opened);
            printf("D3D12 OpenSharedHandle (%s)=%08lx resource=%d\n", nt ? "NT" : "legacy", (unsigned long)hr, opened != NULL);
        }
        if (FAILED(hr) || !opened) ++failures;
        if (opened) ID3D12Resource_Release(opened);
        if (nt && shared) CloseHandle(shared);
        if (resource) IDXGIResource1_Release(resource);
        if (texture) ID3D11Texture2D_Release(texture);
    }
    ID3D12Device_Release(d12); IDXGIAdapter_Release(adapter); IDXGIDevice_Release(dxgi);
    ID3D11DeviceContext_Release(c11); ID3D11Device_Release(d11);
    return failures ? 5 : 0;
}
