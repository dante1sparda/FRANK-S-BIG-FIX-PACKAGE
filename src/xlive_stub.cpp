/*
 * xlive.dll stub - Games for Windows Live bypass
 * Dead Rising: Off the Record PC Mod
 *
 * Based on known-working xlive stubs for MT Framework games.
 * Key insight: several ordinals return COM-style interface pointers.
 * We provide minimal fake vtables so the game doesn't crash when
 * it calls methods on the returned objects.
 */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>

// ---- Fake vtable object for ordinals that return interface pointers ----
// When the game calls ordinal 57 (XLiveCreateProtectedDataContext),
// it gets back a pointer to this fake object and calls methods on it.
// We need at least 16 vtable slots returning S_OK.

static HRESULT __stdcall FakeMethod0() { return S_OK; }
static HRESULT __stdcall FakeMethod1() { return S_OK; }
static HRESULT __stdcall FakeMethod2() { return S_OK; }
static HRESULT __stdcall FakeMethod3() { return S_OK; }
static HRESULT __stdcall FakeMethod4() { return S_OK; }
static HRESULT __stdcall FakeMethod5() { return S_OK; }
static HRESULT __stdcall FakeMethod6() { return S_OK; }
static HRESULT __stdcall FakeMethod7() { return S_OK; }
static HRESULT __stdcall FakeMethod8() { return S_OK; }
static HRESULT __stdcall FakeMethod9() { return S_OK; }
static HRESULT __stdcall FakeMethod10() { return S_OK; }
static HRESULT __stdcall FakeMethod11() { return S_OK; }
static HRESULT __stdcall FakeMethod12() { return S_OK; }
static HRESULT __stdcall FakeMethod13() { return S_OK; }
static HRESULT __stdcall FakeMethod14() { return S_OK; }
static HRESULT __stdcall FakeMethod15() { return S_OK; }

static void* g_FakeVtable[] = {
    FakeMethod0, FakeMethod1, FakeMethod2, FakeMethod3,
    FakeMethod4, FakeMethod5, FakeMethod6, FakeMethod7,
    FakeMethod8, FakeMethod9, FakeMethod10, FakeMethod11,
    FakeMethod12, FakeMethod13, FakeMethod14, FakeMethod15
};

// A fake COM object: first field is pointer to vtable
static void* g_FakeObject[] = { g_FakeVtable };
static void* g_FakeObjectPtr = g_FakeObject;

extern "C" {

// ---- Named exports ----
__declspec(dllexport) HRESULT WINAPI XLiveInitialize(void*)                           { return S_OK; }
__declspec(dllexport) HRESULT WINAPI XLiveInitializeEx(void*, DWORD)                  { return S_OK; }
__declspec(dllexport) HRESULT WINAPI XLiveUninitialize()                              { return S_OK; }
__declspec(dllexport) HRESULT WINAPI XLiveInput(void*)                                { return S_OK; }
__declspec(dllexport) HRESULT WINAPI XLiveRender()                                    { return S_OK; }
__declspec(dllexport) HRESULT WINAPI XLivePreTranslateMessage(void*)                  { return S_FALSE; }
__declspec(dllexport) HRESULT WINAPI XLiveOnDestroyDevice()                           { return S_OK; }
__declspec(dllexport) HRESULT WINAPI XLiveOnResetDevice()                             { return S_OK; }
__declspec(dllexport) HRESULT WINAPI XLiveOnCreateDevice(void*, void*)                { return S_OK; }
__declspec(dllexport) HRESULT WINAPI XHVCreateEngine(void*, void*, void**)            { return S_OK; }
__declspec(dllexport) HRESULT WINAPI XLiveGetUpdateInformation(void*)                 { return S_FALSE; }
__declspec(dllexport) HRESULT WINAPI XLiveUpdateSystem(void*)                         { return S_FALSE; }
__declspec(dllexport) HRESULT WINAPI XLiveProtectData(void*,DWORD,void*,DWORD*,void*) { return S_OK; }
__declspec(dllexport) HRESULT WINAPI XLiveUnprotectData(void*,DWORD,void*,DWORD*,void*){ return S_OK; }
__declspec(dllexport) HRESULT WINAPI XLiveSignIn(void*,void*,void*,DWORD,void*)       { return S_OK; }
__declspec(dllexport) HRESULT WINAPI XLiveSignOut(void*)                              { return S_OK; }
__declspec(dllexport) HRESULT WINAPI XLiveShowSignInUI(DWORD)                         { return S_OK; }
__declspec(dllexport) HRESULT WINAPI XLiveShowFriendsUI(DWORD)                        { return S_OK; }
__declspec(dllexport) DWORD   WINAPI XLiveGetVersion()                                { return 0x00030000; }
__declspec(dllexport) DWORD   WINAPI XLivePBufferAllocate(DWORD s, void** b) {
    if(b) *b = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, s ? s : 1);
    return 0;
}
__declspec(dllexport) DWORD WINAPI XLivePBufferFree(void* b) {
    if(b) HeapFree(GetProcessHeap(), 0, b);
    return 0;
}

// ---- Low ordinals ----
// Ord53: XLiveGetUid - 0 = not signed in
__declspec(dllexport) DWORD  WINAPI Ord53()   { return 0; }

// Ord57: XLiveCreateProtectedDataContext
// Returns pointer to output param, writes fake context into it
// Signature: HRESULT XLiveCreateProtectedDataContext(DWORD flags, HANDLE* pHandle)
// We write our fake object pointer into the output param
__declspec(dllexport) HRESULT WINAPI Ord57(DWORD flags, void** ppHandle) {
    if(ppHandle) *ppHandle = &g_FakeObjectPtr;
    return S_OK;
}

// Ord67: XLiveQueryStats
__declspec(dllexport) HRESULT WINAPI Ord67() { return S_FALSE; }

// Ord68: XLiveDeleteProtectedDataContext
__declspec(dllexport) HRESULT WINAPI Ord68(void* handle) { return S_OK; }

// Ord73: XLiveVerifyDataFile
__declspec(dllexport) HRESULT WINAPI Ord73() { return S_OK; }

// Ord651: XShowMessageComposeUI
__declspec(dllexport) HRESULT WINAPI Ord651() { return S_OK; }

// Ord1082: XNotifyGetNext - FALSE = no notifications
__declspec(dllexport) BOOL   WINAPI Ord1082(void* handle, DWORD dwMsgFilter, DWORD* pdwId, ULONG_PTR* pParam) {
    if(pdwId) *pdwId = 0;
    if(pParam) *pParam = 0;
    return FALSE;
}

// Ord1083: XNotifyPositionUI
__declspec(dllexport) HRESULT WINAPI Ord1083(DWORD dwPosition) { return S_OK; }

// ---- 5000-series with correct semantics ----
__declspec(dllexport) DWORD   WINAPI Ord5002() { return 0; }
__declspec(dllexport) HRESULT WINAPI Ord5003() { return E_FAIL; }
__declspec(dllexport) HRESULT WINAPI Ord5017() { return S_OK; }
__declspec(dllexport) HRESULT WINAPI Ord5030() { return S_OK; }
__declspec(dllexport) DWORD   WINAPI Ord5034() { return 0; }  // not signed in
__declspec(dllexport) DWORD   WINAPI Ord5035() { return 0; }
__declspec(dllexport) DWORD   WINAPI Ord5036() { return 1; }  // NAT open
__declspec(dllexport) DWORD   WINAPI Ord5037() { return 0; }
__declspec(dllexport) DWORD   WINAPI Ord5038() { return 0; }
__declspec(dllexport) DWORD   WINAPI Ord5215() { return 0; }
__declspec(dllexport) HRESULT WINAPI Ord5251() { return S_OK; }
__declspec(dllexport) HRESULT WINAPI Ord5262() { return S_OK; }
__declspec(dllexport) HRESULT WINAPI Ord5265() { return S_OK; }
__declspec(dllexport) HRESULT WINAPI Ord5270() { return S_OK; }
__declspec(dllexport) HRESULT WINAPI Ord5293() { return S_OK; }
__declspec(dllexport) HRESULT WINAPI Ord5297() { return S_OK; }
__declspec(dllexport) HRESULT WINAPI Ord5311() { return S_FALSE; }

// Generic stubs
#define STUB(n) __declspec(dllexport) HRESULT WINAPI Ord##n() { return S_OK; }
STUB(5001) STUB(5004) STUB(5005) STUB(5006) STUB(5007) STUB(5008) STUB(5009) STUB(5010)
STUB(5011) STUB(5012) STUB(5013) STUB(5014) STUB(5015) STUB(5016) STUB(5018) STUB(5019) STUB(5020)
STUB(5021) STUB(5022) STUB(5023) STUB(5024) STUB(5025) STUB(5026) STUB(5027) STUB(5028) STUB(5029)
STUB(5031) STUB(5032) STUB(5033)
STUB(5039) STUB(5040) STUB(5041) STUB(5042) STUB(5043) STUB(5044) STUB(5045) STUB(5046) STUB(5047)
STUB(5048) STUB(5049) STUB(5050) STUB(5051) STUB(5052) STUB(5053) STUB(5054) STUB(5055) STUB(5056)
STUB(5057) STUB(5058) STUB(5059) STUB(5060) STUB(5061) STUB(5062) STUB(5063) STUB(5064) STUB(5065)
STUB(5066) STUB(5067) STUB(5068) STUB(5069) STUB(5070) STUB(5071) STUB(5072) STUB(5073) STUB(5074)
STUB(5075) STUB(5076) STUB(5077) STUB(5078) STUB(5079) STUB(5080) STUB(5081) STUB(5082) STUB(5083)
STUB(5084) STUB(5085) STUB(5086) STUB(5087) STUB(5088) STUB(5089) STUB(5090) STUB(5091) STUB(5092)
STUB(5093) STUB(5094) STUB(5095) STUB(5096) STUB(5097) STUB(5098) STUB(5099) STUB(5100)
STUB(5101) STUB(5102) STUB(5103) STUB(5104) STUB(5105) STUB(5106) STUB(5107) STUB(5108) STUB(5109)
STUB(5110) STUB(5111) STUB(5112) STUB(5113) STUB(5114) STUB(5115) STUB(5116) STUB(5117) STUB(5118)
STUB(5119) STUB(5120) STUB(5200) STUB(5201) STUB(5202) STUB(5203) STUB(5204) STUB(5205) STUB(5206)
STUB(5207) STUB(5208) STUB(5209) STUB(5210) STUB(5211) STUB(5212) STUB(5213) STUB(5214)
STUB(5216) STUB(5217) STUB(5218) STUB(5219) STUB(5220)
STUB(5250) STUB(5252) STUB(5253) STUB(5254) STUB(5255) STUB(5256) STUB(5257) STUB(5258) STUB(5259)
STUB(5260) STUB(5261) STUB(5263) STUB(5264) STUB(5266) STUB(5267) STUB(5268) STUB(5269)
STUB(5271) STUB(5272) STUB(5273) STUB(5274) STUB(5275) STUB(5276) STUB(5277) STUB(5278) STUB(5279)
STUB(5280) STUB(5281) STUB(5282) STUB(5283) STUB(5284) STUB(5285) STUB(5286) STUB(5287) STUB(5288)
STUB(5289) STUB(5290) STUB(5291) STUB(5292) STUB(5294) STUB(5295) STUB(5296) STUB(5298) STUB(5299)
STUB(5300) STUB(5301) STUB(5302) STUB(5303) STUB(5304) STUB(5305) STUB(5306) STUB(5307) STUB(5308)
STUB(5309) STUB(5310) STUB(5312) STUB(5313) STUB(5314) STUB(5315) STUB(5316) STUB(5317) STUB(5318)
STUB(5319) STUB(5320) STUB(5321) STUB(5322) STUB(5323) STUB(5324) STUB(5325) STUB(5326) STUB(5327)
STUB(5328) STUB(5329) STUB(5330) STUB(5331) STUB(5332) STUB(5333) STUB(5334) STUB(5335) STUB(5336)
STUB(5337) STUB(5338) STUB(5339) STUB(5340) STUB(5341) STUB(5342) STUB(5343) STUB(5344) STUB(5345)
STUB(5346) STUB(5347) STUB(5348) STUB(5349) STUB(5350) STUB(5351) STUB(5352) STUB(5353) STUB(5354)
STUB(5355) STUB(5356) STUB(5357) STUB(5358) STUB(5359) STUB(5360) STUB(5361) STUB(5362) STUB(5363)
STUB(5364) STUB(5365) STUB(5366)

} // extern "C"

BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID) { return TRUE; }
