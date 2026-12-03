#include "d3d11_device.h"
#include "d3d11_texture.h"

#include "../dxgi/dxgi_factory.h"

#include "d3d11_umd.h"

using namespace dxvk;

extern "C" {

  HRESULT STDMETHODCALLTYPE DXVKUmdCreateFactory(
          PFN_vkGetInstanceProcAddr loaderProc,
          VkInstance                instance,
          UINT                      extensionCount,
    const char* const*              ppExtensionNames,
          REFIID                    riid,
          void**                    ppFactory) {
    InitReturnPtr(ppFactory);

    if (!loaderProc || !instance || !ppFactory || (extensionCount && !ppExtensionNames))
      return E_INVALIDARG;

    try {
      DxvkInstanceImportInfo importInfo = { };
      importInfo.loaderProc     = loaderProc;
      importInfo.instance       = instance;
      importInfo.extensionCount = extensionCount;
      importInfo.extensionNames = const_cast<const char**>(ppExtensionNames);

      Com<DxgiFactory> factory = new DxgiFactory(importInfo, 0);
      return factory->QueryInterface(riid, ppFactory);
    } catch (const DxvkError& e) {
      Logger::err(e.message());
      return E_FAIL;
    }
  }


  HRESULT STDMETHODCALLTYPE DXVKUmdCreateTexture2D(
          ID3D11Device*             pDevice,
    const D3D11_TEXTURE2D_DESC1*    pDesc,
    const D3D11_SUBRESOURCE_DATA*   pInitialData,
          UINT                      Flags,
          ID3D11Texture2D1**        ppTexture) {
    InitReturnPtr(ppTexture);

    if (!pDevice || !pDesc || !ppTexture
     || (Flags & ~(DXVK_UMD_TEXTURE_LINEAR | DXVK_UMD_TEXTURE_IMPORT))
     || ((Flags & DXVK_UMD_TEXTURE_IMPORT) && pInitialData))
      return E_INVALIDARG;

    Com<ID3D11Device5> device5;

    if (FAILED(pDevice->QueryInterface(__uuidof(ID3D11Device5), reinterpret_cast<void**>(&device5))))
      return E_INVALIDARG;

    D3D11_COMMON_TEXTURE_DESC desc;
    desc.Width          = pDesc->Width;
    desc.Height         = pDesc->Height;
    desc.Depth          = 1;
    desc.MipLevels      = pDesc->MipLevels;
    desc.ArraySize      = pDesc->ArraySize;
    desc.Format         = pDesc->Format;
    desc.SampleDesc     = pDesc->SampleDesc;
    desc.Usage          = pDesc->Usage;
    desc.BindFlags      = pDesc->BindFlags;
    desc.CPUAccessFlags = pDesc->CPUAccessFlags;
    desc.MiscFlags      = pDesc->MiscFlags;
    desc.TextureLayout  = pDesc->TextureLayout;

    HRESULT hr = D3D11CommonTexture::NormalizeTextureProperties(&desc);

    if (FAILED(hr))
      return hr;

    // Row-major with bind flags is refused above for apps, but a driver's
    // scanout surface is a render target that the display reads linearly.
    if (Flags & DXVK_UMD_TEXTURE_LINEAR) {
      if (desc.MipLevels != 1 || desc.ArraySize != 1 || desc.SampleDesc.Count != 1)
        return E_INVALIDARG;

      desc.TextureLayout = D3D11_TEXTURE_LAYOUT_ROW_MAJOR;
    }

    HANDLE sharedHandle = nullptr;

    if (Flags & DXVK_UMD_TEXTURE_IMPORT) {
      if (!(desc.MiscFlags & D3D11_RESOURCE_MISC_SHARED))
        return E_INVALIDARG;

      // The driver's vkAllocateMemory chains the memory to import; the handle only
      // selects DXVK's import path and never reaches a kernel call.
      sharedHandle = reinterpret_cast<HANDLE>(uintptr_t(1u));
    }

    try {
      D3D11Device* device = static_cast<D3D11Device*>(device5.ptr());
      Com<D3D11Texture2D> texture = new D3D11Texture2D(device, &desc, nullptr, sharedHandle);

      if (!(Flags & DXVK_UMD_TEXTURE_IMPORT))
        device->InitUmdTexture(texture->GetCommonTexture(), pInitialData);

      *ppTexture = texture.ref();
      return S_OK;
    } catch (const DxvkError& e) {
      Logger::err(e.message());
      return E_INVALIDARG;
    }
  }

}
