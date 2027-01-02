#include "pch.h"
#include "../../QuickView/LiquidGlassEffect.cpp"
#include <d3d11.h>
#include <cstdio>
#include <vector>
#include <string>
#pragma comment(lib,"d3d11.lib")
#pragma comment(lib,"d2d1.lib")
#pragma comment(lib,"dxguid.lib")
using Microsoft::WRL::ComPtr;
using namespace QuickView::UI::GeekGlass;
#define CHECK(x) do{HRESULT h=(x); printf("::notice::%s = 0x%08lX\n",#x,h); if(FAILED(h)) return 1;}while(0)
int main(){
  ID3DBlob *code=nullptr,*err=nullptr;
  HRESULT h=D3DCompile(kShader,sizeof(kShader)-1,0,0,0,"main","ps_4_0",0,0,&code,&err);
  if(err){std::string m=(char*)err->GetBufferPointer(); for(auto&c:m) if(c=='\n'||c=='\r') c=' '; printf("::notice::hlsl %s\n",m.c_str());}
  CHECK(h);
  ComPtr<ID3D11Device> d3d; CHECK(D3D11CreateDevice(0,D3D_DRIVER_TYPE_WARP,0,D3D11_CREATE_DEVICE_BGRA_SUPPORT,0,0,D3D11_SDK_VERSION,&d3d,0,0));
  ComPtr<IDXGIDevice> dxgi; d3d.As(&dxgi);
  ComPtr<ID2D1Factory1> f; CHECK(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,f.GetAddressOf()));
  ComPtr<ID2D1Device> dev; CHECK(f->CreateDevice(dxgi.Get(),&dev));
  ComPtr<ID2D1DeviceContext> dc; CHECK(dev->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE,&dc));
  const int N=200; std::vector<UINT32> px(N*N);
  for(int y=0;y<N;y++) for(int x=0;x<N;x++) px[y*N+x]=((x/10+y/10)&1)?0xFFFFFFFF:0xFF202020;
  auto fmt=D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED);
  ComPtr<ID2D1Bitmap1> src,dst,cpu;
  CHECK(dc->CreateBitmap(D2D1::SizeU(N,N),px.data(),N*4,D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_NONE,fmt),&src));
  CHECK(dc->CreateBitmap(D2D1::SizeU(N,N),0,0,D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET,fmt),&dst));
  CHECK(dc->CreateBitmap(D2D1::SizeU(N,N),0,0,D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_CPU_READ|D2D1_BITMAP_OPTIONS_CANNOT_DRAW,fmt),&cpu));
  ComPtr<ID2D1Effect> fx; CHECK(CreateLiquidGlassEffect(dc.Get(),&fx));
  LiquidGlassParams p={{20,20,180,180},{16,24,1.0f,0.2f},{1.0f,1.0f,0,0}};
  CHECK(SetLiquidGlassParams(fx.Get(),p));
  fx->SetInput(0,src.Get()); fx->SetInput(1,src.Get());
  dc->SetTarget(dst.Get()); dc->BeginDraw(); dc->Clear(D2D1::ColorF(1,0,0)); dc->DrawImage(fx.Get()); CHECK(dc->EndDraw());
  CHECK(cpu->CopyFromBitmap(0,dst.Get(),0));
  D2D1_MAPPED_RECT m; CHECK(cpu->Map(D2D1_MAP_OPTIONS_READ,&m));
  int rim=0,mid=0,red=0;
  for(int y=20;y<180;y++) for(int x=20;x<180;x++){
    UINT32 v=((UINT32*)(m.bits+y*m.pitch))[x]; int d=abs((int)(v&255)-(int)(px[y*N+x]&255));
    bool edge=x<44||x>=156||y<44||y>=156; if(d>40){ if(edge) rim++; else mid++; }
    if((v&0xFFFFFF)==0xFF0000) red++; }
  printf("::notice::changed rim=%d center=%d undrawn=%d\n",rim,mid,red);
  return rim>500?0:2;
}
