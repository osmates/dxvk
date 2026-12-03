#pragma once

#include <d3d11_4.h>
#include <dxgi1_6.h>

#include <vulkan/vulkan.h>

// For a Direct3D user-mode driver built with -Dumd=true: the driver makes the Vulkan instance with what its ICD
// needs from the D3D runtime, and DXVK takes it over.

#ifdef __cplusplus
extern "C" {
#endif

// Linear tiling, for a surface the display reads row by row.
#define DXVK_UMD_TEXTURE_LINEAR 0x1u
// Memory the driver imports in its vkAllocateMemory; needs D3D11_RESOURCE_MISC_SHARED.
#define DXVK_UMD_TEXTURE_IMPORT 0x2u

// The instance stays the driver's: DXVK never destroys it.
HRESULT STDMETHODCALLTYPE DXVKUmdCreateFactory(
        PFN_vkGetInstanceProcAddr loaderProc,
        VkInstance                instance,
        UINT                      extensionCount,
  const char* const*              ppExtensionNames,
        REFIID                    riid,
        void**                    ppFactory);

// pInitialData is for a texture DXVK fills; an import takes the other process's content and none.
HRESULT STDMETHODCALLTYPE DXVKUmdCreateTexture2D(
        ID3D11Device*             pDevice,
  const D3D11_TEXTURE2D_DESC1*    pDesc,
  const D3D11_SUBRESOURCE_DATA*   pInitialData,
        UINT                      Flags,
        ID3D11Texture2D1**        ppTexture);

#ifdef __cplusplus
}
#endif
