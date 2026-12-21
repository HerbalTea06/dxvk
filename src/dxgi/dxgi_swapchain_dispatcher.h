/* Dispatch swap-chain calls through ARM64EC-compatible COM entry points. */
#pragma once

#include "dxgi_swapchain.h"

namespace dxvk {

class DxgiSwapChainDispatcher : public IDXGISwapChain4 {

public:
    DxgiSwapChainDispatcher(_In_ IDXGISwapChain4 *pDispatch, _In_ IUnknown *pDevice)
        : mpDevice(pDevice), mpDispatch(pDispatch)
    {
    }

    virtual ~DxgiSwapChainDispatcher()
    {
    }

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    ULONG STDMETHODCALLTYPE
    AddRef();

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    ULONG STDMETHODCALLTYPE
    Release();

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    QueryInterface(
        _In_ REFIID       riid,
        _COM_Outptr_ void **ppvObject
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    GetPrivateData(
        _In_ REFGUID                            name,
        _Inout_ UINT                            *pDataSize,
        _Out_writes_bytes_opt_(*pDataSize) void *pData
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    SetPrivateData(
        _In_ REFGUID                              name,
        _In_ UINT                                 dataSize,
        _In_reads_bytes_opt_(dataSize) const void *pData
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    SetPrivateDataInterface(
        _In_ REFGUID            name,
        _In_opt_ const IUnknown *pUnknown
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    GetParent(
        _In_ REFIID       riid,
        _COM_Outptr_ void **ppParent
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    GetDevice(
        _In_ REFIID       riid,
        _COM_Outptr_ void **ppDevice
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    GetBuffer(
        _In_ UINT         buffer,
        _In_ REFIID       riid,
        _COM_Outptr_ void **ppSurface
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    UINT STDMETHODCALLTYPE
    GetCurrentBackBufferIndex() final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    GetContainingOutput(
        _COM_Outptr_ IDXGIOutput **ppOutput
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    GetDesc(
        _Out_ DXGI_SWAP_CHAIN_DESC *pDesc
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    GetDesc1(
        _Out_ DXGI_SWAP_CHAIN_DESC1 *pDesc
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    GetFullscreenState(
        _Out_opt_ BOOL               *pFullscreen,
        _COM_Outptr_opt_ IDXGIOutput **ppTarget
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    GetFullscreenDesc(
        _Out_ DXGI_SWAP_CHAIN_FULLSCREEN_DESC *pDesc
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    GetHwnd(
        _Out_ HWND *pHwnd
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    GetCoreWindow(
        _In_ REFIID       refiid,
        _COM_Outptr_ void **ppUnk
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    GetBackgroundColor(
        _Out_ DXGI_RGBA *pColor
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    GetRotation(
        _Out_ DXGI_MODE_ROTATION *pRotation
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    GetRestrictToOutput(
        _Out_ IDXGIOutput **ppRestrictToOutput
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    GetFrameStatistics(
        _Out_ DXGI_FRAME_STATISTICS *pStats
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    GetLastPresentCount(
        _Out_ UINT *pLastPresentCount
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    BOOL STDMETHODCALLTYPE
    IsTemporaryMonoSupported() final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    Present(
        _In_ UINT syncInterval,
        _In_ UINT flags
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    Present1(
        _In_ UINT                          syncInterval,
        _In_ UINT                          presentFlags,
        _In_ const DXGI_PRESENT_PARAMETERS *pPresentParameters
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    ResizeBuffers(
        _In_ UINT        bufferCount,
        _In_ UINT        width,
        _In_ UINT        height,
        _In_ DXGI_FORMAT newFormat,
        _In_ UINT        swapChainFlags
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    ResizeBuffers1(
        _In_ UINT                                   bufferCount,
        _In_ UINT                                   width,
        _In_ UINT                                   height,
        _In_ DXGI_FORMAT                            format,
        _In_ UINT                                   swapChainFlags,
        _In_reads_opt_(bufferCount) const UINT      *pCreationNodeMask,
        _In_reads_opt_(bufferCount) IUnknown *const *ppPresentQueue
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    ResizeTarget(
        _In_ const DXGI_MODE_DESC *pNewTargetParameters
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    SetFullscreenState(
        _In_ BOOL            fullscreen,
        _In_opt_ IDXGIOutput *pTarget
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    SetBackgroundColor(
        _In_ const DXGI_RGBA *pColor
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    SetRotation(
        _In_ DXGI_MODE_ROTATION rotation
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HANDLE STDMETHODCALLTYPE
    GetFrameLatencyWaitableObject() final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    GetMatrixTransform(
        _Out_ DXGI_MATRIX_3X2_F *pMatrix
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    GetMaximumFrameLatency(
        _Out_ UINT *pMaxLatency
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    GetSourceSize(
        _Out_ UINT *pWidth,
        _Out_ UINT *pHeight
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    SetMatrixTransform(
        _In_ const DXGI_MATRIX_3X2_F *pMatrix
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    SetMaximumFrameLatency(
        _In_ UINT maxLatency
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    SetSourceSize(
        _In_ UINT width,
        _In_ UINT height
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    CheckColorSpaceSupport(
        _In_ DXGI_COLOR_SPACE_TYPE colorSpace,
        _Out_ UINT                 *pColorSpaceSupport
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    SetColorSpace1(
        _In_ DXGI_COLOR_SPACE_TYPE colorSpace
        ) final;

    _IRQL_requires_(PASSIVE_LEVEL)
    DXVK_HOTPATCHABLE_ARM64EC
    HRESULT STDMETHODCALLTYPE
    SetHDRMetaData(
        _In_ DXGI_HDR_METADATA_TYPE     type,
        _In_ UINT                       size,
        _In_reads_bytes_opt_(size) void *pMetaData
        ) final;

private:
    // mpDevice is not used or reference counted, provided for compatibility with mod engines
    // which expect to find device pointer in the memory after swapchain interface.
    IUnknown *mpDevice;

    IDXGISwapChain4 *mpDispatch;
};

} // namespace dxvk
