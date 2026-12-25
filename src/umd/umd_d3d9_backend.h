#pragma once

#include <d3d9.h>
#include <cstdint>
#include <memory>
#include <vector>

namespace dxvk { struct D3D9VideoColor; }

namespace dxvk::umd {

struct D3D9FormatLayout {
  UINT blockWidth = 0;
  UINT blockHeight = 0;
  UINT blockBytes = 0;
  bool depth = false;
  bool renderTarget = false;
  bool compressed = false;
};

constexpr D3D9FormatLayout d3d9FormatLayout(D3DFORMAT format) noexcept {
  switch (format) {
    case D3DFMT_X8R8G8B8:
    case D3DFMT_A8R8G8B8:
    case D3DFMT_A8B8G8R8:
    case D3DFMT_X8B8G8R8:
    case D3DFMT_A2R10G10B10:
    case D3DFMT_A2B10G10R10:
    case D3DFMT_G16R16:
    case D3DFMT_R32F:
    case D3DFMT_G16R16F:
      return {1, 1, 4, false, true, false};
    case D3DFMT_R5G6B5:
    case D3DFMT_A1R5G5B5:
    case D3DFMT_A4R4G4B4:
    case D3DFMT_R16F:
      return {1, 1, 2, false, true, false};
    case D3DFMT_X1R5G5B5:
    case D3DFMT_A8L8:
      return {1, 1, 2, false, false, false};
    case D3DFMT_A8:
    case D3DFMT_L8:
      return {1, 1, 1, false, false, false};
    case D3DFMT_A16B16G16R16:
    case D3DFMT_A16B16G16R16F:
    case D3DFMT_G32R32F:
      return {1, 1, 8, false, true, false};
    case D3DFMT_A32B32G32R32F:
      return {1, 1, 16, false, true, false};
    case D3DFMT_DXT1:
      return {4, 4, 8, false, false, true};
    case D3DFMT_DXT3:
    case D3DFMT_DXT5:
      return {4, 4, 16, false, false, true};
    case D3DFMT_D16:
      return {1, 1, 2, true, false, false};
    case D3DFMT_D24S8:
    case D3DFMT_D24X8:
      return {1, 1, 4, true, false, false};
    default:
      return {};
  }
}

constexpr UINT d3d9RowBytes(D3DFORMAT format, UINT width) noexcept {
  const auto layout = d3d9FormatLayout(format);
  return layout.blockWidth ? ((width + layout.blockWidth - 1) / layout.blockWidth) * layout.blockBytes : 0;
}

constexpr UINT d3d9RowCount(D3DFORMAT format, UINT height) noexcept {
  const auto layout = d3d9FormatLayout(format);
  return layout.blockHeight ? (height + layout.blockHeight - 1) / layout.blockHeight : 0;
}

constexpr size_t d3d9ByteOffset(D3DFORMAT format, UINT pitch, LONG x, LONG y) noexcept {
  const auto layout = d3d9FormatLayout(format);
  return layout.blockWidth && layout.blockHeight
    ? size_t(y / LONG(layout.blockHeight)) * pitch + size_t(x / LONG(layout.blockWidth)) * layout.blockBytes
    : 0;
}

constexpr UINT d3d9SampleCount(D3DMULTISAMPLE_TYPE type, UINT quality) noexcept {
  if (type == D3DMULTISAMPLE_NONE) return quality ? 0 : 1;
  if (type == D3DMULTISAMPLE_NONMASKABLE) return quality < 3 ? (1u << quality) : 0;
  if ((type == D3DMULTISAMPLE_2_SAMPLES || type == D3DMULTISAMPLE_4_SAMPLES) && !quality)
    return UINT(type);
  return 0;
}

struct D3D9SurfaceDesc {
  UINT width = 0, height = 0, depth = 1;
  D3DFORMAT format = D3DFMT_UNKNOWN;
  D3DMULTISAMPLE_TYPE multisampleType = D3DMULTISAMPLE_NONE;
  UINT multisampleQuality = 0;
  bool renderTarget = false, depthStencil = false, systemMemory = false, lockable = true;
  bool dynamic = false, autogenMipmap = false;
  void* systemData = nullptr;
  UINT systemPitch = 0, systemSlicePitch = 0;
};

struct D3D9BufferDesc {
  UINT bytes = 0, fvf = 0;
  D3DFORMAT format = D3DFMT_VERTEXDATA;
  bool index = false, dynamic = false, writeOnly = false, lockable = true;
  bool systemMemory = false, mightDrawFromLocked = false;
  void* systemData = nullptr;
};

class D3D9BufferResource {
public:
  D3D9BufferResource();
  ~D3D9BufferResource();
  D3D9BufferResource(const D3D9BufferResource&) = delete;
  D3D9BufferResource& operator=(const D3D9BufferResource&) = delete;
private:
  friend class D3D9Backend;
  struct State;
  std::unique_ptr<State> m_state;
};

// Release private renderer storage before the runtime resource and its backing.
class D3D9SurfaceResource {
public:
  D3D9SurfaceResource();
  ~D3D9SurfaceResource();
  D3D9SurfaceResource(const D3D9SurfaceResource&) = delete;
  D3D9SurfaceResource& operator=(const D3D9SurfaceResource&) = delete;
private:
  friend class D3D9Backend;
  struct State;
  std::unique_ptr<State> m_state;
};

class D3D9TextureResource {
public:
  D3D9TextureResource();
  ~D3D9TextureResource();
  D3D9TextureResource(const D3D9TextureResource&) = delete;
  D3D9TextureResource& operator=(const D3D9TextureResource&) = delete;
private:
  friend class D3D9Backend;
  struct State;
  std::unique_ptr<State> m_state;
};

// Cropped, tightly bounded caller snapshot, owned by the DDI until copy ends.
struct D3D9SurfaceUpload {
  const void* data = nullptr;
  UINT pitch = 0;
};

struct D3D9VolumeUpload {
  const void* data = nullptr;
  UINT pitch = 0;
  UINT slicePitch = 0;
};

class D3D9VertexDeclaration {
public:
  D3D9VertexDeclaration();
  ~D3D9VertexDeclaration();
  D3D9VertexDeclaration(const D3D9VertexDeclaration&) = delete;
  D3D9VertexDeclaration& operator=(const D3D9VertexDeclaration&) = delete;
private:
  friend class D3D9Backend;
  struct State;
  std::unique_ptr<State> m_state;
};

enum class D3D9ShaderStage { Vertex, Pixel };

class D3D9Shader {
public:
  D3D9Shader();
  ~D3D9Shader();
  D3D9Shader(const D3D9Shader&) = delete;
  D3D9Shader& operator=(const D3D9Shader&) = delete;
private:
  friend class D3D9Backend;
  struct State;
  std::unique_ptr<State> m_state;
};

class D3D9QueryResource {
public:
  D3D9QueryResource();
  ~D3D9QueryResource();
  D3D9QueryResource(const D3D9QueryResource&) = delete;
  D3D9QueryResource& operator=(const D3D9QueryResource&) = delete;
private:
  friend class D3D9Backend;
  struct State;
  std::unique_ptr<State> m_state;
};

class D3D9Backend {
public:
  D3D9Backend();
  ~D3D9Backend();
  D3D9Backend(const D3D9Backend&) = delete;
  D3D9Backend& operator=(const D3D9Backend&) = delete;

  HRESULT status() const noexcept;
  HRESULT flush() noexcept;
  HRESULT validateDevice(UINT& passes);
  HRESULT createBuffer(const D3D9BufferDesc& desc, std::unique_ptr<D3D9BufferResource>& result,
                       const void* initialData = nullptr);
  HRESULT lockBuffer(D3D9BufferResource& buffer, UINT offset, UINT bytes, DWORD flags, void*& data);
  HRESULT unlockBuffer(D3D9BufferResource& buffer, const void* upload = nullptr);
  HRESULT syncBufferForDraw(D3D9BufferResource& buffer, const void* snapshot, UINT bytes);
  HRESULT copyBuffer(D3D9BufferResource& destination, UINT destinationOffset,
                     D3D9BufferResource& source, UINT sourceOffset, UINT bytes,
                     const void* upload = nullptr);
  HRESULT setStreamSource(UINT stream, D3D9BufferResource* buffer, UINT offset, UINT stride);
  HRESULT setStreamSourceFreq(UINT stream, UINT divider);
  HRESULT setIndices(D3D9BufferResource* buffer);
  HRESULT drawPrimitiveBuffers(D3DPRIMITIVETYPE type, UINT start, UINT count);
  HRESULT drawIndexedPrimitive(D3DPRIMITIVETYPE type, INT base, UINT minimum,
                               UINT vertices, UINT start, UINT count);
  HRESULT createSurface(const D3D9SurfaceDesc& desc,
                        std::unique_ptr<D3D9SurfaceResource>& result);
  HRESULT createTexture(const D3D9SurfaceDesc* levels, UINT count,
                        std::unique_ptr<D3D9TextureResource>& texture,
                        std::vector<std::unique_ptr<D3D9SurfaceResource>>& surfaces);
  HRESULT createCubeTexture(const D3D9SurfaceDesc* levels, UINT mipLevels,
                            std::unique_ptr<D3D9TextureResource>& texture,
                            std::vector<std::unique_ptr<D3D9SurfaceResource>>& surfaces);
  HRESULT createVolumeTexture(const D3D9SurfaceDesc* levels, UINT mipLevels,
                              std::unique_ptr<D3D9TextureResource>& texture,
                              std::vector<std::unique_ptr<D3D9SurfaceResource>>& surfaces);
  HRESULT setTexture(UINT stage, D3D9TextureResource* texture);
  HRESULT generateMipSubLevels(D3D9TextureResource& texture, D3DTEXTUREFILTERTYPE filter);
  HRESULT setTextureStageState(UINT stage, D3DTEXTURESTAGESTATETYPE state, DWORD value);
  HRESULT setSamplerState(UINT stage, D3DSAMPLERSTATETYPE state, DWORD value);
  HRESULT setRenderTarget(UINT index, D3D9SurfaceResource* target);
  HRESULT setDepthStencil(D3D9SurfaceResource* depth);
  HRESULT clear(DWORD flags, D3DCOLOR color, float depth, DWORD stencil,
                 UINT count, const RECT* rects, bool computeRects);
  HRESULT colorFill(D3D9SurfaceResource& surface, const RECT& area, D3DCOLOR color);
  HRESULT blitVideo(D3D9SurfaceResource& destination, const RECT& dstRect, const BYTE* source,
                    UINT width, UINT height, UINT pitch, bool tenBit, const D3D9VideoColor& color,
                    const RECT& srcRect, bool linear);
  HRESULT copySurface(D3D9SurfaceResource& destination, const RECT& destinationRect,
                      D3D9SurfaceResource& source, const RECT& sourceRect,
                      const D3D9SurfaceUpload* upload = nullptr, bool linear = false);
  HRESULT copyVolume(D3D9SurfaceResource& destination, UINT dstX, UINT dstY, UINT dstZ,
                     D3D9SurfaceResource& source, const D3DBOX& srcBox,
                     const D3D9VolumeUpload* upload = nullptr);
  HRESULT lockSurface(D3D9SurfaceResource& surface, const RECT* area,
                      DWORD flags, D3DLOCKED_RECT& result);
  HRESULT unlockSurface(D3D9SurfaceResource& surface, bool upload = true);
  HRESULT lockVolume(D3D9SurfaceResource& surface, const D3DBOX* box,
                     DWORD flags, D3DLOCKED_BOX& result);
  HRESULT unlockVolume(D3D9SurfaceResource& surface, bool upload = true);
  HRESULT readSurface(D3D9SurfaceResource& surface, std::vector<uint8_t>& pixels);
  HRESULT createVertexDeclaration(const D3DVERTEXELEMENT9* elements,
                                 std::unique_ptr<D3D9VertexDeclaration>& result);
  HRESULT setVertexDeclaration(D3D9VertexDeclaration* declaration);
  HRESULT createShader(D3D9ShaderStage stage, const DWORD* code, UINT bytes,
                       std::unique_ptr<D3D9Shader>& result);
  HRESULT setShader(D3D9ShaderStage stage, D3D9Shader* shader);
  HRESULT setShaderConstantF(D3D9ShaderStage stage, UINT first, UINT count, const float* values);
  HRESULT setShaderConstantI(D3D9ShaderStage stage, UINT first, UINT count, const INT* values);
  HRESULT setShaderConstantB(D3D9ShaderStage stage, UINT first, UINT count, const BOOL* values);
  HRESULT createQuery(D3DQUERYTYPE type, std::unique_ptr<D3D9QueryResource>& result);
  HRESULT issueQuery(D3D9QueryResource& query, DWORD flags);
  HRESULT getQueryData(D3D9QueryResource& query, void* data, UINT bytes);
  HRESULT setTransform(D3DTRANSFORMSTATETYPE state, const D3DMATRIX& matrix, bool multiply);
  HRESULT setMaterial(const D3DMATERIAL9& material);
  HRESULT setClipPlane(UINT index, const float* plane);
  HRESULT setLight(UINT index, const D3DLIGHT9& light);
  HRESULT setLightEnabled(UINT index, bool enable);
  HRESULT setRenderState(D3DRENDERSTATETYPE state, DWORD value);
  HRESULT setWInfo(float wNear, float wFar);
  HRESULT setScene(bool capture);
  HRESULT setSoftwareVertexProcessing(bool enable);
  HRESULT setViewport(UINT x, UINT y, UINT width, UINT height);
  HRESULT setZRange(float minimum, float maximum);
  HRESULT setScissorRect(const RECT& area);
  HRESULT drawPrimitive(D3DPRIMITIVETYPE type, UINT count, const void* vertices, UINT stride);

  static HRESULT create(const LUID& luid, std::unique_ptr<D3D9Backend>& result) noexcept;

private:
  struct State;
  std::unique_ptr<State> m_state;
};

}
