#pragma once

#include "umd_ddi.h"

namespace dxvk::umd {

inline constexpr UINT64 nativeVersions[] = {
  D3DWDDM2_7_DDI_SUPPORTED, D3DWDDM2_6_DDI_SUPPORTED, D3DWDDM2_5_DDI_SUPPORTED,
  D3DWDDM2_4_DDI_SUPPORTED, D3DWDDM2_3_DDI_SUPPORTED, D3DWDDM2_2_DDI_SUPPORTED,
  D3DWDDM2_1_DDI_SUPPORTED, D3DWDDM2_0_DDI_SUPPORTED, D3D11_1_DDI_SUPPORTED,
  D3D11_0_DDI_SUPPORTED, D3D11_0_7_DDI_SUPPORTED, D3D10_0_DDI_SUPPORTED, D3D10_0_7_DDI_SUPPORTED,
};

inline bool isD3D10Interface(UINT version) noexcept {
  return version == D3D10_0_DDI_INTERFACE_VERSION || version == D3D10_0_7_DDI_INTERFACE_VERSION;
}

inline D3D_FEATURE_LEVEL pipelineFeatureLevel(UINT flags) noexcept {
  switch (D3D11DDI_EXTRACT_3DPIPELINELEVEL_FROM_FLAGS(flags)) {
    case D3D11DDI_3DPIPELINELEVEL_10_1: return D3D_FEATURE_LEVEL_10_1;
    case D3D11DDI_3DPIPELINELEVEL_11_0: return D3D_FEATURE_LEVEL_11_0;
    case D3D11_1DDI_3DPIPELINELEVEL_11_1: return D3D_FEATURE_LEVEL_11_1;
    default: return D3D_FEATURE_LEVEL_10_0;
  }
}

inline bool supportedNativeInterface(UINT interfaceVersion, UINT version, UINT flags) noexcept {
  bool supported = false;
  for (const UINT64 entry : nativeVersions)
    if (UINT(entry >> 32) == interfaceVersion && (version >> 16) >= (UINT(entry) >> 16)) {
      supported = true;
      break;
    }
  if (!supported) return false;
  if (isD3D10Interface(interfaceVersion))
    return !(flags & ~D3D10DDI_CREATEDEVICE_FLAG_DISABLE_EXTRA_THREAD_CREATION);
  constexpr UINT allowed = D3D10DDI_CREATEDEVICE_FLAG_DISABLE_EXTRA_THREAD_CREATION
    | D3D11DDI_CREATEDEVICE_FLAG_SINGLETHREADED
    | D3D11DDI_CREATEDEVICE_FLAG_ENABLE_INCREASED_PRIORITY
    | D3D11DDI_CREATEDEVICE_FLAG_3DPIPELINESUPPORT_FULL_MASK;
  const UINT level = D3D11DDI_EXTRACT_3DPIPELINELEVEL_FROM_FLAGS(flags);
  return !(flags & ~allowed)
      && (level == D3D11DDI_3DPIPELINELEVEL_10_0
       || level == D3D11DDI_3DPIPELINELEVEL_10_1
       || level == D3D11DDI_3DPIPELINELEVEL_11_0
       || (level == D3D11_1DDI_3DPIPELINELEVEL_11_1 && interfaceVersion >= D3D11_1_DDI_INTERFACE_VERSION));
}

inline bool nativeDxgiUses1_1(UINT interfaceVersion, UINT version) noexcept {
  // DXGI's table revision is carried in the lower runtime-version bits, even
  // within one exact D3D device interface. The WDK macro defines its bounds.
  return IS_DXGI1_1_BASE_FUNCTIONS(interfaceVersion, version) != FALSE;
}

}
