/* Load the application-local Turnip ICD or the platform Vulkan loader. */
#include <tuple>
#include <cstring>
#include <cwchar>

#include "vulkan_loader.h"

#include "../util/log/log.h"

#include "../util/util_string.h"
#include "../util/util_win32_compat.h"

#ifdef _WIN32
#include <vulkan/vk_icd.h>
#endif

namespace dxvk::vk {

#ifdef _WIN32
    extern "C" IMAGE_DOS_HEADER __ImageBase;

    _IRQL_requires_(PASSIVE_LEVEL)
    static std::pair<HMODULE, PFN_vkGetInstanceProcAddr>
    DxvkLoadTurnip()
    {
        WCHAR                                      path[32768];
        WCHAR                                     *pFileName;
        HMODULE                                    hModule;
        PFN_vkGetInstanceProcAddr                   pGetInstanceProcAddr;
        PFN_vk_icdNegotiateLoaderICDInterfaceVersion pNegotiate;
        DWORD                                      pathLength;
        UINT32                                     version;
        VkResult                                   result;
        static CONST WCHAR                         FILE_NAME[] = L"vulkan_freedreno.dll";

        pathLength = GetModuleFileNameW(reinterpret_cast<HMODULE>(&__ImageBase), path, std::size(path));
        if (!pathLength ||
            pathLength >= std::size(path)) {
            return {};
        }

        pFileName = wcsrchr(path, L'\\');
        if (!pFileName) {
            return {};
        }

        ++pFileName;
        if (std::size(FILE_NAME) > std::size(path) - (pFileName - path)) {
            return {};
        }

        std::memcpy(pFileName, FILE_NAME, sizeof(FILE_NAME));
        hModule = LoadLibraryExW(path, nullptr,
            LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!hModule) {
            return {};
        }

        pNegotiate = reinterpret_cast<PFN_vk_icdNegotiateLoaderICDInterfaceVersion>(
            GetProcAddress(hModule, "vk_icdNegotiateLoaderICDInterfaceVersion"));
        pGetInstanceProcAddr = reinterpret_cast<PFN_vkGetInstanceProcAddr>(
            GetProcAddress(hModule, "vk_icdGetInstanceProcAddr"));
        if (!pNegotiate ||
            !pGetInstanceProcAddr) {
            Logger::err(str::format("Turnip ICD: step=exports error=", GetLastError()));
            FreeLibrary(hModule);
            return {};
        }

        // ICD interface v4 supplies the Win32 surface ABI for direct dispatch.
        version = CURRENT_LOADER_ICD_INTERFACE_VERSION;
        result = pNegotiate(&version);
        if (result != VK_SUCCESS ||
            version < 4) {
            Logger::err(str::format("Turnip ICD: step=negotiate result=", result, " version=", version));
            FreeLibrary(hModule);
            return {};
        }

        Logger::info(str::format("Vulkan: Using application-local Turnip ICD, interface version ", version));
        return {hModule, pGetInstanceProcAddr};
    }
#endif

  static std::pair<HMODULE, PFN_vkGetInstanceProcAddr> loadVulkanLibrary() {
    static const std::array dllNames = {
#ifdef _WIN32
      "winevulkan.dll",
      "vulkan-1.dll",
#elif defined(__APPLE__)
      "libvulkan.1.dylib",
      "libvulkan.dylib",
#else
      "libvulkan.so",
      "libvulkan.so.1",
#endif
    };

    for (auto dllName : dllNames) {
      HMODULE library = LoadLibraryA(dllName);

      if (!library)
        continue;

      auto proc = GetProcAddress(library, "vkGetInstanceProcAddr");

      if (!proc) {
        FreeLibrary(library);
        continue;
      }

      Logger::info(str::format("Vulkan: Found vkGetInstanceProcAddr in ", dllName, " @ 0x", std::hex, reinterpret_cast<uintptr_t>(proc)));
      return std::make_pair(library, reinterpret_cast<PFN_vkGetInstanceProcAddr>(proc));
    }

    Logger::err("Vulkan: vkGetInstanceProcAddr not found");
    return { };
  }

    LibraryLoader::LibraryLoader()
    {
#ifdef _WIN32
        std::tie(m_library, m_getInstanceProcAddr) = DxvkLoadTurnip();
        if (m_getInstanceProcAddr) {
            return;
        }
#endif

        std::tie(m_library, m_getInstanceProcAddr) = loadVulkanLibrary();
    }

  LibraryLoader::LibraryLoader(PFN_vkGetInstanceProcAddr loaderProc, HMODULE ownedModule) {
    m_library = ownedModule;
    m_getInstanceProcAddr = loaderProc;
  }

  LibraryLoader::~LibraryLoader() {
    if (m_library)
      FreeLibrary(m_library);
  }

  PFN_vkVoidFunction LibraryLoader::sym(VkInstance instance, const char* name) const {
    return m_getInstanceProcAddr(instance, name);
  }

  PFN_vkVoidFunction LibraryLoader::sym(const char* name) const {
    return sym(nullptr, name);
  }

  
  InstanceLoader::InstanceLoader(const Rc<LibraryLoader>& library, bool owned, VkInstance instance)
  : m_library(library), m_instance(instance), m_owned(owned) { }
  
  
  PFN_vkVoidFunction InstanceLoader::sym(const char* name) const {
    return m_library->sym(m_instance, name);
  }
  
  
  DeviceLoader::DeviceLoader(const Rc<InstanceLoader>& library, bool owned, VkDevice device)
  : m_library(library)
  , m_getDeviceProcAddr(reinterpret_cast<PFN_vkGetDeviceProcAddr>(
      m_library->sym("vkGetDeviceProcAddr"))),
    m_device(device), m_owned(owned) { }
  
  
  PFN_vkVoidFunction DeviceLoader::sym(const char* name) const {
    return m_getDeviceProcAddr(m_device, name);
  }
  
  
  LibraryFn::LibraryFn() { }
  LibraryFn::LibraryFn(PFN_vkGetInstanceProcAddr loaderProc, HMODULE ownedModule)
  : LibraryLoader(loaderProc, ownedModule) { }
  LibraryFn::~LibraryFn() { }
  
  
  InstanceFn::InstanceFn(const Rc<LibraryLoader>& library, bool owned, VkInstance instance)
  : InstanceLoader(library, owned, instance) { }
  InstanceFn::~InstanceFn() {
    if (m_owned)
      this->vkDestroyInstance(m_instance, nullptr);
  }
  
  
  DeviceFn::DeviceFn(const Rc<InstanceLoader>& library, bool owned, VkDevice device)
  : DeviceLoader(library, owned, device) { }
  DeviceFn::~DeviceFn() {
    if (m_owned)
      this->vkDestroyDevice(m_device, nullptr);
  }
  
}
