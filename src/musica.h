// ==== Lo que suena en Spotifast, leido de los controles multimedia de Windows: ni contrasenas, ni internet, ni tocar la app. ====
#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include <inspectable.h>
#include <tlhelp32.h>
typedef HRESULT(WINAPI* MkStr)(PCWSTR, UINT32, HSTRING*); typedef HRESULT(WINAPI* DelStr)(HSTRING); typedef PCWSTR(WINAPI* RawStr)(HSTRING, UINT32*);
typedef HRESULT(WINAPI* GetFac)(HSTRING, REFIID, void**); typedef HRESULT(WINAPI* RoInit)(int); typedef HRESULT(WINAPI* ToStream)(IUnknown*, REFIID, void**);
static MkStr mkStr; static DelStr delStr; static RawStr rawStr; static GetFac getFac; static RoInit roInit; static ToStream toStream;
#define MET(n, ...) virtual HRESULT STDMETHODCALLTYPE n(__VA_ARGS__) = 0
struct AsyncInfo : IInspectable { MET(Id, UINT32*); MET(Status, int*); MET(Err, HRESULT*); MET(Cancel); MET(Close); };
struct AsyncOp : IInspectable { MET(putDone, void*); MET(getDone, void**); MET(Results, void*); };
struct Vec : IInspectable { MET(GetAt, UINT32, void**); MET(Size, UINT32*); };
struct PlayInfo : IInspectable { MET(GetControls, void**); MET(Status, int*); };
struct Timeline : IInspectable { MET(Start, INT64*); MET(End, INT64*); MET(MinSeek, INT64*); MET(MaxSeek, INT64*); MET(Position, INT64*); MET(Updated, INT64*); };
struct StreamRef : IInspectable { MET(OpenRead, AsyncOp**); };
struct Props : IInspectable { MET(Title, HSTRING*); MET(Subtitle, HSTRING*); MET(AlbumArtist, HSTRING*); MET(Artist, HSTRING*); MET(Album, HSTRING*); MET(Track, INT32*); MET(Genres, void**); MET(Count, INT32*); MET(Type, void**); MET(Thumb, StreamRef**); };
struct Session : IInspectable {
  MET(App, HSTRING*); MET(GetProps, AsyncOp**); MET(GetTimeline, Timeline**); MET(GetInfo, PlayInfo**); MET(Play, AsyncOp**); MET(Pause, AsyncOp**); MET(Stop, AsyncOp**); MET(Record, AsyncOp**); MET(Forward, AsyncOp**); MET(Rewind, AsyncOp**);
  MET(Next, AsyncOp**); MET(Prev, AsyncOp**); MET(ChUp, AsyncOp**); MET(ChDown, AsyncOp**); MET(Toggle, AsyncOp**); MET(Repeat, int, AsyncOp**); MET(Rate, double, AsyncOp**); MET(Shuffle, boolean, AsyncOp**); MET(Seek, INT64, AsyncOp**);
};
struct Manager : IInspectable { MET(Current, Session**); MET(Sessions, Vec**); };
struct Statics : IInspectable { MET(Request, AsyncOp**); };
struct Medidor : IUnknown { MET(GetPeakValue, float*); MET(Canales, UINT*); MET(PorCanal, UINT, float*); MET(Soporte, DWORD*); }; static const GUID kMedidor = {0xC02216F6,0x8C67,0x4B5B,{0x9D,0x00,0xD0,0x08,0xE7,0x3E,0x00,0x64}};
static const GUID kStatics = {0x2050c4ee,0x11a0,0x57de,{0xae,0xd7,0xc9,0x7c,0x70,0x33,0x82,0x45}}, kAsync = {0x36,0,0,{0xc0,0,0,0,0,0,0,0x46}};
template <class T> struct P { T* p = nullptr; P() {} P(const P&) = delete; ~P() { if (p) p->Release(); } T* operator->() { return p; } explicit operator bool() const { return p; } T** operator&() { if (p) { p->Release(); p = nullptr; } return &p; } };
static bool aguarda(AsyncOp* op, DWORD ms) {
  P<AsyncInfo> a; if (!op || FAILED(op->QueryInterface(kAsync, (void**)&a))) return false;
  for (DWORD t = GetTickCount();;) { int s = 0; a->Status(&s); if (s) return s == 1; if (GetTickCount() - t > ms) { a->Cancel(); return false; } Sleep(2); }
}
static std::wstring hstr(HSTRING h) { UINT32 n = 0; PCWSTR s = rawStr(h, &n); std::wstring w(s ? s : L"", n); delStr(h); return w; }
struct Suena { bool on = false, va = false, viva = false;      // viva: Spotifast esta abierto, aunque sea en la bandeja
  std::wstring titulo, artista; INT64 pos = 0, dura = 0, at = 0; std::string arte; int narte = 0; };
static Suena suena_; static CRITICAL_SECTION csMus; static HANDLE despierta, hayMusica; static volatile LONG orden = 0; static volatile INT64 saltaA = -1; static volatile bool musOculta = false; static volatile float nivelReal = 0;
enum { ANTES = 1, PAUSA, LUEGO, SALTA, SACA };
static INT64 reloj() { FILETIME f; GetSystemTimeAsFileTime(&f); return (INT64)f.dwHighDateTime << 32 | f.dwLowDateTime; }
static std::string arteDe(Props* pr) {
  std::string out; P<StreamRef> r; if (FAILED(pr->Thumb(&r)) || !r) return out; P<AsyncOp> op; if (FAILED(r->OpenRead(&op)) || !aguarda(op.p, 3000)) return out;
  P<IInspectable> s; if (FAILED(op->Results(&s)) || !s) return out; P<IStream> is; if (FAILED(toStream(s.p, __uuidof(IStream), (void**)&is)) || !is) return out;
  char b[32768]; ULONG n; while (SUCCEEDED(is->Read(b, sizeof b, &n)) && n && out.size() < 8u << 20) out.append(b, n); return out;
}
static bool sesionDe(Manager* m, P<Session>& out) {            // solo Spotifast (o Spotify): los videos del navegador no cuentan
  P<Vec> v; UINT32 n = 0; if (FAILED(m->Sessions(&v)) || !v || FAILED(v->Size(&n))) return false;
  for (UINT32 i = 0; i < n; i++) { P<Session> s; HSTRING h = nullptr; if (FAILED(v->GetAt(i, (void**)&s)) || !s || FAILED(s->App(&h))) continue; if (StrStrIW(hstr(h).c_str(), L"spotif")) { out.p = s.p; s.p = nullptr; return true; } } return false;
}
static bool gestor(P<Manager>& m) {
  const wchar_t* n = L"Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager"; HSTRING h; P<Statics> f; P<AsyncOp> op; if (FAILED(mkStr(n, (UINT32)wcslen(n), &h))) return false; HRESULT r = getFac(h, kStatics, (void**)&f); delStr(h);
  return SUCCEEDED(r) && f && SUCCEEDED(f->Request(&op)) && aguarda(op.p, 5000) && SUCCEEDED(op->Results(&m)) && m;
}
static bool apiMus() {
  HMODULE c = LoadLibraryExW(L"combase.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32), s = LoadLibraryExW(L"shcore.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32); if (!c || !s) return false;
  mkStr = (MkStr)(void*)GetProcAddress(c, "WindowsCreateString"); delStr = (DelStr)(void*)GetProcAddress(c, "WindowsDeleteString"); rawStr = (RawStr)(void*)GetProcAddress(c, "WindowsGetStringRawBuffer");
  getFac = (GetFac)(void*)GetProcAddress(c, "RoGetActivationFactory"); roInit = (RoInit)(void*)GetProcAddress(c, "RoInitialize"); toStream = (ToStream)(void*)GetProcAddress(s, "CreateStreamOverRandomAccessStream"); return mkStr && delStr && rawStr && getFac && roInit && toStream;
}
// Spotifast abierto o no. Se busca una vez y luego basta con preguntar por ese proceso, que no cuesta nada.
static HANDLE procMus = nullptr; static DWORD pidMus = 0; static std::wstring exeMus;
static bool vivaMus() {
  if (procMus) { if (WaitForSingleObject(procMus, 0) == WAIT_TIMEOUT) return true; CloseHandle(procMus); procMus = nullptr; } DWORD pid = 0; HANDLE h = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); if (h == INVALID_HANDLE_VALUE) return false;
  PROCESSENTRY32W e; e.dwSize = sizeof e; for (BOOL b = Process32FirstW(h, &e); b && !pid; b = Process32NextW(h, &e)) if (!_wcsicmp(e.szExeFile, L"spotifast.exe") || !_wcsicmp(e.szExeFile, L"Spotify.exe")) pid = e.th32ProcessID; CloseHandle(h); if (!pid) return false;
  procMus = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid); if (!procMus) return false; wchar_t p[MAX_PATH] = L""; DWORD n = MAX_PATH; QueryFullProcessImageNameW(procMus, 0, p, &n); pidMus = pid; exeMus = p; return true;
}
static void ordenaMus(const wchar_t* que) { const wchar_t* f = wcsrchr(exeMus.c_str(), L'\\'); if (!f) return; ShellExecuteW(nullptr, nullptr, exeMus.c_str(), _wcsicmp(f, L"\\spotifast.exe") ? nullptr : que, nullptr, SW_SHOWNORMAL); }      // "spotifast show", "spotifast play"...: se lo dice a la copia que ya esta abierta
static void muestraMus() {
  ordenaMus(L"show"); for (int i = 0; i < 12; i++) { Sleep(100); struct B { DWORD p; HWND h; } b{pidMus, nullptr}; EnumWindows([](HWND h, LPARAM l) -> BOOL { B& b = *(B*)l; DWORD p = 0; GetWindowThreadProcessId(h, &p); if (p != b.p || !IsWindowVisible(h) || GetWindow(h, GW_OWNER) || !GetWindowTextLengthW(h)) return TRUE; b.h = h; return FALSE; }, (LPARAM)&b); if (b.h) { if (IsIconic(b.h)) ShowWindow(b.h, SW_RESTORE); SetForegroundWindow(b.h); return; } }
}
static DWORD WINAPI escucha(void*) {
  roInit(1); P<Manager> m; std::wstring clave; int intentos = 0; std::string arte; int narte = 0; Suena ult;
  for (DWORD ms = 800;;) {
    WaitForSingleObject(despierta, ms); if (musOculta && !orden) { ms = INFINITE; continue; } static DWORD prueba = 0; if (!m && (!prueba || GetTickCount() - prueba > 15000)) { prueba = GetTickCount() | 1; gestor(m); }
    P<Session> s; Suena n; n.viva = vivaMus(); n.on = m && sesionDe(m.p, s); LONG c = InterlockedExchange(&orden, 0); if (c == SACA) { if (n.viva) muestraMus(); c = 0; } if (c && !n.on && n.viva) { ordenaMus(c == ANTES ? L"previous" : c == LUEGO ? L"next" : L"play"); Sleep(250); n.on = m && sesionDe(m.p, s); }
    if (n.on) {
      if (c) { P<AsyncOp> op; boolean hecho = FALSE; HRESULT r = c == ANTES ? s->Prev(&op) : c == PAUSA ? s->Toggle(&op) : c == LUEGO ? s->Next(&op) : s->Seek(saltaA, &op); if (SUCCEEDED(r) && aguarda(op.p, 1500)) op->Results(&hecho); if (!hecho && c == PAUSA && n.viva) ordenaMus(L"play-pause"); Sleep(120); }
      P<PlayInfo> i; int ps = 0; if (SUCCEEDED(s->GetInfo(&i)) && i) i->Status(&ps); n.va = ps == 4;
      P<Timeline> t; if (SUCCEEDED(s->GetTimeline(&t)) && t) { INT64 a = 0, b = 0; t->Start(&a); t->End(&b); n.dura = b - a; t->Position(&n.pos); t->Updated(&n.at); }
      P<AsyncOp> op; P<Props> p; if (SUCCEEDED(s->GetProps(&op)) && aguarda(op.p, 2000) && SUCCEEDED(op->Results(&p)) && p) {
        HSTRING h = nullptr; if (SUCCEEDED(p->Title(&h))) n.titulo = hstr(h); h = nullptr; if (SUCCEEDED(p->Artist(&h))) n.artista = hstr(h); std::wstring k = n.titulo + L"\n" + n.artista; if (k != clave) { clave = k; intentos = 4; }
        if (intentos > 0) { intentos--; std::string a = arteDe(p.p); if (!a.empty() && a != arte) { arte.swap(a); narte++; } }        // la caratula suele llegar un pelin despues que el titulo
      } else { n.titulo = ult.titulo; n.artista = ult.artista; }
    } else if (n.viva) { n.titulo = ult.titulo; n.artista = ult.artista; } else { clave.clear(); arte.clear(); }      // abierto pero callado: se queda con lo ultimo que sono
    n.narte = narte; bool igual = !c && n.viva == ult.viva && n.on == ult.on && n.va == ult.va && n.titulo == ult.titulo && n.artista == ult.artista && n.pos == ult.pos && n.at == ult.at && n.dura == ult.dura && n.narte == ult.narte; ult = n;
    if (!igual) { EnterCriticalSection(&csMus); n.arte = arte; suena_ = n; LeaveCriticalSection(&csMus); if (n.va) SetEvent(hayMusica); else ResetEvent(hayMusica); PostMessageW(wnd, WM_APP + 20, 0, 0); }
    ms = !n.on ? (c ? 400 : 2500) : intentos ? 700 : n.va ? 1000 : 1500;
  }
}
static bool esMusica(DWORD pid) {
  HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid); if (!h) return false; wchar_t p[MAX_PATH] = L""; DWORD n = MAX_PATH; QueryFullProcessImageNameW(h, 0, p, &n); CloseHandle(h); const wchar_t* f = wcsrchr(p, L'\\'); f = f ? f + 1 : p; return !_wcsnicmp(f, L"spotif", 6);
}
static void buscaMedidor(P<Medidor>& out) {            // el medidor de volumen de Spotifast, salga por el altavoz que salga
  P<IMMDeviceEnumerator> e; P<IMMDeviceCollection> l; UINT n = 0; float mejor = -1; if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&e)) || FAILED(e->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &l)) || FAILED(l->GetCount(&n))) return;
  for (UINT i = 0; i < n; i++) { P<IMMDevice> d; P<IAudioSessionManager2> m; P<IAudioSessionEnumerator> s; int k = 0; if (FAILED(l->Item(i, &d)) || FAILED(d->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, (void**)&m)) || FAILED(m->GetSessionEnumerator(&s)) || FAILED(s->GetCount(&k))) continue;
    for (int j = 0; j < k; j++) { P<IAudioSessionControl> c; P<IAudioSessionControl2> c2; P<Medidor> a; DWORD pid = 0; if (FAILED(s->GetSession(j, &c)) || FAILED(c->QueryInterface(__uuidof(IAudioSessionControl2), (void**)&c2)) || FAILED(c2->GetProcessId(&pid)) || !pid || !esMusica(pid) || FAILED(c->QueryInterface(kMedidor, (void**)&a))) continue; AudioSessionState es; c->GetState(&es); float v = 0; a->GetPeakValue(&v); if (es == AudioSessionStateActive) v += 1; if (v > mejor) { mejor = v; if (out.p) out.p->Release(); out.p = a.p; a.p = nullptr; } } }
}
static DWORD WINAPI medidor(void*) {
  roInit(1); P<Medidor> a; DWORD busca = 0; float techo = .05f; int mudo = 0;
  for (;;) {
    if (WaitForSingleObject(hayMusica, 0) != WAIT_OBJECT_0 || musOculta) { nivelReal = 0; if (a) &a; WaitForSingleObject(hayMusica, INFINITE); if (musOculta) Sleep(1000); busca = 0; continue; }
    if ((!a || mudo > 90) && GetTickCount() - busca > 3000) { busca = GetTickCount(); mudo = 0; &a; buscaMedidor(a); } float v = 0; if (a && FAILED(a->GetPeakValue(&v))) &a; mudo = v > .0005f ? 0 : mudo + 1;
    techo = std::max(std::max(.02f, techo * .9985f), v); nivelReal = v / techo; Sleep(30);
  }
}
static void enciendeMusica() {
  InitializeCriticalSection(&csMus); despierta = CreateEventW(nullptr, FALSE, FALSE, nullptr); hayMusica = CreateEventW(nullptr, TRUE, FALSE, nullptr);
#ifdef PRUEBA
  extern DWORD WINAPI fingeMusica(void*); CloseHandle(CreateThread(nullptr, 0, fingeMusica, nullptr, 0, nullptr)); return;
#endif
  if (!apiMus()) return; for (auto f : {escucha, medidor}) if (HANDLE h = CreateThread(nullptr, 0, f, nullptr, 0, nullptr)) CloseHandle(h);
}
static void mandaMus(LONG o) { InterlockedExchange(&orden, o); SetEvent(despierta); }
