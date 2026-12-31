#pragma once
#include "umd_ddi.h"
#include "qcdx_video.h"
#include <array>
#include <vector>

namespace dxvk::umd {

using VideoFrameBuffers = std::array<std::vector<BYTE>, 4>;

struct VideoRuntime {
  HANDLE adapter = nullptr;
  HANDLE device = nullptr;
  PFND3DDDI_ESCAPECB escape = nullptr;
  PFND3DDDI_CREATECONTEXTCB create = nullptr;
  PFND3DDDI_DESTROYCONTEXTCB destroy = nullptr;
  PFND3DDDI_RENDERCB render = nullptr;
  UINT profiles = 0;
};

// Each decoder owns a physical dxgkrnl context on the video node.
// Its private DMA command contains only a session ID and a staged frame ticket.
class VideoContext {
public:
  HRESULT open(const VideoRuntime& runtime, const qcdx_video_desc& desc);
  HRESULT queryLayout(qcdx_video_layout& layout);
  HRESULT registerOutput(UINT slot, void* userAddress, UINT userBytes);
  HRESULT decode(UINT index, const VideoFrameBuffers& buffers, std::vector<BYTE>& image);
  HRESULT decodeDirect(UINT index, const VideoFrameBuffers& buffers, BYTE* dst, UINT dstBytes, UINT dstPitch, bool& produced);
  HRESULT submitZeroCopy(UINT index, const VideoFrameBuffers& buffers, UINT slot, UINT& outTicket);
  HRESULT checkZeroCopy(UINT ticket, bool wait, bool& done, bool& produced, bool& interlaced);
  HRESULT readFallbackAndCancel(UINT ticket, std::vector<BYTE>& image, UINT fallbackBytes);
  HRESULT cancelTicket(UINT ticket);
  HRESULT close();
private:
  HRESULT request(qcdx_video_request& message, const BYTE* input = nullptr, BYTE* output = nullptr);
  HRESULT submit(UINT ticket);
  HRESULT readDirect(BYTE* dst, UINT dstBytes, UINT dstPitch, bool& produced);
  const VideoRuntime* m_runtime = nullptr;
  std::vector<BYTE> m_chunk;
  HANDLE m_context = nullptr;
  HANDLE m_pollTimer = nullptr;
  D3DDDICB_CREATECONTEXT* m_creating = nullptr;
  void* m_commands = nullptr;
  UINT m_capacity = 0;
  UINT m_session = 0;
  UINT m_ticket = 0;
  bool m_closed = false;
  bool m_noDirectRead = false;
};

}
