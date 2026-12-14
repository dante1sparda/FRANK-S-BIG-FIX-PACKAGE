#pragma once
#include <fstream>
#include <stdio.h>
#include <stdarg.h>
#include <string>
/*
 * D3D9 Hook - Forces 60Hz refresh rate and fixes CreateDevice params
 * Dead Rising OTR crashes on 144Hz monitors because its D3D9 Present
 * params hardcode a refresh rate the display doesn't support in fullscreen.
 *
 * Fix: Hook Direct3DCreate9, return a wrapper IDirect3D9 that
 * intercepts CreateDevice and patches FullScreen_RefreshRateInHz to 0
 * (0 = use current display refresh rate, most compatible)
 */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d9.h>

// Forward declare our wrapper
class D3D9Wrapper;
class D3DDevice9Wrapper;

// ---- IDirect3DDevice9 wrapper ----
class D3DDevice9Wrapper : public IDirect3DDevice9 {
public:
    IDirect3DDevice9* real;
    D3DDevice9Wrapper(IDirect3DDevice9* r) : real(r) {}

    // IUnknown
    HRESULT WINAPI QueryInterface(REFIID r,void** p) override { return real->QueryInterface(r,p); }
    ULONG   WINAPI AddRef()  override { return real->AddRef(); }
    ULONG   WINAPI Release() override { ULONG rc=real->Release(); if(!rc)delete this; return rc; }

    // IDirect3DDevice9 - forward everything
    HRESULT WINAPI TestCooperativeLevel() override { return real->TestCooperativeLevel(); }
    UINT    WINAPI GetAvailableTextureMem() override { return real->GetAvailableTextureMem(); }
    HRESULT WINAPI EvictManagedResources() override { return real->EvictManagedResources(); }
    HRESULT WINAPI GetDirect3D(IDirect3D9** d) override { return real->GetDirect3D(d); }
    HRESULT WINAPI GetDeviceCaps(D3DCAPS9* c) override { return real->GetDeviceCaps(c); }
    HRESULT WINAPI GetDisplayMode(UINT s,D3DDISPLAYMODE* m) override { return real->GetDisplayMode(s,m); }
    HRESULT WINAPI GetCreationParameters(D3DDEVICE_CREATION_PARAMETERS* p) override { return real->GetCreationParameters(p); }
    HRESULT WINAPI SetCursorProperties(UINT x,UINT y,IDirect3DSurface9* s) override { return real->SetCursorProperties(x,y,s); }
    void    WINAPI SetCursorPosition(int x,int y,DWORD f) override { real->SetCursorPosition(x,y,f); }
    BOOL    WINAPI ShowCursor(BOOL b) override { return real->ShowCursor(b); }
    HRESULT WINAPI CreateAdditionalSwapChain(D3DPRESENT_PARAMETERS* p,IDirect3DSwapChain9** s) override { return real->CreateAdditionalSwapChain(p,s); }
    HRESULT WINAPI GetSwapChain(UINT i,IDirect3DSwapChain9** s) override { return real->GetSwapChain(i,s); }
    UINT    WINAPI GetNumberOfSwapChains() override { return real->GetNumberOfSwapChains(); }
    HRESULT WINAPI Reset(D3DPRESENT_PARAMETERS* p) override {
        auto LogR = [](const char* fmt,...){ char b[256];va_list a;va_start(a,fmt);vsprintf_s(b,fmt,a);va_end(a);char dir[MAX_PATH];GetModuleFileNameA(nullptr,dir,MAX_PATH);std::string pa(dir);pa=pa.substr(0,pa.rfind('\\')+1)+"DROTR_Mod.log";std::ofstream f(pa,std::ios::app);if(f.is_open()){f<<"[Reset] "<<b<<"\n";f.flush();}};
        if(p) {
            LogR("Reset called: %dx%d fullscreen=%d refresh=%d", p->BackBufferWidth, p->BackBufferHeight, p->Windowed?0:1, p->FullScreen_RefreshRateInHz);
            p->Windowed = TRUE;
            p->FullScreen_RefreshRateInHz = 0;
            p->PresentationInterval = D3DPRESENT_INTERVAL_DEFAULT;
            p->MultiSampleType = D3DMULTISAMPLE_NONE;
            p->MultiSampleQuality = 0;
            LogR("Reset patched to windowed");
        }
        HRESULT hr = real->Reset(p);
        LogR("Reset result: 0x%08X", hr);
        return hr;
    }
    HRESULT WINAPI Present(const RECT* s,const RECT* d,HWND h,const RGNDATA* r) override {
        static int frameCount = 0;
        if(frameCount++ < 3) {
            char dir[MAX_PATH];GetModuleFileNameA(nullptr,dir,MAX_PATH);std::string pa(dir);pa=pa.substr(0,pa.rfind('\\')+1)+"DROTR_Mod.log";std::ofstream f(pa,std::ios::app);if(f.is_open()){f<<"[Present] frame "<<frameCount<<"\n";f.flush();}
        }
        return real->Present(s,d,h,r);
    }
    HRESULT WINAPI GetBackBuffer(UINT sc,UINT i,D3DBACKBUFFER_TYPE t,IDirect3DSurface9** s) override { return real->GetBackBuffer(sc,i,t,s); }
    HRESULT WINAPI GetRasterStatus(UINT sc,D3DRASTER_STATUS* s) override { return real->GetRasterStatus(sc,s); }
    HRESULT WINAPI SetDialogBoxMode(BOOL b) override { return real->SetDialogBoxMode(b); }
    void    WINAPI SetGammaRamp(UINT sc,DWORD f,const D3DGAMMARAMP* r) override { real->SetGammaRamp(sc,f,r); }
    void    WINAPI GetGammaRamp(UINT sc,D3DGAMMARAMP* r) override { real->GetGammaRamp(sc,r); }
    HRESULT WINAPI CreateTexture(UINT w,UINT h,UINT l,DWORD u,D3DFORMAT f,D3DPOOL p,IDirect3DTexture9** t,HANDLE* sh) override { return real->CreateTexture(w,h,l,u,f,p,t,sh); }
    HRESULT WINAPI CreateVolumeTexture(UINT w,UINT h,UINT d,UINT l,DWORD u,D3DFORMAT f,D3DPOOL p,IDirect3DVolumeTexture9** t,HANDLE* sh) override { return real->CreateVolumeTexture(w,h,d,l,u,f,p,t,sh); }
    HRESULT WINAPI CreateCubeTexture(UINT e,UINT l,DWORD u,D3DFORMAT f,D3DPOOL p,IDirect3DCubeTexture9** t,HANDLE* sh) override { return real->CreateCubeTexture(e,l,u,f,p,t,sh); }
    HRESULT WINAPI CreateVertexBuffer(UINT l,DWORD u,DWORD fvf,D3DPOOL p,IDirect3DVertexBuffer9** vb,HANDLE* sh) override { return real->CreateVertexBuffer(l,u,fvf,p,vb,sh); }
    HRESULT WINAPI CreateIndexBuffer(UINT l,DWORD u,D3DFORMAT f,D3DPOOL p,IDirect3DIndexBuffer9** ib,HANDLE* sh) override { return real->CreateIndexBuffer(l,u,f,p,ib,sh); }
    HRESULT WINAPI CreateRenderTarget(UINT w,UINT h,D3DFORMAT f,D3DMULTISAMPLE_TYPE ms,DWORD mq,BOOL l,IDirect3DSurface9** s,HANDLE* sh) override { return real->CreateRenderTarget(w,h,f,ms,mq,l,s,sh); }
    HRESULT WINAPI CreateDepthStencilSurface(UINT w,UINT h,D3DFORMAT f,D3DMULTISAMPLE_TYPE ms,DWORD mq,BOOL d,IDirect3DSurface9** s,HANDLE* sh) override { return real->CreateDepthStencilSurface(w,h,f,ms,mq,d,s,sh); }
    HRESULT WINAPI UpdateSurface(IDirect3DSurface9* s,const RECT* sr,IDirect3DSurface9* d,const POINT* dp) override { return real->UpdateSurface(s,sr,d,dp); }
    HRESULT WINAPI UpdateTexture(IDirect3DBaseTexture9* s,IDirect3DBaseTexture9* d) override { return real->UpdateTexture(s,d); }
    HRESULT WINAPI GetRenderTargetData(IDirect3DSurface9* rt,IDirect3DSurface9* ds) override { return real->GetRenderTargetData(rt,ds); }
    HRESULT WINAPI GetFrontBufferData(UINT sc,IDirect3DSurface9* ds) override { return real->GetFrontBufferData(sc,ds); }
    HRESULT WINAPI StretchRect(IDirect3DSurface9* ss,const RECT* sr,IDirect3DSurface9* ds,const RECT* dr,D3DTEXTUREFILTERTYPE f) override { return real->StretchRect(ss,sr,ds,dr,f); }
    HRESULT WINAPI ColorFill(IDirect3DSurface9* s,const RECT* r,D3DCOLOR c) override { return real->ColorFill(s,r,c); }
    HRESULT WINAPI CreateOffscreenPlainSurface(UINT w,UINT h,D3DFORMAT f,D3DPOOL p,IDirect3DSurface9** s,HANDLE* sh) override { return real->CreateOffscreenPlainSurface(w,h,f,p,s,sh); }
    HRESULT WINAPI SetRenderTarget(DWORD i,IDirect3DSurface9* rt) override { return real->SetRenderTarget(i,rt); }
    HRESULT WINAPI GetRenderTarget(DWORD i,IDirect3DSurface9** rt) override { return real->GetRenderTarget(i,rt); }
    HRESULT WINAPI SetDepthStencilSurface(IDirect3DSurface9* ds) override { return real->SetDepthStencilSurface(ds); }
    HRESULT WINAPI GetDepthStencilSurface(IDirect3DSurface9** ds) override { return real->GetDepthStencilSurface(ds); }
    HRESULT WINAPI BeginScene() override { return real->BeginScene(); }
    HRESULT WINAPI EndScene() override { return real->EndScene(); }
    HRESULT WINAPI Clear(DWORD c,const D3DRECT* r,DWORD f,D3DCOLOR col,float z,DWORD s) override { return real->Clear(c,r,f,col,z,s); }
    HRESULT WINAPI SetTransform(D3DTRANSFORMSTATETYPE t,const D3DMATRIX* m) override { return real->SetTransform(t,m); }
    HRESULT WINAPI GetTransform(D3DTRANSFORMSTATETYPE t,D3DMATRIX* m) override { return real->GetTransform(t,m); }
    HRESULT WINAPI MultiplyTransform(D3DTRANSFORMSTATETYPE t,const D3DMATRIX* m) override { return real->MultiplyTransform(t,m); }
    HRESULT WINAPI SetViewport(const D3DVIEWPORT9* v) override { return real->SetViewport(v); }
    HRESULT WINAPI GetViewport(D3DVIEWPORT9* v) override { return real->GetViewport(v); }
    HRESULT WINAPI SetMaterial(const D3DMATERIAL9* m) override { return real->SetMaterial(m); }
    HRESULT WINAPI GetMaterial(D3DMATERIAL9* m) override { return real->GetMaterial(m); }
    HRESULT WINAPI SetLight(DWORD i,const D3DLIGHT9* l) override { return real->SetLight(i,l); }
    HRESULT WINAPI GetLight(DWORD i,D3DLIGHT9* l) override { return real->GetLight(i,l); }
    HRESULT WINAPI LightEnable(DWORD i,BOOL e) override { return real->LightEnable(i,e); }
    HRESULT WINAPI GetLightEnable(DWORD i,BOOL* e) override { return real->GetLightEnable(i,e); }
    HRESULT WINAPI SetClipPlane(DWORD i,const float* p) override { return real->SetClipPlane(i,p); }
    HRESULT WINAPI GetClipPlane(DWORD i,float* p) override { return real->GetClipPlane(i,p); }
    HRESULT WINAPI SetRenderState(D3DRENDERSTATETYPE s,DWORD v) override { return real->SetRenderState(s,v); }
    HRESULT WINAPI GetRenderState(D3DRENDERSTATETYPE s,DWORD* v) override { return real->GetRenderState(s,v); }
    HRESULT WINAPI CreateStateBlock(D3DSTATEBLOCKTYPE t,IDirect3DStateBlock9** sb) override { return real->CreateStateBlock(t,sb); }
    HRESULT WINAPI BeginStateBlock() override { return real->BeginStateBlock(); }
    HRESULT WINAPI EndStateBlock(IDirect3DStateBlock9** sb) override { return real->EndStateBlock(sb); }
    HRESULT WINAPI SetClipStatus(const D3DCLIPSTATUS9* cs) override { return real->SetClipStatus(cs); }
    HRESULT WINAPI GetClipStatus(D3DCLIPSTATUS9* cs) override { return real->GetClipStatus(cs); }
    HRESULT WINAPI GetTexture(DWORD s,IDirect3DBaseTexture9** t) override { return real->GetTexture(s,t); }
    HRESULT WINAPI SetTexture(DWORD s,IDirect3DBaseTexture9* t) override { return real->SetTexture(s,t); }
    HRESULT WINAPI GetTextureStageState(DWORD s,D3DTEXTURESTAGESTATETYPE t,DWORD* v) override { return real->GetTextureStageState(s,t,v); }
    HRESULT WINAPI SetTextureStageState(DWORD s,D3DTEXTURESTAGESTATETYPE t,DWORD v) override { return real->SetTextureStageState(s,t,v); }
    HRESULT WINAPI GetSamplerState(DWORD s,D3DSAMPLERSTATETYPE t,DWORD* v) override { return real->GetSamplerState(s,t,v); }
    HRESULT WINAPI SetSamplerState(DWORD s,D3DSAMPLERSTATETYPE t,DWORD v) override { return real->SetSamplerState(s,t,v); }
    HRESULT WINAPI ValidateDevice(DWORD* np) override { return real->ValidateDevice(np); }
    HRESULT WINAPI SetPaletteEntries(UINT p,const PALETTEENTRY* e) override { return real->SetPaletteEntries(p,e); }
    HRESULT WINAPI GetPaletteEntries(UINT p,PALETTEENTRY* e) override { return real->GetPaletteEntries(p,e); }
    HRESULT WINAPI SetCurrentTexturePalette(UINT p) override { return real->SetCurrentTexturePalette(p); }
    HRESULT WINAPI GetCurrentTexturePalette(UINT* p) override { return real->GetCurrentTexturePalette(p); }
    HRESULT WINAPI SetScissorRect(const RECT* r) override { return real->SetScissorRect(r); }
    HRESULT WINAPI GetScissorRect(RECT* r) override { return real->GetScissorRect(r); }
    HRESULT WINAPI SetSoftwareVertexProcessing(BOOL b) override { return real->SetSoftwareVertexProcessing(b); }
    BOOL    WINAPI GetSoftwareVertexProcessing() override { return real->GetSoftwareVertexProcessing(); }
    HRESULT WINAPI SetNPatchMode(float n) override { return real->SetNPatchMode(n); }
    float   WINAPI GetNPatchMode() override { return real->GetNPatchMode(); }
    HRESULT WINAPI DrawPrimitive(D3DPRIMITIVETYPE t,UINT s,UINT c) override { return real->DrawPrimitive(t,s,c); }
    HRESULT WINAPI DrawIndexedPrimitive(D3DPRIMITIVETYPE t,INT b,UINT mn,UINT nc,UINT si,UINT pc) override { return real->DrawIndexedPrimitive(t,b,mn,nc,si,pc); }
    HRESULT WINAPI DrawPrimitiveUP(D3DPRIMITIVETYPE t,UINT c,const void* d,UINT s) override { return real->DrawPrimitiveUP(t,c,d,s); }
    HRESULT WINAPI DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE t,UINT mn,UINT nc,UINT pc,const void* id,D3DFORMAT f,const void* vd,UINT vs) override { return real->DrawIndexedPrimitiveUP(t,mn,nc,pc,id,f,vd,vs); }
    HRESULT WINAPI ProcessVertices(UINT ss,UINT ds,UINT vc,IDirect3DVertexBuffer9* dvb,IDirect3DVertexDeclaration9* vd,DWORD f) override { return real->ProcessVertices(ss,ds,vc,dvb,vd,f); }
    HRESULT WINAPI CreateVertexDeclaration(const D3DVERTEXELEMENT9* e,IDirect3DVertexDeclaration9** vd) override { return real->CreateVertexDeclaration(e,vd); }
    HRESULT WINAPI SetVertexDeclaration(IDirect3DVertexDeclaration9* vd) override { return real->SetVertexDeclaration(vd); }
    HRESULT WINAPI GetVertexDeclaration(IDirect3DVertexDeclaration9** vd) override { return real->GetVertexDeclaration(vd); }
    HRESULT WINAPI SetFVF(DWORD fvf) override { return real->SetFVF(fvf); }
    HRESULT WINAPI GetFVF(DWORD* fvf) override { return real->GetFVF(fvf); }
    HRESULT WINAPI CreateVertexShader(const DWORD* f,IDirect3DVertexShader9** vs) override { return real->CreateVertexShader(f,vs); }
    HRESULT WINAPI SetVertexShader(IDirect3DVertexShader9* vs) override { return real->SetVertexShader(vs); }
    HRESULT WINAPI GetVertexShader(IDirect3DVertexShader9** vs) override { return real->GetVertexShader(vs); }
    HRESULT WINAPI SetVertexShaderConstantF(UINT r,const float* d,UINT c) override { return real->SetVertexShaderConstantF(r,d,c); }
    HRESULT WINAPI GetVertexShaderConstantF(UINT r,float* d,UINT c) override { return real->GetVertexShaderConstantF(r,d,c); }
    HRESULT WINAPI SetVertexShaderConstantI(UINT r,const int* d,UINT c) override { return real->SetVertexShaderConstantI(r,d,c); }
    HRESULT WINAPI GetVertexShaderConstantI(UINT r,int* d,UINT c) override { return real->GetVertexShaderConstantI(r,d,c); }
    HRESULT WINAPI SetVertexShaderConstantB(UINT r,const BOOL* d,UINT c) override { return real->SetVertexShaderConstantB(r,d,c); }
    HRESULT WINAPI GetVertexShaderConstantB(UINT r,BOOL* d,UINT c) override { return real->GetVertexShaderConstantB(r,d,c); }
    HRESULT WINAPI SetStreamSource(UINT s,IDirect3DVertexBuffer9* vb,UINT o,UINT st) override { return real->SetStreamSource(s,vb,o,st); }
    HRESULT WINAPI GetStreamSource(UINT s,IDirect3DVertexBuffer9** vb,UINT* o,UINT* st) override { return real->GetStreamSource(s,vb,o,st); }
    HRESULT WINAPI SetStreamSourceFreq(UINT s,UINT f) override { return real->SetStreamSourceFreq(s,f); }
    HRESULT WINAPI GetStreamSourceFreq(UINT s,UINT* f) override { return real->GetStreamSourceFreq(s,f); }
    HRESULT WINAPI SetIndices(IDirect3DIndexBuffer9* ib) override { return real->SetIndices(ib); }
    HRESULT WINAPI GetIndices(IDirect3DIndexBuffer9** ib) override { return real->GetIndices(ib); }
    HRESULT WINAPI CreatePixelShader(const DWORD* f,IDirect3DPixelShader9** ps) override { return real->CreatePixelShader(f,ps); }
    HRESULT WINAPI SetPixelShader(IDirect3DPixelShader9* ps) override { return real->SetPixelShader(ps); }
    HRESULT WINAPI GetPixelShader(IDirect3DPixelShader9** ps) override { return real->GetPixelShader(ps); }
    HRESULT WINAPI SetPixelShaderConstantF(UINT r,const float* d,UINT c) override { return real->SetPixelShaderConstantF(r,d,c); }
    HRESULT WINAPI GetPixelShaderConstantF(UINT r,float* d,UINT c) override { return real->GetPixelShaderConstantF(r,d,c); }
    HRESULT WINAPI SetPixelShaderConstantI(UINT r,const int* d,UINT c) override { return real->SetPixelShaderConstantI(r,d,c); }
    HRESULT WINAPI GetPixelShaderConstantI(UINT r,int* d,UINT c) override { return real->GetPixelShaderConstantI(r,d,c); }
    HRESULT WINAPI SetPixelShaderConstantB(UINT r,const BOOL* d,UINT c) override { return real->SetPixelShaderConstantB(r,d,c); }
    HRESULT WINAPI GetPixelShaderConstantB(UINT r,BOOL* d,UINT c) override { return real->GetPixelShaderConstantB(r,d,c); }
    HRESULT WINAPI DrawRectPatch(UINT h,const float* nc,const D3DRECTPATCH_INFO* i) override { return real->DrawRectPatch(h,nc,i); }
    HRESULT WINAPI DrawTriPatch(UINT h,const float* nc,const D3DTRIPATCH_INFO* i) override { return real->DrawTriPatch(h,nc,i); }
    HRESULT WINAPI DeletePatch(UINT h) override { return real->DeletePatch(h); }
    HRESULT WINAPI CreateQuery(D3DQUERYTYPE t,IDirect3DQuery9** q) override { return real->CreateQuery(t,q); }
};

// ---- IDirect3D9 wrapper ----
class D3D9Wrapper : public IDirect3D9 {
public:
    IDirect3D9* real;
    D3D9Wrapper(IDirect3D9* r) : real(r) {}

    HRESULT WINAPI QueryInterface(REFIID r,void** p) override { return real->QueryInterface(r,p); }
    ULONG   WINAPI AddRef()  override { return real->AddRef(); }
    ULONG   WINAPI Release() override { ULONG rc=real->Release(); if(!rc)delete this; return rc; }
    HRESULT WINAPI RegisterSoftwareDevice(void* f) override { return real->RegisterSoftwareDevice(f); }
    UINT    WINAPI GetAdapterCount() override { return real->GetAdapterCount(); }
    HRESULT WINAPI GetAdapterIdentifier(UINT a,DWORD f,D3DADAPTER_IDENTIFIER9* id) override { return real->GetAdapterIdentifier(a,f,id); }
    UINT    WINAPI GetAdapterModeCount(UINT a,D3DFORMAT f) override { return real->GetAdapterModeCount(a,f); }
    HRESULT WINAPI EnumAdapterModes(UINT a,D3DFORMAT f,UINT m,D3DDISPLAYMODE* dm) override { return real->EnumAdapterModes(a,f,m,dm); }
    HRESULT WINAPI GetAdapterDisplayMode(UINT a,D3DDISPLAYMODE* m) override { return real->GetAdapterDisplayMode(a,m); }
    HRESULT WINAPI CheckDeviceType(UINT a,D3DDEVTYPE t,D3DFORMAT af,D3DFORMAT bf,BOOL w) override { return real->CheckDeviceType(a,t,af,bf,w); }
    HRESULT WINAPI CheckDeviceFormat(UINT a,D3DDEVTYPE t,D3DFORMAT af,DWORD u,D3DRESOURCETYPE rt,D3DFORMAT cf) override { return real->CheckDeviceFormat(a,t,af,u,rt,cf); }
    HRESULT WINAPI CheckDeviceMultiSampleType(UINT a,D3DDEVTYPE t,D3DFORMAT f,BOOL w,D3DMULTISAMPLE_TYPE ms,DWORD* mq) override { return real->CheckDeviceMultiSampleType(a,t,f,w,ms,mq); }
    HRESULT WINAPI CheckDepthStencilMatch(UINT a,D3DDEVTYPE t,D3DFORMAT af,D3DFORMAT rf,D3DFORMAT df) override { return real->CheckDepthStencilMatch(a,t,af,rf,df); }
    HRESULT WINAPI CheckDeviceFormatConversion(UINT a,D3DDEVTYPE t,D3DFORMAT sf,D3DFORMAT tf) override { return real->CheckDeviceFormatConversion(a,t,sf,tf); }
    HRESULT WINAPI GetDeviceCaps(UINT a,D3DDEVTYPE t,D3DCAPS9* c) override { return real->GetDeviceCaps(a,t,c); }
    HMONITOR WINAPI GetAdapterMonitor(UINT a) override { return real->GetAdapterMonitor(a); }

    // THE KEY FIX: intercept CreateDevice and patch presentation params
    HRESULT WINAPI CreateDevice(UINT adapter, D3DDEVTYPE devType, HWND hFocusWnd,
        DWORD behaviorFlags, D3DPRESENT_PARAMETERS* pp, IDirect3DDevice9** dev) override
    {
        // Log inline since we can't extern across TUs easily
        auto LogLocal = [](const char* fmt, ...) {
            char buf[512]; va_list a; va_start(a,fmt); vsprintf_s(buf,fmt,a); va_end(a);
            char dir[MAX_PATH]; GetModuleFileNameA(nullptr,dir,MAX_PATH);
            std::string p(dir); p=p.substr(0,p.rfind('\\')+1)+"DROTR_Mod.log";
            std::ofstream f(p,std::ios::app);
            if(f.is_open()){SYSTEMTIME t;GetLocalTime(&t);char ts[32];sprintf_s(ts,"[%02d:%02d:%02d] ",t.wHour,t.wMinute,t.wSecond);f<<ts<<buf<<"\n";f.flush();}
        };
        // Force NVIDIA adapter (adapter 1) instead of Intel iGPU (adapter 0)
        UINT totalAdapters = real->GetAdapterCount();
        LogLocal("CreateDevice called: adapter=%d totalAdapters=%d", adapter, totalAdapters);
        if(adapter == 0 && totalAdapters > 1) {
            adapter = 1;
            LogLocal("Forced to adapter 1 (NVIDIA RTX 4070)");
        }

        if(pp) {
            LogLocal("D3D9 CreateDevice: %dx%d fullscreen=%d refresh=%d interval=%d",
                pp->BackBufferWidth, pp->BackBufferHeight,
                pp->Windowed?0:1, pp->FullScreen_RefreshRateInHz,
                pp->PresentationInterval);
            // Fix 1: Force windowed mode - avoids fullscreen exclusive crashes
            // on systems where the game window is on a different adapter
            pp->Windowed = TRUE;
            pp->FullScreen_RefreshRateInHz = 0;
            // Fix 2: Use INTERVAL_DEFAULT for maximum compatibility
            pp->PresentationInterval = D3DPRESENT_INTERVAL_DEFAULT;
            // Fix 3: Ensure back buffer format is compatible
            pp->BackBufferFormat = D3DFMT_X8R8G8B8;
            // Fix 4: Disable multisampling which can fail on some configs
            pp->MultiSampleType = D3DMULTISAMPLE_NONE;
            pp->MultiSampleQuality = 0;
            // Fix 5: Use 1 back buffer
            if(pp->BackBufferCount == 0) pp->BackBufferCount = 1;
            LogLocal("D3D9 CreateDevice patched: refresh forced to 0");
        }
        IDirect3DDevice9* realDev = nullptr;
        HRESULT hr = real->CreateDevice(adapter,devType,hFocusWnd,behaviorFlags,pp,&realDev);
        LogLocal("D3D9 CreateDevice result: 0x%08X", hr);
        if(SUCCEEDED(hr) && realDev) {
            *dev = new D3DDevice9Wrapper(realDev);
            return hr;
        }
        // If HAL failed, try with software vertex processing
        if(FAILED(hr)) {
            LogLocal("HAL CreateDevice failed, trying software VP...");
            behaviorFlags = D3DCREATE_SOFTWARE_VERTEXPROCESSING;
            hr = real->CreateDevice(adapter,devType,hFocusWnd,behaviorFlags,pp,&realDev);
            LogLocal("Software VP result: 0x%08X", hr);
            if(SUCCEEDED(hr) && realDev) { *dev = new D3DDevice9Wrapper(realDev); return hr; }
        }
        return hr;
    }
};

// Hook function - replaces Direct3DCreate9
inline IDirect3D9* HookedDirect3DCreate9(UINT sdkVersion) {
    // Load real d3d9.dll from system
    static HMODULE hD3D9 = nullptr;
    if(!hD3D9) {
        char path[MAX_PATH];
        GetSystemDirectoryA(path, MAX_PATH);
        strcat_s(path, "\\d3d9.dll");
        hD3D9 = LoadLibraryA(path);
    }
    if(!hD3D9) return nullptr;
    typedef IDirect3D9*(WINAPI* tCreate)(UINT);
    tCreate realCreate = (tCreate)GetProcAddress(hD3D9, "Direct3DCreate9");
    if(!realCreate) return nullptr;
    IDirect3D9* real = realCreate(sdkVersion);
    if(!real) return nullptr;
    return new D3D9Wrapper(real);
}
