#include "umd_video_context.h"
#include <algorithm>
#include <cstring>
#include <utility>

namespace dxvk::umd {

HRESULT VideoContext::request(qcdx_video_request& msg, const BYTE* input, BYTE* output) {
  const bool read = msg.operation == QCDX_VIDEO_READ;
  if (!m_context || msg.bytes > QCDX_VIDEO_CHUNK || (msg.bytes && !(read ? output : input)))
    return E_INVALIDARG;
  const UINT bytes = msg.bytes;
  const UINT offset = msg.offset;
  const UINT operation = msg.operation;
  msg.magic = QCDX_VIDEO_MAGIC;
  msg.version = QCDX_VIDEO_VERSION;
  msg.session = m_session;
  if (!msg.ticket) msg.ticket = m_ticket;
  msg.result = 0xc0000001u;
  // Escapes with no payload, including teardown, do not allocate.
  if (bytes) {
    m_chunk.resize(sizeof(msg) + bytes);
    std::memcpy(m_chunk.data(), &msg, sizeof(msg));
    if (!read) std::memcpy(m_chunk.data() + sizeof(msg), input, bytes);
  }
  D3DDDICB_ESCAPE escape{};
  escape.hDevice = m_runtime->device;
  escape.hContext = m_context;
  escape.pPrivateDriverData = bytes ? static_cast<void*>(m_chunk.data()) : &msg;
  escape.PrivateDriverDataSize = sizeof(msg) + bytes;
  HRESULT hr = m_runtime->escape(m_runtime->adapter, &escape);
  if (m_closed && operation != QCDX_VIDEO_CLOSE) return DXGI_ERROR_DEVICE_REMOVED;
  if (hr != S_OK) return FAILED(hr) ? hr : E_FAIL;
  if (bytes) std::memcpy(&msg, m_chunk.data(), sizeof(msg));
  if (msg.magic != QCDX_VIDEO_MAGIC || msg.version != QCDX_VIDEO_VERSION || msg.operation != operation)
    return E_FAIL;
  if (msg.result == 0x103u) return E_PENDING;
  if (msg.result) return LONG(msg.result) < 0 ? HRESULT_FROM_NT(msg.result) : E_FAIL;
  if (read && bytes) {
    if (msg.offset != offset) return E_FAIL;
    // The first field of a pair can complete before a displayable picture.
    if (!offset && !msg.bytes) return S_FALSE;
    if (msg.bytes != bytes) return E_FAIL;
    std::memcpy(output, m_chunk.data() + sizeof(msg), bytes);
  }
  return S_OK;
}

HRESULT VideoContext::open(const VideoRuntime& runtime, const qcdx_video_desc& desc) {
  if (m_context || m_closed || !runtime.device || !(runtime.profiles & desc.profile)) return DXGI_ERROR_UNSUPPORTED;
  m_runtime = &runtime;
  D3DDDICB_CREATECONTEXT create{};
  create.NodeOrdinal = QCDX_VIDEO_NODE;
  create.EngineAffinity = 1;
  m_creating = &create;
  HRESULT hr = runtime.create(runtime.device, &create);
  m_creating = nullptr;
  if (m_closed) {
    // A nested decoder destruction can run before CreateContextCb writes
    // its handle. A nested device destruction already released that device.
    if (create.hContext && runtime.device) {
      D3DDDICB_DESTROYCONTEXT destroy{create.hContext};
      runtime.destroy(runtime.device, &destroy);
    }
    return DXGI_ERROR_DEVICE_REMOVED;
  }
  m_context = create.hContext;
  m_commands = create.pCommandBuffer;
  m_capacity = create.CommandBufferSize;
  if (hr == S_OK && (!m_context || !m_commands || m_capacity < sizeof(qcdx_video_ticket))) hr = E_FAIL;
  if (hr == S_OK) {
    qcdx_video_request msg{};
    msg.operation = QCDX_VIDEO_OPEN;
    msg.desc = desc;
    hr = request(msg);
    if (hr == S_OK && !(m_session = msg.session)) hr = E_FAIL;
  }
  if (hr == S_OK)
    m_pollTimer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                         TIMER_MODIFY_STATE | SYNCHRONIZE);
  else close();
  return hr;
}

HRESULT VideoContext::submit(UINT ticket) {
  if (!m_commands || m_capacity < sizeof(qcdx_video_ticket)) return E_FAIL;
  const qcdx_video_ticket cmd{QCDX_VIDEO_MAGIC, QCDX_VIDEO_VERSION, m_session, ticket};
  std::memcpy(m_commands, &cmd, sizeof(cmd));
  D3DDDICB_RENDER render{};
  render.hContext = m_context;
  render.CommandLength = sizeof(cmd);
  HRESULT hr = m_runtime->render(m_runtime->device, &render);
  if (m_closed) return DXGI_ERROR_DEVICE_REMOVED;
  m_commands = render.pNewCommandBuffer;
  m_capacity = render.NewCommandBufferSize;
  return hr == S_OK || FAILED(hr) ? hr : E_FAIL;
}

HRESULT VideoContext::queryLayout(qcdx_video_layout& layout) {
  layout = {};
  if (m_closed || !m_session || !m_context) return DXGI_ERROR_DEVICE_REMOVED;
  layout.request.magic = QCDX_VIDEO_MAGIC;
  layout.request.version = QCDX_VIDEO_VERSION;
  layout.request.operation = QCDX_VIDEO_QUERY_LAYOUT;
  layout.request.session = m_session;
  layout.request.result = 0xc0000001u;
  D3DDDICB_ESCAPE escape{};
  escape.hDevice = m_runtime->device;
  escape.hContext = m_context;
  escape.pPrivateDriverData = &layout;
  escape.PrivateDriverDataSize = sizeof(layout);
  HRESULT hr = m_runtime->escape(m_runtime->adapter, &escape);
  if (m_closed) return DXGI_ERROR_DEVICE_REMOVED;
  if (hr != S_OK) return E_NOTIMPL;
  if (layout.request.magic != QCDX_VIDEO_MAGIC || layout.request.version != QCDX_VIDEO_VERSION
      || layout.request.operation != QCDX_VIDEO_QUERY_LAYOUT)
    return E_NOTIMPL;
  if (layout.request.result)
    return layout.request.result == 0xC000000Du || layout.request.result == 0xC00000BBu
      ? E_NOTIMPL
      : (LONG(layout.request.result) < 0 ? HRESULT_FROM_NT(layout.request.result) : E_FAIL);
  return layout.pitch && layout.luma_rows && layout.chroma_offset && layout.total_bytes && layout.max_slots
    ? S_OK : E_NOTIMPL;
}

HRESULT VideoContext::registerOutput(UINT slot, void* userAddress, UINT userBytes) {
  if (m_closed || !m_session || !m_context) return DXGI_ERROR_DEVICE_REMOVED;
  qcdx_video_register_output reg{};
  reg.request.magic = QCDX_VIDEO_MAGIC;
  reg.request.version = QCDX_VIDEO_VERSION;
  reg.request.operation = QCDX_VIDEO_REGISTER_OUTPUT;
  reg.request.session = m_session;
  reg.request.result = 0xc0000001u;
  reg.user_address = uintptr_t(userAddress);
  reg.user_bytes = userBytes;
  reg.slot = slot;
  D3DDDICB_ESCAPE escape{};
  escape.hDevice = m_runtime->device;
  escape.hContext = m_context;
  escape.pPrivateDriverData = &reg;
  escape.PrivateDriverDataSize = sizeof(reg);
  HRESULT hr = m_runtime->escape(m_runtime->adapter, &escape);
  if (m_closed) return DXGI_ERROR_DEVICE_REMOVED;
  if (hr != S_OK) return E_NOTIMPL;
  if (reg.request.magic != QCDX_VIDEO_MAGIC || reg.request.version != QCDX_VIDEO_VERSION
      || reg.request.operation != QCDX_VIDEO_REGISTER_OUTPUT)
    return E_NOTIMPL;
  if (reg.request.result)
    return reg.request.result == 0xC000000Du || reg.request.result == 0xC00000BBu
      ? E_NOTIMPL
      : (LONG(reg.request.result) < 0 ? HRESULT_FROM_NT(reg.request.result) : E_FAIL);
  return S_OK;
}

HRESULT VideoContext::submitZeroCopy(UINT index, const VideoFrameBuffers& buffers, UINT slot, UINT& outTicket) {
  outTicket = 0;
  if (m_closed || !m_session) return DXGI_ERROR_DEVICE_REMOVED;
  if (m_ticket || slot >= QCDX_VIDEO_MAX_EXT_OUTPUTS) return E_INVALIDARG;
  qcdx_video_request msg{};
  msg.operation = QCDX_VIDEO_PREPARE;
  msg.output_index = index;
  msg.picture_bytes = UINT(buffers[0].size());
  msg.matrix_bytes = UINT(buffers[1].size());
  msg.slice_bytes = UINT(buffers[2].size());
  msg.bitstream_bytes = UINT(buffers[3].size());
  msg.offset = slot + 1;
  HRESULT hr = request(msg);
  if (hr != S_OK) return hr;
  const UINT ticket = msg.ticket;
  if (!ticket) return E_FAIL;
  try {
    UINT offset = 0;
    for (const auto& part : buffers) {
      for (UINT done = 0; hr == S_OK && done < part.size();) {
        msg = {};
        msg.operation = QCDX_VIDEO_WRITE;
        msg.ticket = ticket;
        msg.offset = offset;
        msg.bytes = std::min<UINT>(QCDX_VIDEO_CHUNK, UINT(part.size()) - done);
        const UINT bytes = msg.bytes;
        hr = request(msg, part.data() + done);
        done += bytes;
        offset += bytes;
      }
    }
    if (hr == S_OK) hr = submit(ticket);
  } catch (const std::bad_alloc&) { hr = E_OUTOFMEMORY; }
  if (m_closed) return DXGI_ERROR_DEVICE_REMOVED;
  if (hr != S_OK) {
    cancelTicket(ticket);
    return hr;
  }
  outTicket = ticket;
  return S_OK;
}

HRESULT VideoContext::checkZeroCopy(UINT ticket, bool wait, bool& done, bool& produced, bool& interlaced) {
  done = false;
  produced = false;
  interlaced = false;
  if (m_closed || !m_session) return DXGI_ERROR_DEVICE_REMOVED;
  if (!ticket) return E_INVALIDARG;
  const ULONGLONG start = wait ? GetTickCount64() : 0;
  UINT pollUs = 125;
  for (;;) {
    qcdx_video_request msg{};
    msg.operation = QCDX_VIDEO_WAIT;
    msg.ticket = ticket;
    msg.offset = wait ? 0u : 1u;
    HRESULT hr = request(msg);
    if (hr == E_PENDING) {
      if (!wait) return S_OK;
      if (GetTickCount64() - start >= 5000) return DXGI_ERROR_DEVICE_HUNG;
      LARGE_INTEGER due;
      due.QuadPart = -10LL * pollUs;
      if (!m_pollTimer || !SetWaitableTimer(m_pollTimer, &due, 0, nullptr, nullptr, FALSE)
          || WaitForSingleObject(m_pollTimer, 16) == WAIT_FAILED)
        Sleep(1);
      pollUs = std::min(pollUs * 2, 1000u);
      continue;
    }
    if (hr == HRESULT_FROM_NT(0xC00000BBu)) {
      done = true;
      interlaced = true;
      return S_OK;
    }
    if (hr != S_OK) return hr;
    done = true;
    produced = msg.bytes != 0;
    return S_OK;
  }
}

HRESULT VideoContext::readFallbackAndCancel(UINT ticket, std::vector<BYTE>& image, UINT fallbackBytes) {
  image.clear();
  if (m_closed || !m_session) return DXGI_ERROR_DEVICE_REMOVED;
  HRESULT hr = S_OK;
  try {
    if (fallbackBytes) {
      image.resize(fallbackBytes);
      for (UINT done = 0; hr == S_OK && done < image.size();) {
        qcdx_video_request msg{};
        msg.operation = QCDX_VIDEO_READ;
        msg.ticket = ticket;
        msg.offset = done;
        msg.bytes = std::min<UINT>(QCDX_VIDEO_CHUNK, UINT(image.size()) - done);
        hr = request(msg, nullptr, image.data() + done);
        if (hr == S_FALSE) {
          image.clear();
          hr = S_OK;
          break;
        }
        if (hr == S_OK) done += msg.bytes;
      }
    }
  } catch (const std::bad_alloc&) { hr = E_OUTOFMEMORY; }
  const HRESULT cleanup = cancelTicket(ticket);
  return hr == S_OK ? cleanup : hr;
}

HRESULT VideoContext::cancelTicket(UINT ticket) {
  if (m_closed) return DXGI_ERROR_DEVICE_REMOVED;
  if (!ticket) return S_OK;
  qcdx_video_request msg{};
  msg.operation = QCDX_VIDEO_CANCEL;
  msg.ticket = ticket;
  const HRESULT hr = request(msg);
  if (hr != S_OK) close();
  return hr;
}

HRESULT VideoContext::readDirect(BYTE* dst, UINT dstBytes, UINT dstPitch, bool& produced) {
  produced = false;
  if (m_noDirectRead) return E_NOTIMPL;
  const ULONGLONG start = GetTickCount64();
  UINT pollUs = 125;
  for (;;) {
    qcdx_video_read_direct msg{};
    msg.request.magic = QCDX_VIDEO_MAGIC;
    msg.request.version = QCDX_VIDEO_VERSION;
    msg.request.operation = QCDX_VIDEO_READ_DIRECT;
    msg.request.session = m_session;
    msg.request.ticket = m_ticket;
    msg.request.result = 0xc0000001u;
    msg.user_address = uintptr_t(dst);
    msg.user_bytes = dstBytes;
    msg.user_pitch = dstPitch;
    D3DDDICB_ESCAPE escape{};
    escape.hDevice = m_runtime->device;
    escape.hContext = m_context;
    escape.pPrivateDriverData = &msg;
    escape.PrivateDriverDataSize = sizeof(msg);
    HRESULT hr = m_runtime->escape(m_runtime->adapter, &escape);
    if (m_closed) return DXGI_ERROR_DEVICE_REMOVED;
    if (hr != S_OK) {
      if (hr == E_INVALIDARG || hr == HRESULT_FROM_NT(0xC000000Du)) {
        m_noDirectRead = true;
        return E_NOTIMPL;
      }
      return FAILED(hr) ? hr : E_FAIL;
    }
    if (msg.request.magic != QCDX_VIDEO_MAGIC || msg.request.version != QCDX_VIDEO_VERSION
        || msg.request.operation != QCDX_VIDEO_READ_DIRECT)
      return E_FAIL;
    if (msg.request.result == 0x103u) {
      if (GetTickCount64() - start >= 5000) return DXGI_ERROR_DEVICE_HUNG;
      LARGE_INTEGER due;
      due.QuadPart = -10LL * pollUs;
      if (!m_pollTimer || !SetWaitableTimer(m_pollTimer, &due, 0, nullptr, nullptr, FALSE)
          || WaitForSingleObject(m_pollTimer, 16) == WAIT_FAILED)
        Sleep(1);
      pollUs = std::min(pollUs * 2, 1000u);
      continue;
    }
    if (msg.request.result == 0xC000000Du) {
      m_noDirectRead = true;
      return E_NOTIMPL;
    }
    if (msg.request.result)
      return LONG(msg.request.result) < 0 ? HRESULT_FROM_NT(msg.request.result) : E_FAIL;
    produced = msg.request.bytes != 0;
    return S_OK;
  }
}

HRESULT VideoContext::decodeDirect(UINT index, const VideoFrameBuffers& buffers,
    BYTE* dst, UINT dstBytes, UINT dstPitch, bool& produced) {
  produced = false;
  if (m_closed || !m_session) return DXGI_ERROR_DEVICE_REMOVED;
  if (m_ticket || !dst || !dstBytes) return E_INVALIDARG;
  if (m_noDirectRead) return E_NOTIMPL;
  qcdx_video_request msg{};
  msg.operation = QCDX_VIDEO_PREPARE;
  msg.output_index = index;
  msg.picture_bytes = UINT(buffers[0].size());
  msg.matrix_bytes = UINT(buffers[1].size());
  msg.slice_bytes = UINT(buffers[2].size());
  msg.bitstream_bytes = UINT(buffers[3].size());
  HRESULT hr = request(msg);
  if (hr != S_OK) return hr;
  if (!(m_ticket = msg.ticket)) return E_FAIL;
  try {
    UINT offset = 0;
    for (const auto& part : buffers) {
      for (UINT done = 0; hr == S_OK && done < part.size();) {
        msg = {};
        msg.operation = QCDX_VIDEO_WRITE;
        msg.offset = offset;
        msg.bytes = std::min<UINT>(QCDX_VIDEO_CHUNK, UINT(part.size()) - done);
        const UINT bytes = msg.bytes;
        hr = request(msg, part.data() + done);
        done += bytes;
        offset += bytes;
      }
    }
    if (hr == S_OK) hr = submit(m_ticket);
    if (hr == S_OK) hr = readDirect(dst, dstBytes, dstPitch, produced);
  } catch (const std::bad_alloc&) { hr = E_OUTOFMEMORY; }
  if (m_closed) return DXGI_ERROR_DEVICE_REMOVED;
  msg = {};
  msg.operation = QCDX_VIDEO_CANCEL;
  const HRESULT cleanup = request(msg);
  if (cleanup == S_OK) m_ticket = 0;
  else close();
  return hr == S_OK ? cleanup : hr;
}

HRESULT VideoContext::decode(UINT index, const VideoFrameBuffers& buffers, std::vector<BYTE>& image) {
  if (m_closed || !m_session) return DXGI_ERROR_DEVICE_REMOVED;
  if (m_ticket || image.empty()) return E_INVALIDARG;
  qcdx_video_request msg{};
  msg.operation = QCDX_VIDEO_PREPARE;
  msg.output_index = index;
  msg.picture_bytes = UINT(buffers[0].size());
  msg.matrix_bytes = UINT(buffers[1].size());
  msg.slice_bytes = UINT(buffers[2].size());
  msg.bitstream_bytes = UINT(buffers[3].size());
  HRESULT hr = request(msg);
  if (hr != S_OK) return hr;
  if (!(m_ticket = msg.ticket)) return E_FAIL;
  try {
    UINT offset = 0;
    for (const auto& part : buffers) {
      for (UINT done = 0; hr == S_OK && done < part.size();) {
        msg = {};
        msg.operation = QCDX_VIDEO_WRITE;
        msg.offset = offset;
        msg.bytes = std::min<UINT>(QCDX_VIDEO_CHUNK, UINT(part.size()) - done);
        const UINT bytes = msg.bytes;
        hr = request(msg, part.data() + done);
        done += bytes;
        offset += bytes;
      }
    }
    if (hr == S_OK) hr = submit(m_ticket);
    const ULONGLONG start = GetTickCount64();
    UINT pollUs = 125;
    for (UINT done = 0; hr == S_OK && done < image.size();) {
      msg = {};
      msg.operation = QCDX_VIDEO_READ;
      msg.offset = done;
      msg.bytes = std::min<UINT>(QCDX_VIDEO_CHUNK, UINT(image.size()) - done);
      hr = request(msg, nullptr, image.data() + done);
      if (hr == E_PENDING) {
        if (GetTickCount64() - start >= 5000) { hr = DXGI_ERROR_DEVICE_HUNG; break; }
        // Sleep until the next read without rounding short firmware replies
        // up to the process's default Windows timer tick.
        LARGE_INTEGER due;
        due.QuadPart = -10LL * pollUs;
        if (!m_pollTimer || !SetWaitableTimer(m_pollTimer, &due, 0, nullptr, nullptr, FALSE)
            || WaitForSingleObject(m_pollTimer, 16) == WAIT_FAILED)
          Sleep(1);
        pollUs = std::min(pollUs * 2, 1000u);
        hr = S_OK;
      } else if (hr == S_FALSE) {
        image.clear();
        hr = S_OK;
        break;
      } else if (hr == S_OK) done += msg.bytes;
    }
  } catch (const std::bad_alloc&) { hr = E_OUTOFMEMORY; }
  if (m_closed) return DXGI_ERROR_DEVICE_REMOVED;
  msg = {};
  msg.operation = QCDX_VIDEO_CANCEL;
  const HRESULT cleanup = request(msg);
  if (cleanup == S_OK) m_ticket = 0;
  else close();
  return hr == S_OK ? cleanup : hr;
}

HRESULT VideoContext::close() {
  if (m_closed) return S_OK;
  m_closed = true;
  if (m_pollTimer) CloseHandle(std::exchange(m_pollTimer, nullptr));
  if (!m_context && m_creating) m_context = std::exchange(m_creating->hContext, nullptr);
  if (!m_context) return S_OK;
  HRESULT hr = S_OK;
  if (m_session) {
    qcdx_video_request msg{};
    msg.operation = QCDX_VIDEO_CLOSE;
    hr = request(msg);
  }
  D3DDDICB_DESTROYCONTEXT destroy{std::exchange(m_context, nullptr)};
  if (!m_runtime->device) return DXGI_ERROR_DEVICE_REMOVED;
  const HRESULT result = m_runtime->destroy(m_runtime->device, &destroy);
  return FAILED(result) ? result : hr;
}

}
