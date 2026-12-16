// CI scene for the actual D3D9 DLL. No game files or GPU required.
#include <windows.h>
#include <d3d9.h>
#include <cstdio>

#define CHECK(call) do { HRESULT hr_ = (call); if (FAILED(hr_)) { \
  std::fprintf(stderr, "%s failed (0x%08lx)\n", #call, (unsigned long)hr_); return 1; } } while (0)

int main() {
  HWND w = CreateWindowA("STATIC", "SA profiler test", WS_POPUP | WS_VISIBLE,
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
  Vertex tri[] = {{600, 260, 0.5f, 1, 0xff77cfff}, {440, 520, 0.5f, 1, 0xff5544ee},
                  {760, 520, 0.5f, 1, 0xff37eed6}};
  for (int i = 0; i < 145; ++i) {
    MSG msg;
    while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
      TranslateMessage(&msg);
      DispatchMessageA(&msg);
    }
    if (i == 15) CHECK(dev->Reset(&p));
    // Inject stalls deliberately outside D3D9 so the Slow row should
    // attribute most observations to Out. This is a profiler smoke test.
    Sleep(i % 7 == 0 ? 135 : 30);
    CHECK(dev->Clear(0, nullptr, D3DCLEAR_TARGET, 0xff122136, 1.0f, 0));
    CHECK(dev->BeginScene());
    CHECK(dev->SetRenderState(D3DRS_LIGHTING, FALSE));
    CHECK(dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE));
    CHECK(dev->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE));
    tri[0].x = float(560 + i % 80);
    CHECK(dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, tri, sizeof(Vertex)));
    CHECK(dev->EndScene());
    CHECK(dev->Present(nullptr, nullptr, nullptr, nullptr));
    if (i == 137) {
      auto f = std::fopen("ready.flag", "w");
      if (f) std::fclose(f);
      for (int j = 0; j < 80 && GetFileAttributesA("done.flag") == INVALID_FILE_ATTRIBUTES; ++j)
        Sleep(25);
    }
  }
  dev->Release();
  api->Release();
  DestroyWindow(w);
  std::puts("Wine D3D9 smoke passed with 145 presentations and a device reset");
}
