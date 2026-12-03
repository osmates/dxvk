#include <cstring>

#include "dxvk_instance.h"
#include "dxvk_umd_exts.h"

namespace dxvk {

  DxvkUMDExts DxvkUMDExts::s_instance;

  std::string_view DxvkUMDExts::getName() {
    return "D3D11 UMD";
  }


  DxvkExtensionList DxvkUMDExts::getInstanceExtensions() {
    return DxvkExtensionList();
  }


  DxvkExtensionList DxvkUMDExts::getDeviceExtensions(
          uint32_t      adapterId) {
    std::lock_guard<dxvk::mutex> lock(m_mutex);
    DxvkExtensionList names;

    // Providers' extensions reach vkCreateDevice unchecked, and a device without this one fails to create with it.
    if (adapterId < m_drmFormatModifier.size() && m_drmFormatModifier[adapterId])
      names.push_back(vk::makeExtension(VK_EXT_IMAGE_DRM_FORMAT_MODIFIER_EXTENSION_NAME));

    return names;
  }


  void DxvkUMDExts::initInstanceExtensions() {

  }


  void DxvkUMDExts::initDeviceExtensions(
    const DxvkInstance* instance) {
    std::lock_guard<dxvk::mutex> lock(m_mutex);
    auto vki = instance->vki();
    m_drmFormatModifier.clear();

    for (uint32_t i = 0; instance->enumAdapters(i) != nullptr; i++) {
      VkPhysicalDevice adapter = instance->enumAdapters(i)->handle();
      uint32_t count = 0;
      vki->vkEnumerateDeviceExtensionProperties(adapter, nullptr, &count, nullptr);
      std::vector<VkExtensionProperties> extensions(count);
      vki->vkEnumerateDeviceExtensionProperties(adapter, nullptr, &count, extensions.data());

      bool found = false;
      for (uint32_t j = 0; j < count && !found; j++)
        found = !std::strcmp(extensions[j].extensionName, VK_EXT_IMAGE_DRM_FORMAT_MODIFIER_EXTENSION_NAME);

      if (!found)
        Logger::info(str::format("D3D11 UMD: adapter ", i, " has no " VK_EXT_IMAGE_DRM_FORMAT_MODIFIER_EXTENSION_NAME));

      m_drmFormatModifier.push_back(found);
    }
  }

}
