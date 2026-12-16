// Exercise the packaged DLL on a software Vulkan device under Wine.
#include <windows.h>
#include <d3d9.h>
#include <cstdio>
#include <cstring>
#define CHECK(call) do { HRESULT hr_ = (call); if (FAILED(hr_)) { \
  std::fprintf(stderr, "%s failed (0x%08lx)\n", #call, (unsigned long)hr_); return 1; } } while (0)
int main() {
  HWND w = CreateWindowA("STATIC", "SA lean test", WS_POPUP | WS_VISIBLE,
    0, 0, 800, 600, nullptr, nullptr, GetModuleHandle(nullptr), nullptr);
  if (!w) return 2;
  auto api = Direct3DCreate9(D3D_SDK_VERSION);
  if (!api) return 3;
  D3DPRESENT_PARAMETERS p = {};
  p.Windowed = TRUE;
  p.hDeviceWindow = w;
  p.SwapEffect = D3DSWAPEFFECT_DISCARD;
  p.BackBufferWidth = 800;
  p.BackBufferHeight = 600;
  p.BackBufferCount = 1;
  p.BackBufferFormat = D3DFMT_X8R8G8B8;
  p.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
  IDirect3DDevice9* dev = nullptr;
  CHECK(api->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, w,
    D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_MULTITHREADED, &p, &dev));
  struct Vertex { float x,y,z,rhw; DWORD color; };
  Vertex tri[] = {{400,100,0.5f,1,0},{160,500,0.5f,1,0},{640,500,0.5f,1,0}};
  const DWORD fmt = D3DFVF_XYZRHW | D3DFVF_DIFFUSE;
  IDirect3DVertexBuffer9* vb = nullptr;
  CHECK(dev->CreateVertexBuffer(sizeof(tri), 0, fmt, D3DPOOL_MANAGED, &vb, nullptr));
  const WORD indices[] = {0,1,2};
  for (unsigned i = 0; i < 24; ++i) {
    MSG msg;
    while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
      TranslateMessage(&msg); DispatchMessageA(&msg);
    }
    if (i == 12) CHECK(dev->Reset(&p));
    CHECK(dev->SetRenderState(D3DRS_LIGHTING, FALSE));
    CHECK(dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE));
    CHECK(dev->SetFVF(fmt));
    CHECK(dev->SetStreamSource(0, vb, 0, sizeof(Vertex)));
    CHECK(dev->SetStreamSource(15, vb, 0, sizeof(Vertex)));
    CHECK(dev->BeginStateBlock());
    CHECK(dev->SetStreamSource(0, vb, 0, sizeof(Vertex)));
    IDirect3DStateBlock9* state = nullptr;
    CHECK(dev->EndStateBlock(&state));
    const DWORD color = i%2 ? 0xff00ff00 : 0xffff0000;
    for (auto& v : tri) v.color = color;
    void* data = nullptr;
    CHECK(vb->Lock(0,0,&data,0)); std::memcpy(data,tri,sizeof(tri)); CHECK(vb->Unlock());
    CHECK(dev->Clear(0,nullptr,D3DCLEAR_TARGET,0xff122136,1.0f,0));
    CHECK(dev->BeginScene());
    if (i%2) CHECK(dev->DrawIndexedPrimitiveUP(D3DPT_TRIANGLELIST,0,3,1,indices,D3DFMT_INDEX16,tri,sizeof(Vertex)));
    else CHECK(dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST,1,tri,sizeof(Vertex)));
    CHECK(dev->Clear(0,nullptr,D3DCLEAR_TARGET,0xff122136,1.0f,0));
    CHECK(dev->SetStreamSource(15,nullptr,0,0));
    CHECK(state->Apply());
    state->Release();
    for (int j = 0; j < 5; ++j) {
      CHECK(dev->SetRenderState(D3DRS_LIGHTING, TRUE));
      CHECK(dev->SetRenderState(D3DRS_LIGHTING, FALSE));
      CHECK(dev->SetRenderState(D3DRS_SPECULARENABLE, TRUE));
      CHECK(dev->SetRenderState(D3DRS_SPECULARENABLE, FALSE));
      CHECK(dev->DrawPrimitive(D3DPT_TRIANGLELIST,0,1));
    }
    CHECK(dev->EndScene());
    IDirect3DSurface9 *rt = nullptr, *sys = nullptr;
    CHECK(dev->GetRenderTarget(0,&rt));
    CHECK(dev->CreateOffscreenPlainSurface(800,600,p.BackBufferFormat,D3DPOOL_SYSTEMMEM,&sys,nullptr));
    CHECK(dev->GetRenderTargetData(rt,sys));
    D3DLOCKED_RECT r;
    CHECK(sys->LockRect(&r,nullptr,D3DLOCK_READONLY));
    auto pixel = [&](int x, int y){return ((DWORD*)((char*)r.pBits + y*r.Pitch))[x] & 0xffffffu;};
    if (pixel(400,300) != (color & 0xffffffu) || pixel(32,550) != 0x122136u) {
      std::fprintf(stderr,"Frame %u mismatch %lx %lx\n",i,pixel(400,300),pixel(32,550));
      return 4;
    }
    CHECK(sys->UnlockRect()); sys->Release(); rt->Release();
    CHECK(dev->Present(nullptr,nullptr,nullptr,nullptr));
  }
  vb->Release(); dev->Release(); api->Release(); DestroyWindow(w);
  std::puts("24 frames passed pixel checks across state blocks, UP draws, managed buffer updates and reset");
}
