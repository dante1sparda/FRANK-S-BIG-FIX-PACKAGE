/*
 * Frank's Special Package v1.6
 * Dead Rising 2: Off The Record PC Mod
 * Simplified - stable overlay via WM_TIMER
 */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <xinput.h>
#include <psapi.h>
#include <d3d9.h>
#include <stdio.h>
#include <stdint.h>
#include <string>
#include <fstream>
#include <thread>
#include <atomic>
#include <chrono>

#pragma comment(lib, "xinput.lib")
#pragma comment(lib, "psapi.lib")
#pragma comment(lib, "d3d9.lib")

// ============================================================
//  Bink proxy
// ============================================================
static HMODULE g_hBink=nullptr;
static FARPROC pBinkWait=0,pBinkDoFrame=0,pBinkGoto=0,pBinkShouldSkip=0;
static FARPROC pBinkRegisterFrameBuffers=0,pBinkSetVolume=0,pBinkOpen=0;
static FARPROC pBinkPause=0,pBinkSetSoundTrack=0,pBinkSetSoundSystem=0;
static FARPROC pBinkOpenDirectSound=0,pBinkNextFrame=0,pBinkGetFrameBuffersInfo=0;
static FARPROC pBinkClose=0,pBinkSetMemory=0,pBinkSetSpeakerVolumes=0;

#define BINK_EXPORT extern "C" __declspec(dllexport)
BINK_EXPORT int   __stdcall BinkWait(void* b)                        { return pBinkWait?((int(__stdcall*)(void*))pBinkWait)(b):1; }
BINK_EXPORT int   __stdcall BinkDoFrame(void* b)                     { return pBinkDoFrame?((int(__stdcall*)(void*))pBinkDoFrame)(b):0; }
BINK_EXPORT void  __stdcall BinkGoto(void* b,int f,int fl)           { if(pBinkGoto)((void(__stdcall*)(void*,int,int))pBinkGoto)(b,f,fl); }
BINK_EXPORT int   __stdcall BinkShouldSkip(void* b)                  { return pBinkShouldSkip?((int(__stdcall*)(void*))pBinkShouldSkip)(b):0; }
BINK_EXPORT int   __stdcall BinkRegisterFrameBuffers(void* b,void* u){ return pBinkRegisterFrameBuffers?((int(__stdcall*)(void*,void*))pBinkRegisterFrameBuffers)(b,u):0; }
BINK_EXPORT void  __stdcall BinkSetVolume(void* b,int t,int v)       { if(pBinkSetVolume)((void(__stdcall*)(void*,int,int))pBinkSetVolume)(b,t,v); }
BINK_EXPORT void* __stdcall BinkOpen(const char* n,uint32_t f)       { return pBinkOpen?((void*(__stdcall*)(const char*,uint32_t))pBinkOpen)(n,f):nullptr; }
BINK_EXPORT void  __stdcall BinkPause(void* b,int p)                 { if(pBinkPause)((void(__stdcall*)(void*,int))pBinkPause)(b,p); }
BINK_EXPORT void  __stdcall BinkSetSoundTrack(uint32_t t,uint32_t* r){ if(pBinkSetSoundTrack)((void(__stdcall*)(uint32_t,uint32_t*))pBinkSetSoundTrack)(t,r); }
BINK_EXPORT int   __stdcall BinkSetSoundSystem(void* o,uintptr_t p)  { return pBinkSetSoundSystem?((int(__stdcall*)(void*,uintptr_t))pBinkSetSoundSystem)(o,p):0; }
BINK_EXPORT void* __stdcall BinkOpenDirectSound(void* ds)            { return pBinkOpenDirectSound?((void*(__stdcall*)(void*))pBinkOpenDirectSound)(ds):nullptr; }
BINK_EXPORT void  __stdcall BinkNextFrame(void* b)                   { if(pBinkNextFrame)((void(__stdcall*)(void*))pBinkNextFrame)(b); }
BINK_EXPORT int   __stdcall BinkGetFrameBuffersInfo(void* b,void* i) { return pBinkGetFrameBuffersInfo?((int(__stdcall*)(void*,void*))pBinkGetFrameBuffersInfo)(b,i):0; }
BINK_EXPORT void  __stdcall BinkClose(void* b)                       { if(pBinkClose)((void(__stdcall*)(void*))pBinkClose)(b); }
BINK_EXPORT void  __stdcall BinkSetMemory(void* a,void* b)           { if(pBinkSetMemory)((void(__stdcall*)(void*,void*))pBinkSetMemory)(a,b); }
BINK_EXPORT void  __stdcall BinkSetSpeakerVolumes(void* b,int* v,int* p,int t,int f){ if(pBinkSetSpeakerVolumes)((void(__stdcall*)(void*,int*,int*,int,int))pBinkSetSpeakerVolumes)(b,v,p,t,f); }

extern "C" {
    __declspec(dllexport) HRESULT WINAPI XLiveInitialize(void*)                          { return S_OK; }
    __declspec(dllexport) HRESULT WINAPI XLiveUninitialize()                             { return S_OK; }
    __declspec(dllexport) HRESULT WINAPI XLiveInput(void*)                               { return S_OK; }
    __declspec(dllexport) HRESULT WINAPI XLiveRender()                                   { return S_OK; }
    __declspec(dllexport) HRESULT WINAPI XLiveOnDestroyDevice()                          { return S_OK; }
    __declspec(dllexport) HRESULT WINAPI XLiveOnResetDevice()                            { return S_OK; }
    __declspec(dllexport) HRESULT WINAPI XHVCreateEngine(void*,void*,void**)             { return S_OK; }
    __declspec(dllexport) DWORD   WINAPI XLivePBufferAllocate(DWORD s,void** b)          { if(b)*b=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,s?s:1);return 0; }
    __declspec(dllexport) DWORD   WINAPI XLivePBufferFree(void* b)                       { if(b)HeapFree(GetProcessHeap(),0,b);return 0; }
    __declspec(dllexport) HRESULT WINAPI XLivePreTranslateMessage(void*)                 { return S_FALSE; }
    __declspec(dllexport) HRESULT WINAPI XLiveProtectData(void*,DWORD,void*,DWORD*,void*){ return S_OK; }
    __declspec(dllexport) HRESULT WINAPI XLiveUnprotectData(void*,DWORD,void*,DWORD*,void*){ return S_OK; }
}

// ============================================================
//  Globals
// ============================================================
static std::string GetGameDir() {
    char buf[MAX_PATH];GetModuleFileNameA(nullptr,buf,MAX_PATH);
    std::string s(buf);return s.substr(0,s.rfind('\\')+1);
}
static void Log(const char* fmt,...) {
    char buf[512];va_list a;va_start(a,fmt);vsprintf_s(buf,fmt,a);va_end(a);
    std::ofstream f(GetGameDir()+"DROTR_Mod.log",std::ios::app);
    if(f.is_open()){SYSTEMTIME t;GetLocalTime(&t);char ts[32];sprintf_s(ts,"[%02d:%02d:%02d] ",t.wHour,t.wMinute,t.wSecond);f<<ts<<buf<<"\n";f.flush();}
}

static int   g_TargetFPS = 144;
static int   g_MenuKey   = VK_F5;
static bool  g_ShowFPS   = true;
static HWND  g_Wnd       = nullptr;
static std::atomic<bool> g_Running{false};
static float g_FPS       = 0.0f;
static bool  g_EnableOverlay = false;  // [Overlay] EnableOverlay=1 to try the menu
static bool  g_FPSPatch      = false;  // [Framerate] ExperimentalFPSPatch=1
static int   g_KeyUp=VK_F6, g_KeyDown=VK_F7, g_KeySelect=VK_F8;  // arrows/Enter are bound in-game
static std::atomic<bool> g_Dirty{true};

struct Menu { bool visible=false,godMode=false,infAmmo=false,freeCam=false,noClip=false,timeStop=false; int sel=0; };
static Menu g_Menu;
static const char* ITEMS[]={"God Mode","Infinite Money + PP","Ghost Mode","Unlimited Durability","Unlimited Survivor HP","-- Close --"};

// ============================================================
//  Present hook for FPS counting only (no drawing)
// ============================================================
typedef HRESULT(WINAPI* tPresent)(IDirect3DDevice9*,const RECT*,const RECT*,HWND,const RGNDATA*);
static tPresent g_OrigPresent=nullptr;
static int   g_FrameCount=0;
static auto  g_LastFPSTime=std::chrono::high_resolution_clock::now();

static HRESULT WINAPI HookedPresent(IDirect3DDevice9* dev,const RECT* s,const RECT* d,HWND h,const RGNDATA* r) {
    g_FrameCount++;
    auto now=std::chrono::high_resolution_clock::now();
    float el=std::chrono::duration<float>(now-g_LastFPSTime).count();
    if(el>=0.5f){g_FPS=(float)g_FrameCount/el;g_FrameCount=0;g_LastFPSTime=now;}
    return g_OrigPresent(dev,s,d,h,r);
}

static void InstallPresentHook() {
    HMODULE hD3D9=GetModuleHandleA("d3d9.dll");
    if(!hD3D9) return;
    MODULEINFO mi={};GetModuleInformation(GetCurrentProcess(),hD3D9,&mi,sizeof(mi));
    Log("d3d9.dll at 0x%X",(uint32_t)(uintptr_t)mi.lpBaseOfDll);
    IDirect3D9* d3d=Direct3DCreate9(D3D_SDK_VERSION);
    if(!d3d) return;
    D3DPRESENT_PARAMETERS pp={};pp.Windowed=TRUE;pp.SwapEffect=D3DSWAPEFFECT_DISCARD;
    IDirect3DDevice9* dev=nullptr;
    d3d->CreateDevice(0,D3DDEVTYPE_HAL,GetDesktopWindow(),D3DCREATE_SOFTWARE_VERTEXPROCESSING,&pp,&dev);
    d3d->Release();
    if(!dev) return;
    void** vtbl=*(void***)dev;
    uint8_t* pPresent=(uint8_t*)vtbl[17];
    dev->Release();
    Log("Present at 0x%X",(uint32_t)(uintptr_t)pPresent);
    // Follow JMP chain
    for(int i=0;i<8&&pPresent[0]==0xE9;i++){
        intptr_t rel=*(int32_t*)(pPresent+1);
        uint8_t* target=(uint8_t*)((uintptr_t)pPresent+5+(intptr_t)rel);
        Log("JMP %d: 0x%X->0x%X",i,(uint32_t)(uintptr_t)pPresent,(uint32_t)(uintptr_t)target);
        pPresent=target;
    }
    if(pPresent[0]==0xE9){Log("Too many JMPs");return;}
    // Save and patch
    uint8_t orig[5];memcpy(orig,pPresent,5);
    intptr_t jmp=(intptr_t)HookedPresent-(intptr_t)pPresent-5;
    uint8_t* tramp=(uint8_t*)VirtualAlloc(nullptr,16,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);
    if(!tramp) return;
    memcpy(tramp,orig,5);
    uintptr_t ret=(uintptr_t)pPresent+5;
    tramp[5]=0x68;*(uint32_t*)(tramp+6)=(uint32_t)ret;tramp[10]=0xC3;
    g_OrigPresent=(tPresent)tramp;
    DWORD old;VirtualProtect(pPresent,5,PAGE_EXECUTE_READWRITE,&old);
    pPresent[0]=0xE9;*(int32_t*)(pPresent+1)=(int32_t)jmp;
    VirtualProtect(pPresent,5,old,&old);
    FlushInstructionCache(GetCurrentProcess(),pPresent,5);
    Log("Present hooked for FPS counting");
}

// ============================================================
//  AOB cheats
// ============================================================
static uintptr_t g_DurAddr=0,g_SurHPAddr=0;
static uint8_t   g_DurOrig[8]={},g_SurOrig[8]={};

static uintptr_t AOBScan(const uint8_t* pat,const char* mask) {
    // Only scan .text section (0x1000-0x857000) - much faster than full image
    uintptr_t base=(uintptr_t)GetModuleHandle(nullptr);
    uintptr_t start=base+0x1000;
    uintptr_t end  =base+0x857000;
    size_t mlen=strlen(mask);
    for(uintptr_t i=start;i<end-mlen;i++){
        bool ok=true;
        for(size_t j=0;j<mlen;j++) if(mask[j]=='x'&&((uint8_t*)i)[j]!=pat[j]){ok=false;break;}
        if(ok) return i;
    }
    return 0;
}
static void PatchMem(uintptr_t a,const uint8_t* b,size_t n){DWORD o;VirtualProtect((void*)a,n,PAGE_EXECUTE_READWRITE,&o);memcpy((void*)a,b,n);VirtualProtect((void*)a,n,o,&o);FlushInstructionCache(GetCurrentProcess(),(void*)a,n);}

static void FindCheats(){
    const uint8_t dp[]={0xF3,0x0F,0x11,0x86,0xEC,0x00,0x00,0x00,0x74,0x2A,0xD9,0x44,0x24,0x14};
    g_DurAddr=AOBScan(dp,"xxxxxxxxxxxxxx");
    if(g_DurAddr){memcpy(g_DurOrig,(void*)g_DurAddr,8);Log("Durability: 0x%X",(uint32_t)g_DurAddr);}
    const uint8_t sp[]={0xF3,0x0F,0x11,0x80,0x60,0x01,0x00,0x00,0x5E,0xC2,0x04,0x00};
    g_SurHPAddr=AOBScan(sp,"xxxxxxxxxxxx");
    if(g_SurHPAddr){memcpy(g_SurOrig,(void*)g_SurHPAddr,8);Log("SurvivorHP: 0x%X",(uint32_t)g_SurHPAddr);}
}

static void SetDurability(bool on){if(!g_DurAddr)return;if(on){uint8_t p[]={0xF3,0x0F,0x10,0x86,0xEC,0x00,0x00,0x00};PatchMem(g_DurAddr,p,8);}else PatchMem(g_DurAddr,g_DurOrig,8);Log("Durability %s",on?"ON":"OFF");}
static void SetSurHP(bool on){if(!g_SurHPAddr)return;if(on){uint8_t p[]={0xF3,0x0F,0x10,0x80,0x60,0x01,0x00,0x00};PatchMem(g_SurHPAddr,p,8);}else PatchMem(g_SurHPAddr,g_SurOrig,8);Log("SurvivorHP %s",on?"ON":"OFF");}

// ============================================================
//  Overlay - completely separate thread with its own window
// ============================================================
static HWND g_OverlayWnd=nullptr;

static void GDIText(HDC hdc,int x,int y,const char* t,COLORREF c){
    SetTextColor(hdc,RGB(1,1,1));TextOutA(hdc,x+1,y+1,t,(int)strlen(t)); // (1,1,1): pure black would be keyed transparent
    SetTextColor(hdc,c);TextOutA(hdc,x,y,t,(int)strlen(t));
}

// Draw into a memory bitmap and copy it over in one go, so nothing flickers.
static void PaintOverlay(HWND hw,HDC target){
    RECT rc;GetClientRect(hw,&rc);
    HDC mem=CreateCompatibleDC(target);
    HBITMAP bmp=CreateCompatibleBitmap(target,rc.right,rc.bottom);
    HBITMAP oldb=(HBITMAP)SelectObject(mem,bmp);
    FillRect(mem,&rc,(HBRUSH)GetStockObject(BLACK_BRUSH)); // black = transparent
    if(g_Menu.visible){
        HFONT font=CreateFontA(18,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,"Arial");
        HFONT oldf=(HFONT)SelectObject(mem,font);
        SetBkMode(mem,TRANSPARENT);
        bool st[]={g_Menu.godMode,g_Menu.infAmmo,g_Menu.freeCam,g_Menu.noClip,g_Menu.timeStop,false};
        GDIText(mem,10,10,"== Frank's Special Package ==",RGB(220,50,50));
        for(int i=0;i<6;i++){
            char lbl[128];
            if(i<5)sprintf_s(lbl,i==g_Menu.sel?"-> %s [%s]":"   %s [%s]",ITEMS[i],st[i]?"ON":"OFF");
            else sprintf_s(lbl,i==g_Menu.sel?"-> %s":"   %s",ITEMS[i]);
            GDIText(mem,10,36+i*22,lbl,i==g_Menu.sel?RGB(255,180,180):RGB(200,200,200));
        }
        GDIText(mem,10,180,"F6 up   F7 down   F8 toggle   F5 close",RGB(150,150,150));
        SelectObject(mem,oldf);DeleteObject(font);
    }
    BitBlt(target,0,0,rc.right,rc.bottom,mem,0,0,SRCCOPY);
    SelectObject(mem,oldb);DeleteObject(bmp);DeleteDC(mem);
}

static LRESULT CALLBACK OverlayProc(HWND hw,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_ERASEBKGND: return 1;
    case WM_PAINT:{ PAINTSTRUCT ps;HDC hdc=BeginPaint(hw,&ps);PaintOverlay(hw,hdc);EndPaint(hw,&ps);return 0; }
    case WM_TIMER:
        // Only touch the window when something changed; hidden while the menu is closed.
        if(g_Dirty.exchange(false)){
            if(g_Menu.visible){
                if(g_Wnd){RECT wr;GetWindowRect(g_Wnd,&wr);
                    SetWindowPos(hw,HWND_TOPMOST,wr.left,wr.top,wr.right-wr.left,wr.bottom-wr.top,SWP_NOACTIVATE|SWP_SHOWWINDOW);}
                InvalidateRect(hw,nullptr,FALSE);
            } else ShowWindow(hw,SW_HIDE);
        }
        return 0;
    }
    return DefWindowProcA(hw,msg,wp,lp);
}

static void OverlayThread(){
    WNDCLASSEXA wc={sizeof(wc)};
    wc.lpfnWndProc=OverlayProc;
    wc.hInstance=GetModuleHandle(nullptr);
    wc.lpszClassName="FSP_OV";
    RegisterClassExA(&wc);
    RECT gr={0,0,1920,1080};
    if(g_Wnd)GetClientRect(g_Wnd,&gr);
    g_OverlayWnd=CreateWindowExA(
        WS_EX_TOPMOST|WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,
        "FSP_OV","",WS_POPUP,0,0,gr.right,gr.bottom,nullptr,nullptr,GetModuleHandle(nullptr),nullptr);
    if(!g_OverlayWnd){Log("Overlay create failed (%lu)",GetLastError());return;}
    SetLayeredWindowAttributes(g_OverlayWnd,RGB(0,0,0),0,LWA_COLORKEY);
    SetTimer(g_OverlayWnd,1,50,nullptr);   // starts hidden
    Log("Overlay ready (hidden until menu key)");
    MSG msg;
    while(g_Running&&GetMessageA(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageA(&msg);}
}

// ============================================================
//  Framerate fix
// ============================================================
static bool WriteFloat(uintptr_t a,float v){DWORD o;if(!VirtualProtect((void*)a,4,PAGE_READWRITE,&o))return false;*(float*)a=v;VirtualProtect((void*)a,4,o,&o);return true;}
static void ApplyFPSFix(){
    if(g_TargetFPS<=0)return;
    float iv=1.0f/(float)g_TargetFPS;int pt=0,pc=0;
    uintptr_t ti[]={0xC604AC,0xC7D4B4,0xC95670,0xCA50AC,0xCADEAC,0xD60434,0xD7648C};
    for(uintptr_t a:ti){__try{float c=*(float*)a;if(c>0.03f&&c<0.036f&&WriteFloat(a,iv))pt++;}__except(1){}}
    uintptr_t ci[]={0xC7D47C,0xC7D484,0xCADBBC,0xCADC20,0xCADC24};
    for(uintptr_t a:ci){__try{float c=*(float*)a;if(c>28.0f&&c<32.0f&&WriteFloat(a,(float)g_TargetFPS))pc++;}__except(1){}}
    Log("FPS fix: %d+%d patches (target=%d)",pt,pc,g_TargetFPS);
}

// ============================================================
//  Cheats that reuse OffTheRecordPatch.asi's own on/off switches.
//  I read that mod's code: each cheat is a flag byte it checks every frame
//  (it also sets a game byte to 1 for some, which we clear again on OFF).
//  The offsets below only fit the exact .asi you gave me - checked by size.
// ============================================================
static uint8_t* g_Asi=nullptr;
static const DWORD ASI_GOD=0x12687, ASI_GHOST=0x1268C, ASI_MONEY=0x12691, ASI_PP=0x12692;
static const DWORD ASI_GOD_PTR=0x12018, ASI_GHOST_PTR=0x1201C;

static bool AsiOK(){
    if(g_Asi) return true;
    HMODULE m=GetModuleHandleA("OffTheRecordPatch.asi");
    if(!m){Log("OffTheRecordPatch.asi is not loaded - cheat unavailable");return false;}
    MODULEINFO mi={};GetModuleInformation(GetCurrentProcess(),m,&mi,sizeof(mi));
    if(mi.SizeOfImage!=0x15000){Log("OffTheRecordPatch.asi is a different version (size 0x%X) - cheats disabled",(unsigned)mi.SizeOfImage);return false;}
    g_Asi=(uint8_t*)m;return true;
}
static void AsiSet(DWORD flagRva,DWORD bytePtrRva,bool on){
    if(!AsiOK())return;
    __try{
        g_Asi[flagRva]=on?1:0;
        if(bytePtrRva){uint8_t* p=*(uint8_t**)(g_Asi+bytePtrRva);if(p)*p=on?1:0;}
    }__except(EXCEPTION_EXECUTE_HANDLER){Log("AsiSet failed");}
}
static bool AsiGet(DWORD flagRva){
    if(!AsiOK())return false;
    __try{return g_Asi[flagRva]!=0;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static void ToggleAsi(bool& st,DWORD f1,DWORD p1,DWORD f2=0){
    if(!AsiOK())return;               // can't apply it, so don't pretend it's on
    st=!st;AsiSet(f1,p1,st);if(f2)AsiSet(f2,0,st);
    Log("cheat flag 0x%X -> %s",(unsigned)f1,st?"ON":"OFF");
}
static void SyncFromAsi(){            // show what is really on when the menu opens
    if(!AsiOK())return;
    g_Menu.godMode=AsiGet(ASI_GOD);
    g_Menu.infAmmo=AsiGet(ASI_MONEY)||AsiGet(ASI_PP);
    g_Menu.freeCam=AsiGet(ASI_GHOST);
}

// ============================================================
//  Input thread
// ============================================================
static void InputThread(){
    bool mk=false,uk=false,dk=false,ek=false;
    while(g_Running){
        // Only react while the game window is in front - never while typing in another app
        if(g_Wnd&&GetForegroundWindow()==g_Wnd){
            bool m=(GetAsyncKeyState(g_MenuKey)&0x8000)!=0;
            if(m&&!mk){g_Menu.visible=!g_Menu.visible;g_Menu.sel=0;if(g_Menu.visible)SyncFromAsi();g_Dirty=true;}
            mk=m;
            if(g_Menu.visible){
                bool u=(GetAsyncKeyState(g_KeyUp)&0x8000)!=0;
                bool d=(GetAsyncKeyState(g_KeyDown)&0x8000)!=0;
                bool e=(GetAsyncKeyState(g_KeySelect)&0x8000)!=0;
                if(u&&!uk){g_Menu.sel=max(0,g_Menu.sel-1);g_Dirty=true;}
                if(d&&!dk){g_Menu.sel=min(5,g_Menu.sel+1);g_Dirty=true;}
                if(e&&!ek){
                    switch(g_Menu.sel){
                        case 0:ToggleAsi(g_Menu.godMode,ASI_GOD,ASI_GOD_PTR);break;
                        case 1:ToggleAsi(g_Menu.infAmmo,ASI_MONEY,0,ASI_PP);break;
                        case 2:ToggleAsi(g_Menu.freeCam,ASI_GHOST,ASI_GHOST_PTR);break;
                        case 3:g_Menu.noClip=!g_Menu.noClip;SetDurability(g_Menu.noClip);break;
                        case 4:g_Menu.timeStop=!g_Menu.timeStop;SetSurHP(g_Menu.timeStop);break;
                        case 5:g_Menu.visible=false;break;
                    }
                    g_Dirty=true;
                }
                uk=u;dk=d;ek=e;
            }
        } else {
            mk=uk=dk=ek=false;
            if(g_Menu.visible){g_Menu.visible=false;g_Dirty=true;}   // alt-tab closes the menu
        }
        Sleep(16);
    }
}

// ============================================================
//  Find game window
// ============================================================
static HWND FindGameWnd(){
    HWND h=FindWindowA(nullptr,"Dead Rising 2 : Off The Record !");
    if(!h)h=FindWindowA(nullptr,"Dead Rising 2: Off The Record");
    if(!h)h=FindWindowA(nullptr,"Dead Rising 2 Off The Record");
    if(!h)h=FindWindowA("MT FRAMEWORK",nullptr);
    return h;
}

// ============================================================
//  Main mod thread
// ============================================================
static void ModThread(){
    Log("Waiting for game window...");
    for(int i=0;i<150&&g_Running&&!g_Wnd;i++){Sleep(200);g_Wnd=FindGameWnd();}
    if(!g_Wnd){Log("Window not found");return;}
    Log("Game window found!");
    Sleep(300);
    if(g_FPSPatch) ApplyFPSFix();
    else Log("FPS patch off (framerate comes from OffTheRecordPatch.ini)");
    // The Present hook stays off - it crashed the game even with no overlay.
    if(g_EnableOverlay){
        std::thread(OverlayThread).detach();
        std::thread(InputThread).detach();
        Log("Overlay + menu enabled");
    } else Log("Overlay off (set EnableOverlay=1 under [Overlay] to try the menu)");
    // AOB scan - wait 15s for game to fully load first
    std::thread([](){Sleep(15000);FindCheats();}).detach();
    while(g_Running)Sleep(1000);
}

// ============================================================
//  DLL Entry
// ============================================================
static void ModInit(){
    DeleteFileA((GetGameDir()+"DROTR_Mod.log").c_str());
    Log("Frank's Special Package v1.6");
    std::string ini=GetGameDir()+"DROTR_Mod.ini";
    g_TargetFPS=GetPrivateProfileIntA("Framerate","TargetFPS",144,ini.c_str());
    g_MenuKey  =GetPrivateProfileIntA("ModMenu","MenuKey",VK_F5,ini.c_str());
    g_ShowFPS  =GetPrivateProfileIntA("Overlay","ShowFPSCounter",1,ini.c_str())!=0;
    g_EnableOverlay=GetPrivateProfileIntA("Overlay","EnableOverlay",0,ini.c_str())!=0;
    g_FPSPatch     =GetPrivateProfileIntA("Framerate","ExperimentalFPSPatch",0,ini.c_str())!=0;
    g_KeyUp        =GetPrivateProfileIntA("ModMenu","UpKey",VK_F6,ini.c_str());
    g_KeyDown      =GetPrivateProfileIntA("ModMenu","DownKey",VK_F7,ini.c_str());
    g_KeySelect    =GetPrivateProfileIntA("ModMenu","SelectKey",VK_F8,ini.c_str());
    Log("TargetFPS=%d MenuKey=0x%X overlay=%d fpspatch=%d",g_TargetFPS,g_MenuKey,g_EnableOverlay,g_FPSPatch);
    std::string orig=GetGameDir()+"binkw32_original.dll";
    g_hBink=LoadLibraryA(orig.c_str());
    if(g_hBink){
        pBinkWait                =GetProcAddress(g_hBink,"_BinkWait@4");
        pBinkDoFrame             =GetProcAddress(g_hBink,"_BinkDoFrame@4");
        pBinkGoto                =GetProcAddress(g_hBink,"_BinkGoto@12");
        pBinkShouldSkip          =GetProcAddress(g_hBink,"_BinkShouldSkip@4");
        pBinkRegisterFrameBuffers=GetProcAddress(g_hBink,"_BinkRegisterFrameBuffers@8");
        pBinkSetVolume           =GetProcAddress(g_hBink,"_BinkSetVolume@12");
        pBinkOpen                =GetProcAddress(g_hBink,"_BinkOpen@8");
        pBinkPause               =GetProcAddress(g_hBink,"_BinkPause@8");
        pBinkSetSoundTrack       =GetProcAddress(g_hBink,"_BinkSetSoundTrack@8");
        pBinkSetSoundSystem      =GetProcAddress(g_hBink,"_BinkSetSoundSystem@8");
        pBinkOpenDirectSound     =GetProcAddress(g_hBink,"_BinkOpenDirectSound@4");
        pBinkNextFrame           =GetProcAddress(g_hBink,"_BinkNextFrame@4");
        pBinkGetFrameBuffersInfo =GetProcAddress(g_hBink,"_BinkGetFrameBuffersInfo@8");
        pBinkClose               =GetProcAddress(g_hBink,"_BinkClose@4");
        pBinkSetMemory           =GetProcAddress(g_hBink,"_BinkSetMemory@8");
        pBinkSetSpeakerVolumes   =GetProcAddress(g_hBink,"_BinkSetSpeakerVolumes@20");
        Log("binkw32_original.dll OK");
    } else Log("WARNING: binkw32_original.dll not found!");
    g_Running=true;
    std::thread(ModThread).detach();
}

static void ModShutdown(){
    g_Running=false;
    if(g_OverlayWnd){PostMessageA(g_OverlayWnd,WM_QUIT,0,0);g_OverlayWnd=nullptr;}
    if(g_hBink){FreeLibrary(g_hBink);g_hBink=nullptr;}
}

BOOL WINAPI DllMain(HINSTANCE h,DWORD r,LPVOID){
    if(r==DLL_PROCESS_ATTACH){DisableThreadLibraryCalls(h);CreateThread(nullptr,0,[](LPVOID)->DWORD{ModInit();return 0;},nullptr,0,nullptr);}
    else if(r==DLL_PROCESS_DETACH)ModShutdown();
    return TRUE;
}
