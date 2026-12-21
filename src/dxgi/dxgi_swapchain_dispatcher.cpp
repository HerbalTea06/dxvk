/* Forward swap-chain calls while preserving the ARM64EC patchable entry points. */
#include "dxgi_swapchain_dispatcher.h"

namespace dxvk {

_Use_decl_annotations_
ULONG STDMETHODCALLTYPE
DxgiSwapChainDispatcher::AddRef()
{
    if (likely(mpDispatch != nullptr))
        return mpDispatch->AddRef();

    return 0;
}

_Use_decl_annotations_
ULONG STDMETHODCALLTYPE
DxgiSwapChainDispatcher::Release()
{
    ULONG refCount;

    if (likely(mpDispatch != nullptr)) {
        refCount = mpDispatch->Release();

        if (unlikely(!refCount)) {
            // Clear the underlying swap chain pointer. Helps in
            // use-after-free situations encountered in Divinity
            // Original Sin Enhanced Edition.
            mpDispatch = nullptr;
            delete this;
        }

        return refCount;
    }

    return ~0u;
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::QueryInterface(
    REFIID riid,
    void   **ppvObject
    )
{
    if (ppvObject == nullptr)
        return E_POINTER;

    *ppvObject = nullptr;

    if (riid == __uuidof(IUnknown) ||
        riid == __uuidof(IDXGIObject) ||
        riid == __uuidof(IDXGIDeviceSubObject) ||
        riid == __uuidof(IDXGISwapChain) ||
        riid == __uuidof(IDXGISwapChain1) ||
        riid == __uuidof(IDXGISwapChain2) ||
        riid == __uuidof(IDXGISwapChain3) ||
        riid == __uuidof(IDXGISwapChain4)) {
        *ppvObject = ref(this);
        return S_OK;
    }

    if (logQueryInterfaceError(__uuidof(IDXGISwapChain), riid)) {
        Logger::warn("DxgiSwapChainDispatcher::QueryInterface: Unknown interface query");
        Logger::warn(str::format(riid));
    }

    return mpDispatch->QueryInterface(riid, ppvObject);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetPrivateData(
    REFGUID name,
    UINT    *pDataSize,
    void    *pData
    )
{
    return mpDispatch->GetPrivateData(name, pDataSize, pData);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::SetPrivateData(
    REFGUID    name,
    UINT       dataSize,
    const void *pData
    )
{
    return mpDispatch->SetPrivateData(name, dataSize, pData);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::SetPrivateDataInterface(
    REFGUID        name,
    const IUnknown *pUnknown
    )
{
    return mpDispatch->SetPrivateDataInterface(name, pUnknown);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetParent(
    REFIID riid,
    void   **ppParent
    )
{
    return mpDispatch->GetParent(riid, ppParent);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetDevice(
    REFIID riid,
    void   **ppDevice
    )
{
    return mpDispatch->GetDevice(riid, ppDevice);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetBuffer(
    UINT   buffer,
    REFIID riid,
    void   **ppSurface
    )
{
    return mpDispatch->GetBuffer(buffer, riid, ppSurface);
}

_Use_decl_annotations_
UINT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetCurrentBackBufferIndex()
{
    return mpDispatch->GetCurrentBackBufferIndex();
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetContainingOutput(
    IDXGIOutput **ppOutput
    )
{
    return mpDispatch->GetContainingOutput(ppOutput);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetDesc(
    DXGI_SWAP_CHAIN_DESC *pDesc
    )
{
    return mpDispatch->GetDesc(pDesc);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetDesc1(
    DXGI_SWAP_CHAIN_DESC1 *pDesc
    )
{
    return mpDispatch->GetDesc1(pDesc);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetFullscreenState(
    BOOL        *pFullscreen,
    IDXGIOutput **ppTarget
    )
{
    if (likely(mpDispatch != nullptr))
        return mpDispatch->GetFullscreenState(pFullscreen, ppTarget);

    if (pFullscreen)
        *pFullscreen = FALSE;

    if (ppTarget)
        *ppTarget = nullptr;

    return S_OK;
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetFullscreenDesc(
    DXGI_SWAP_CHAIN_FULLSCREEN_DESC *pDesc
    )
{
    return mpDispatch->GetFullscreenDesc(pDesc);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetHwnd(
    HWND *pHwnd
    )
{
    return mpDispatch->GetHwnd(pHwnd);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetCoreWindow(
    REFIID refiid,
    void   **ppUnk
    )
{
    return mpDispatch->GetCoreWindow(refiid, ppUnk);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetBackgroundColor(
    DXGI_RGBA *pColor
    )
{
    return mpDispatch->GetBackgroundColor(pColor);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetRotation(
    DXGI_MODE_ROTATION *pRotation
    )
{
    return mpDispatch->GetRotation(pRotation);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetRestrictToOutput(
    IDXGIOutput **ppRestrictToOutput
    )
{
    return mpDispatch->GetRestrictToOutput(ppRestrictToOutput);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetFrameStatistics(
    DXGI_FRAME_STATISTICS *pStats
    )
{
    return mpDispatch->GetFrameStatistics(pStats);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetLastPresentCount(
    UINT *pLastPresentCount
    )
{
    return mpDispatch->GetLastPresentCount(pLastPresentCount);
}

_Use_decl_annotations_
BOOL STDMETHODCALLTYPE
DxgiSwapChainDispatcher::IsTemporaryMonoSupported()
{
    return mpDispatch->IsTemporaryMonoSupported();
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::Present(
    UINT syncInterval,
    UINT flags
    )
{
    return mpDispatch->Present(syncInterval, flags);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::Present1(
    UINT                          syncInterval,
    UINT                          presentFlags,
    const DXGI_PRESENT_PARAMETERS *pPresentParameters
    )
{
    return mpDispatch->Present1(syncInterval, presentFlags, pPresentParameters);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::ResizeBuffers(
    UINT        bufferCount,
    UINT        width,
    UINT        height,
    DXGI_FORMAT newFormat,
    UINT        swapChainFlags
    )
{
    return mpDispatch->ResizeBuffers(bufferCount, width, height, newFormat, swapChainFlags);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::ResizeBuffers1(
    UINT            bufferCount,
    UINT            width,
    UINT            height,
    DXGI_FORMAT     format,
    UINT            swapChainFlags,
    const UINT      *pCreationNodeMask,
    IUnknown *const *ppPresentQueue
    )
{
    return mpDispatch->ResizeBuffers1(
        bufferCount, width, height, format, swapChainFlags, pCreationNodeMask, ppPresentQueue);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::ResizeTarget(
    const DXGI_MODE_DESC *pNewTargetParameters
    )
{
    return mpDispatch->ResizeTarget(pNewTargetParameters);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::SetFullscreenState(
    BOOL        fullscreen,
    IDXGIOutput *pTarget
    )
{
    if (likely(mpDispatch != nullptr))
        return mpDispatch->SetFullscreenState(fullscreen, pTarget);
    return S_OK;
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::SetBackgroundColor(
    const DXGI_RGBA *pColor
    )
{
    return mpDispatch->SetBackgroundColor(pColor);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::SetRotation(
    DXGI_MODE_ROTATION rotation
    )
{
    return mpDispatch->SetRotation(rotation);
}

_Use_decl_annotations_
HANDLE STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetFrameLatencyWaitableObject()
{
    return mpDispatch->GetFrameLatencyWaitableObject();
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetMatrixTransform(
    DXGI_MATRIX_3X2_F *pMatrix
    )
{
    return mpDispatch->GetMatrixTransform(pMatrix);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetMaximumFrameLatency(
    UINT *pMaxLatency
    )
{
    return mpDispatch->GetMaximumFrameLatency(pMaxLatency);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::GetSourceSize(
    UINT *pWidth,
    UINT *pHeight
    )
{
    return mpDispatch->GetSourceSize(pWidth, pHeight);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::SetMatrixTransform(
    const DXGI_MATRIX_3X2_F *pMatrix
    )
{
    return mpDispatch->SetMatrixTransform(pMatrix);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::SetMaximumFrameLatency(
    UINT maxLatency
    )
{
    return mpDispatch->SetMaximumFrameLatency(maxLatency);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::SetSourceSize(
    UINT width,
    UINT height
    )
{
    return mpDispatch->SetSourceSize(width, height);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::CheckColorSpaceSupport(
    DXGI_COLOR_SPACE_TYPE colorSpace,
    UINT                  *pColorSpaceSupport
    )
{
    return mpDispatch->CheckColorSpaceSupport(colorSpace, pColorSpaceSupport);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::SetColorSpace1(
    DXGI_COLOR_SPACE_TYPE colorSpace
    )
{
    return mpDispatch->SetColorSpace1(colorSpace);
}

_Use_decl_annotations_
HRESULT STDMETHODCALLTYPE
DxgiSwapChainDispatcher::SetHDRMetaData(
    DXGI_HDR_METADATA_TYPE type,
    UINT                   size,
    void                   *pMetaData
    )
{
    return mpDispatch->SetHDRMetaData(type, size, pMetaData);
}

} // namespace dxvk
