// Dock para el escritorio de Windows.
// Lanzador.exe --dock: la tira de iconos.   Lanzador.exe --ventana: la ventana que se despliega (la arranca el dock y se cierra sola al rato)
#ifndef UNICODE
#define UNICODE
#endif
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <wincrypt.h>
#include <winhttp.h>
#include <commctrl.h>
#include <commdlg.h>
#include <oleidl.h>
#include <shobjidl.h>
#include <knownfolders.h>
#include <commoncontrols.h>
#include <algorithm>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>
#include <d2d1.h>
#include <dwrite.h>
#include <dwmapi.h>
#include <cmath>
#include <string>
#include <vector>
#include <map>
#include <set>
using namespace Gdiplus;
static const IID kIImageList = {0x46EB5926,0x582E,0x4017,{0x9F,0xDF,0xE8,0x99,0x8D,0xAA,0x09,0x50}};
static Color ACENTO(255, 255, 90, 77); static Color acento(int a) { return Color((BYTE)a, ACENTO.GetR(), ACENTO.GetG(), ACENTO.GetB()); }
static const wchar_t* CLS = L"LanzadorDock"; static const wchar_t* BAR = L"LanzadorBarra";

struct Item { std::wstring path, name; Bitmap* icon = nullptr; bool plain = false, carp = false; float z = 0, ap = 1; ULONGLONG t = 0, orden = 0; };   // plain: sin carátula
static std::vector<Item> items;
static std::wstring dir, title;
static HWND wnd; static HDC mem; static HBITMAP dib; static void* bits;
static int W, H, X, Y, cols, rows, hover = -1; static float S = 1; static int page = 0;
static bool tracking = false;
static const int SH = 30, PAD = 20, HEAD = 48;                          // medidas a 100 %
static int CW = 132, CH = 132, TW = 148, TH = 186, ICON = 84;            // tarjeta cuadrada; en Juegos, carátula
static int px(float v) { return (int)(v * S + .5f); }

static Bitmap* fromIcon(HICON ic, bool rejectSmall) {
  ICONINFO ii{}; GetIconInfo(ic, &ii); BITMAP bm{}; GetObject(ii.hbmColor, sizeof bm, &bm);
  int w = bm.bmWidth, h = bm.bmHeight; Bitmap* out = nullptr;
  if (w > 0 && h > 0) {
    std::vector<UINT32> c(w * h), m(w * h);
    BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB};
    HDC dc = GetDC(nullptr);
    GetDIBits(dc, ii.hbmColor, 0, h, c.data(), &bi, DIB_RGB_COLORS);
    GetDIBits(dc, ii.hbmMask, 0, h, m.data(), &bi, DIB_RGB_COLORS);
    ReleaseDC(nullptr, dc);
    bool alpha = false; for (UINT32 v : c) if (v >> 24) { alpha = true; break; }
    if (!alpha) for (size_t i = 0; i < c.size(); i++) c[i] = (m[i] & 0xFFFFFF) ? 0 : (c[i] | 0xFF000000);
    int x0 = w, y0 = h, x1 = -1, y1 = -1;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if ((c[y * w + x] >> 24) > 8) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
    // Iconos pequeños metidos en un lienzo enorme: se usa la versión de 48.
    if (x1 >= 0 && !(rejectSmall && x1 - x0 < 100 && y1 - y0 < 100)) {
      int side = std::max(x1 - x0, y1 - y0) + 1, ox = (x0 + x1 + 1 - side) / 2, oy = (y0 + y1 + 1 - side) / 2;
      out = new Bitmap(side, side, PixelFormat32bppARGB);
      BitmapData d; Rect r(0, 0, side, side);
      if (out->LockBits(&r, ImageLockModeWrite, PixelFormat32bppARGB, &d) == Ok) {
        for (int y = 0; y < side; y++) for (int x = 0; x < side; x++) {
          int sx = x + ox, sy = y + oy;
          ((UINT32*)((BYTE*)d.Scan0 + y * d.Stride))[x] = sx >= 0 && sy >= 0 && sx < w && sy < h ? c[sy * w + sx] : 0;
        }
        out->UnlockBits(&d);
      }
    }
  }
  DeleteObject(ii.hbmColor); DeleteObject(ii.hbmMask); DestroyIcon(ic);
  return out;
}
// Los accesos de Steam y Epic (.url) dicen dentro qué icono usan: se lee de ahí, en su mejor tamaño.
static Bitmap* iconOfUrl(const std::wstring& p) {
  wchar_t f[MAX_PATH] = L"", full[MAX_PATH]; GetPrivateProfileStringW(L"InternetShortcut", L"IconFile", L"", f, MAX_PATH, p.c_str());
  if (!f[0]) return nullptr;
  ExpandEnvironmentStringsW(f, full, MAX_PATH);
  int idx = GetPrivateProfileIntW(L"InternetShortcut", L"IconIndex", 0, p.c_str()), size = 256; size_t n = wcslen(full);
  if (n > 4 && !_wcsicmp(full + n - 4, L".ico")) {
    HANDLE h = CreateFileW(full, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return nullptr;
    BYTE b[1024]; DWORD rd = 0; ReadFile(h, b, sizeof b, &rd, nullptr); CloseHandle(h);
    if (rd >= 22) { int c = b[4] | b[5] << 8, best = 0; for (int i = 0; i < c && 6 + 16 * i + 16 <= (int)rd; i++) best = std::max(best, b[6 + 16 * i] ? (int)b[6 + 16 * i] : 256); if (best) size = best; }
  }
  HICON ic = nullptr; UINT id = 0;
  if (PrivateExtractIconsW(full, idx, size, size, &ic, &id, 1, 0) == 0 || !ic) return nullptr;
  return fromIcon(ic, false);
}
#include "carpetas.h"
static Bitmap* iconOf(const std::wstring& p) {
  if (Bitmap* b = iconoCarpeta(p)) return b;
  if (p.size() > 4 && !_wcsicmp(p.c_str() + p.size() - 4, L".url")) if (Bitmap* b = iconOfUrl(p)) return b;
  SHFILEINFOW fi{};
  if (!SHGetFileInfoW(p.c_str(), 0, &fi, sizeof fi, SHGFI_SYSICONINDEX)) return nullptr;
  for (int list : {SHIL_JUMBO, SHIL_EXTRALARGE}) {
    IImageList* il = nullptr; HICON ic = nullptr;
    if (FAILED(SHGetImageList(list, kIImageList, (void**)&il))) continue;
    il->GetIcon(fi.iIcon & 0xFFFFFF, ILD_TRANSPARENT, &ic); il->Release();     // sin la flechita
    if (!ic) continue;
    if (Bitmap* out = fromIcon(ic, list == SHIL_JUMBO)) return out;
  }
  return nullptr;
}

// Todo se reduce una sola vez a su tamaño exacto en pantalla: nítido y sin recalcular al mover el ratón.
static void hq(Graphics& g) { g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.SetPixelOffsetMode(PixelOffsetModeHighQuality); g.SetSmoothingMode(SmoothingModeAntiAlias); }
static void put(Graphics& g, Bitmap* b, RectF d) {
  ImageAttributes at; at.SetWrapMode(WrapModeTileFlipXY); g.DrawImage(b, d, 0, 0, (REAL)b->GetWidth(), (REAL)b->GetHeight(), UnitPixel, &at);
}
static double lz(double x) { x = std::fabs(x); if (x < 1e-6) return 1; if (x >= 3) return 0; x *= 3.14159265358979; return 3 * std::sin(x) * std::sin(x / 3) / (x * x); }
// Reescalado Lanczos: conserva el detalle fino que los métodos normales emborronan. Rellena el hueco recortando lo que sobre.
static Bitmap* sized(Bitmap* b, int w, int h) {
  if (!b) return nullptr;
  int bw = b->GetWidth(), bh = b->GetHeight(); double k = std::min((double)bw / w, (double)bh / h), ox = (bw - w * k) / 2, oy = (bh - h * k) / 2;
  BitmapData d; Rect full(0, 0, bw, bh); if (b->LockBits(&full, ImageLockModeRead, PixelFormat32bppPARGB, &d) != Ok) return b;
  double f = std::max(1.0, k), rad = 3 * f; std::vector<float> t((size_t)w * bh * 4);
  auto weights = [&](int n, double o, int lim, std::vector<int>& from, std::vector<std::vector<float>>& wt) {
    from.resize(n); wt.resize(n);
    for (int i = 0; i < n; i++) {
      double c = o + (i + .5) * k; int l = (int)std::floor(c - rad), q = (int)std::ceil(c + rad); from[i] = l; double sum = 0;
      for (int j = l; j < q; j++) { double v = lz((j + .5 - c) / f); wt[i].push_back((float)v); sum += v; }
      for (float& v : wt[i]) v = (float)(v / sum);
    }
  };
  std::vector<int> fx, fy; std::vector<std::vector<float>> wx, wy; weights(w, ox, bw, fx, wx); weights(h, oy, bh, fy, wy);
  for (int y = 0; y < bh; y++) { const BYTE* row = (BYTE*)d.Scan0 + y * d.Stride; for (int x = 0; x < w; x++) { float* o = &t[((size_t)y * w + x) * 4]; for (size_t j = 0; j < wx[x].size(); j++) { const BYTE* p = row + 4 * std::max(0, std::min(bw - 1, fx[x] + (int)j)); for (int c = 0; c < 4; c++) o[c] += p[c] * wx[x][j]; } } }
  b->UnlockBits(&d); delete b;
  Bitmap* r = new Bitmap(w, h, PixelFormat32bppPARGB); Rect all(0, 0, w, h); r->LockBits(&all, ImageLockModeWrite, PixelFormat32bppPARGB, &d);
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
    float v[4] = {}; for (size_t j = 0; j < wy[y].size(); j++) { const float* p = &t[((size_t)std::max(0, std::min(bh - 1, fy[y] + (int)j)) * w + x) * 4]; for (int c = 0; c < 4; c++) v[c] += p[c] * wy[y][j]; }
    BYTE* o = (BYTE*)d.Scan0 + y * d.Stride + x * 4; float al = std::max(0.f, std::min(255.f, v[3])); o[3] = (BYTE)(al + .5f); for (int c = 0; c < 3; c++) o[c] = (BYTE)(std::max(0.f, std::min(al, v[c])) + .5f);
  }
  r->UnlockBits(&d); return r;
}
static Bitmap* file(const std::wstring& p) {
  if (GetFileAttributesW(p.c_str()) == INVALID_FILE_ATTRIBUTES) return nullptr;
  Bitmap* b = Bitmap::FromFile(p.c_str()); if (b && b->GetLastStatus() == Ok && b->GetWidth()) return b;
  delete b; return nullptr;
}
static std::wstring findCover(const std::wstring& d, int depth) {
  for (const wchar_t* n : {L"\\library_600x900_2x.jpg", L"\\library_capsule_2x.jpg", L"\\library_600x900.jpg", L"\\library_capsule.jpg"})
    if (GetFileAttributesW((d + n).c_str()) != INVALID_FILE_ATTRIBUTES) return d + n;
  if (!depth) return L"";
  WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((d + L"\\*").c_str(), &f); std::wstring r;
  if (h == INVALID_HANDLE_VALUE) return r;
  do if ((f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && f.cFileName[0] != L'.') r = findCover(d + L"\\" + f.cFileName, depth - 1); while (r.empty() && FindNextFileW(h, &f));
  FindClose(h); return r;
}
static std::wstring raiz; static std::wstring root() { return raiz; }
static Bitmap* cover(const std::wstring& path, const std::wstring& name) {
  std::wstring base = root() + L"\\Iconos\\Portadas\\" + name;      // la tuya manda
  for (const wchar_t* e : {L".jpg", L".png", L".jpeg"}) if (Bitmap* b = file(base + e)) return b;
  wchar_t u[256] = L"", st[MAX_PATH] = L""; GetPrivateProfileStringW(L"InternetShortcut", L"URL", L"", u, 256, path.c_str());
  const wchar_t* k = L"steam://rungameid/"; if (wcsncmp(u, k, wcslen(k))) return nullptr;
  DWORD n = sizeof st; if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", RRF_RT_REG_SZ, nullptr, st, &n)) return nullptr;
  for (wchar_t* c = st; *c; c++) if (*c == L'/') *c = L'\\';
  std::wstring c = findCover(std::wstring(st) + L"\\appcache\\librarycache\\" + (u + wcslen(k)), 1);
  return c.empty() ? nullptr : file(c);
}
static bool covers = false;
// Miniatura de fotos, videos, PDF... la misma que ensena el Explorador
static Bitmap* miniatura(const std::wstring& p) {
  DWORD a = GetFileAttributesW(p.c_str()); if (a == INVALID_FILE_ATTRIBUTES || (a & FILE_ATTRIBUTE_DIRECTORY)) return nullptr; const wchar_t* e = wcsrchr(p.c_str(), L'.'); if (!e || !_wcsicmp(e, L".lnk") || !_wcsicmp(e, L".url") || !_wcsicmp(e, L".exe")) return nullptr;
  IShellItemImageFactory* f = nullptr; HBITMAP h = nullptr; if (FAILED(SHCreateItemFromParsingName(p.c_str(), nullptr, IID_PPV_ARGS(&f)))) return nullptr; f->GetImage({256, 256}, (SIIGBF)(SIIGBF_THUMBNAILONLY | SIIGBF_BIGGERSIZEOK), &h); f->Release(); if (!h) return nullptr;
  BITMAP b{}; GetObject(h, sizeof b, &b); int w = b.bmWidth, t = std::abs(b.bmHeight); Bitmap* o = nullptr; if (w > 0 && t > 0) { std::vector<UINT32> c((size_t)w * t); BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -t, 1, 32, BI_RGB}; HDC dc = GetDC(nullptr); GetDIBits(dc, h, 0, t, c.data(), &bi, DIB_RGB_COLORS); ReleaseDC(nullptr, dc); bool al = false, algo = false; for (UINT32 v : c) { al |= (v >> 24) != 0; algo |= v != 0; } if (!algo) { DeleteObject(h); return nullptr; }
    o = new Bitmap(w, t, PixelFormat32bppPARGB); BitmapData d; Rect q(0, 0, w, t); if (o->LockBits(&q, ImageLockModeWrite, PixelFormat32bppPARGB, &d) == Ok) { for (int y = 0; y < t; y++) for (int x = 0; x < w; x++) ((UINT32*)((BYTE*)d.Scan0 + y * d.Stride))[x] = al ? c[(size_t)y * w + x] : c[(size_t)y * w + x] | 0xFF000000; o->UnlockBits(&d); } }
  DeleteObject(h); return o;
}
static Bitmap* iconoSeguro(const std::wstring& p) { static CRITICAL_SECTION* c = [] { auto q = new CRITICAL_SECTION; InitializeCriticalSection(q); return q; }(); EnterCriticalSection(c); Bitmap* b = iconOf(p); LeaveCriticalSection(c); return b; }      // Windows no deja pedir iconos desde varios hilos a la vez
static Bitmap* card(const std::wstring& path, const std::wstring& name, bool cub, int w, int h, int tam, bool& plain) {      // caratula o miniatura; si no hay, una hecha con el icono y sus colores
  if (Bitmap* b = cub ? cover(path, name) : miniatura(path)) { Bitmap* o = new Bitmap(w, h, PixelFormat32bppPARGB); Graphics g(o); g.Clear(Color(255, 24, 18, 20)); b = sized(b, w, h); g.DrawImage(b, 0, 0, w, h); delete b; return o; } plain = cub;
  Bitmap* ic = iconoSeguro(path); Bitmap* o = new Bitmap(w, h, PixelFormat32bppPARGB); Graphics g(o); hq(g); g.Clear(Color(255, 24, 18, 20));
  if (!ic) { Sleep(30); ic = iconoSeguro(path); }
  if (ic) {
    Bitmap tiny(5, 5, PixelFormat32bppPARGB); { Graphics t(&tiny); hq(t); put(t, ic, RectF(0, 0, 5, 5)); }
    put(g, &tiny, RectF(-w * .25f, -h * .12f, w * 1.5f, h * 1.24f));
    LinearGradientBrush sh(PointF(0, -1), PointF(0, (REAL)h + 1), Color(120, 12, 8, 10), Color(225, 12, 8, 10)); g.FillRectangle(&sh, 0, 0, w, h);
    int d = std::min(tam, (int)(ic->GetWidth() * 1.5f)); ic = sized(ic, d, d); g.DrawImage(ic, (w - d) / 2, (h - d) / 2, d, d); delete ic;
  }
  return o;
}

static bool enlazada(const std::wstring& n);
static std::vector<Item> carga(const std::wstring& d, const std::wstring& sec) {
  std::vector<Item> v; leeColorCarpetas(); bool enl = enlazada(sec); WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((d + L"\\*").c_str(), &f); if (h == INVALID_HANDLE_VALUE) return v;
  do {
    std::wstring n = f.cFileName; if (n == L"." || n == L".." || (f.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM))) continue; size_t dot = n.rfind(L'.'); std::wstring e = dot == std::wstring::npos || !dot || (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? L"" : n.substr(dot);
    bool medias = false; for (const wchar_t* x : {L".crdownload", L".part", L".partial", L".tmp", L".download"}) medias |= !_wcsicmp(e.c_str(), x); if (medias) continue;      // descargas a medias
    Item it; it.path = d + L"\\" + n; it.name = enl ? n : n.substr(0, n.size() - e.size()); it.t = (ULONGLONG)f.ftLastWriteTime.dwHighDateTime << 32 | f.ftLastWriteTime.dwLowDateTime; it.carp = (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || !_wcsicmp(e.c_str(), L".lnk"); if (enl) it.orden = std::max(it.t, (ULONGLONG)f.ftCreationTime.dwHighDateTime << 32 | f.ftCreationTime.dwLowDateTime); v.push_back(it);
  } while (FindNextFileW(h, &f));
  FindClose(h); std::sort(v.begin(), v.end(), [&](const Item& a, const Item& b) { return enl && a.orden != b.orden ? a.orden > b.orden : CompareStringOrdinal(a.name.c_str(), -1, b.name.c_str(), -1, TRUE) == CSTR_LESS_THAN; }); return v;      // en una carpeta enlazada, lo ultimo primero
}

// ---- Juegos nuevos: al abrir Juegos se mira qué tienen instalado Steam y Epic y se añade lo que falte, con su carátula.
static std::wstring lee(const wchar_t* s, const std::wstring& k, const wchar_t* def);
static std::wstring ini() { return root() + L"\\Iconos\\novedades.ini"; }
static bool exists(const std::wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
static std::string slurp(const std::wstring& p) {
  std::string s; HANDLE h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
  if (h == INVALID_HANDLE_VALUE) return s;
  DWORD n = GetFileSize(h, nullptr), rd = 0; if (n != INVALID_FILE_SIZE && n < 64u << 20) { s.resize(n); if (n) ReadFile(h, &s[0], n, &rd, nullptr); s.resize(rd); }
  CloseHandle(h); return s;
}
static std::wstring wide(const std::string& s) { int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0); std::wstring w(n, 0); if (n) MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n); return w; }
static std::vector<std::wstring> ls(const std::wstring& pat) {
  std::vector<std::wstring> v; WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW(pat.c_str(), &f); if (h == INVALID_HANDLE_VALUE) return v;
  do if (f.cFileName[0] != L'.') v.push_back(f.cFileName); while (FindNextFileW(h, &f));
  FindClose(h); return v;
}
// Valor de una clave entre comillas: sirve para los .acf de Steam ("clave" "valor") y el JSON de Epic ("clave": "valor").
static std::wstring val(const std::string& t, const char* key, size_t from = 0, size_t to = std::string::npos) {
  std::string k = std::string("\"") + key + "\""; size_t p = t.find(k, from); if (p == std::string::npos || p >= to) return L"";
  p = t.find_first_not_of(" \t\r\n:", p + k.size()); if (p == std::string::npos) return L"";
  std::string o; if (t[p] != '"') { while (p < t.size() && isalnum((BYTE)t[p])) o += t[p++]; return wide(o); }
  for (p++; p < t.size() && t[p] != '"'; p++) {
    if (t[p] != '\\' || p + 1 >= t.size()) { o += t[p]; continue; }
    char c = t[++p];
    if (c == 'u' && p + 4 < t.size()) { wchar_t u = (wchar_t)strtoul(t.substr(p + 1, 4).c_str(), nullptr, 16); char b[4]; int n = WideCharToMultiByte(CP_UTF8, 0, &u, 1, b, 4, nullptr, nullptr); o.append(b, n); p += 4; }
    else o += c == 'n' || c == 't' || c == 'r' ? ' ' : c;
  }
  return wide(o);
}
static std::wstring clean(const std::wstring& s) { std::wstring o; for (wchar_t c : s) if (c >= 32 && !wcschr(L"\\/:*?\"<>|", c)) o += c; while (!o.empty() && o.back() == L' ') o.pop_back(); while (!o.empty() && o[0] == L' ') o.erase(0, 1); return o.substr(0, 100); }
static std::wstring steamPath() {
  wchar_t st[MAX_PATH] = L""; DWORD n = sizeof st; if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", RRF_RT_REG_SZ, nullptr, st, &n)) return L"";
  for (wchar_t* c = st; *c; c++) if (*c == L'/') *c = L'\\';
  return st;
}
static const wchar_t* EPIC = L"C:\\ProgramData\\Epic\\EpicGamesLauncher\\Data";
static std::wstring urlOf(const std::wstring& p) { wchar_t u[512] = L""; GetPrivateProfileStringW(L"InternetShortcut", L"URL", L"", u, 512, p.c_str()); return u; }

static bool addNew(const std::wstring& dir) {
  bool algo = false;
  struct Game { std::wstring id, name, url, icon; bool epic; }; std::vector<Game> g; bool sure = true;
  std::wstring st = steamPath();
  if (!st.empty()) {
    std::vector<std::wstring> libs{st}; std::string v = slurp(st + L"\\steamapps\\libraryfolders.vdf"); if (v.empty()) sure = false;
    for (size_t p = 0; (p = v.find("\"path\"", p)) != std::string::npos; p += 6) { std::wstring l = val(v, "path", p); bool rep = false; for (auto& x : libs) rep |= !_wcsicmp(x.c_str(), l.c_str()); if (!rep) libs.push_back(l); }
    for (auto& l : libs) {
      std::wstring d = l + L"\\steamapps\\"; if (!exists(d)) { sure = false; continue; }                  // disco desconectado
      for (auto& f : ls(d + L"appmanifest_*.acf")) {
        std::string a = slurp(d + f); std::wstring id = val(a, "appid"), nm = val(a, "name"); if (id.empty() || nm.empty()) { sure = false; continue; }
        if (id == L"228980" || !wcsncmp(nm.c_str(), L"Proton", 6) || !wcsncmp(nm.c_str(), L"Steam Linux", 11)) continue;   // piezas de Steam, no juegos
        if (!(_wtoi(val(a, "StateFlags").c_str()) & 4)) continue;                                        // aún descargándose
        g.push_back({L"steam-" + id, nm, L"steam://rungameid/" + id, st + L"\\steam.exe", false});
      }
    }
  }
  std::wstring m = std::wstring(EPIC) + L"\\Manifests\\";
  for (auto& f : ls(m + L"*.item")) {
    std::string a = slurp(m + f); std::wstring ns = val(a, "CatalogNamespace"), it = val(a, "CatalogItemId"), app = val(a, "AppName"), nm = val(a, "DisplayName"), base = val(a, "MainGameCatalogItemId");
    if (ns.empty() || it.empty() || app.empty() || nm.empty()) { sure = false; continue; }
    if (val(a, "bIsIncompleteInstall") == L"true" || (!base.empty() && base != it)) continue;             // a medias, o un DLC
    size_t c = a.find("\"AppCategories\""); if (c != std::string::npos && a.substr(c, a.find(']', c) - c).find("\"games\"") == std::string::npos) continue;   // programas
    std::wstring ic = val(a, "InstallLocation") + L"\\" + val(a, "LaunchExecutable"); for (wchar_t& x : ic) if (x == L'/') x = L'\\';
    g.push_back({L"epic-" + it, nm, L"com.epicgames.launcher://apps/" + ns + L":" + it + L":" + app + L"?action=launch", ic, true});
  }
  std::vector<std::wstring> have; for (auto& d : ls(root() + L"\\*")) for (auto& f : ls(root() + L"\\" + d + L"\\*.url")) have.push_back(urlOf(root() + L"\\" + d + L"\\" + f));
  for (Game& x : g) {
    if (GetPrivateProfileIntW(L"vistos", x.id.c_str(), 0, ini().c_str())) continue;                       // ya se añadió: si lo quitas, no vuelve
    bool in = false; for (auto& u : have) in |= x.epic ? u.find(x.id.substr(5)) != std::wstring::npos : u == x.url;
    if (!in) {
      std::wstring n = clean(x.name); if (n.empty()) continue;
      if (exists(dir + L"\\" + n + L".url") || exists(dir + L"\\" + n + L".lnk")) n += x.epic ? L" (Epic)" : L" (Steam)";
      std::wstring t = L"\xFEFF[InternetShortcut]\r\nURL=" + x.url + L"\r\nIconFile=" + x.icon + L"\r\nIconIndex=0\r\n";
      HANDLE h = CreateFileW((dir + L"\\" + n + L".url").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, 0, nullptr); if (h == INVALID_HANDLE_VALUE) continue;
      DWORD w; WriteFile(h, t.data(), (DWORD)(t.size() * 2), &w, nullptr); CloseHandle(h); algo = true;
    }
    WritePrivateProfileStringW(L"vistos", x.id.c_str(), L"1", ini().c_str());
  }
  if (sure) {                                                                                           // desinstalado: se olvida, para volver a añadirlo si lo reinstalas
    std::vector<wchar_t> b(32768); GetPrivateProfileStringW(L"vistos", nullptr, L"", b.data(), (DWORD)b.size(), ini().c_str());
    for (wchar_t* p = b.data(); *p; p += wcslen(p) + 1) { bool in = false; for (Game& x : g) in |= x.id == p; if (!in) WritePrivateProfileStringW(L"vistos", p, nullptr, ini().c_str()); }
  }
  return algo;
}

// Carátulas que faltan: de dónde bajarlas.
static std::wstring epicCover(const std::wstring& item) {
  static std::string cat; static bool done = false;
  if (!done) { done = true; std::string b = slurp(std::wstring(EPIC) + L"\\Catalog\\catcache.bin"); DWORD n = 0; if (!b.empty() && CryptStringToBinaryA(b.data(), (DWORD)b.size(), CRYPT_STRING_BASE64, nullptr, &n, nullptr, nullptr)) { cat.resize(n); CryptStringToBinaryA(b.data(), (DWORD)b.size(), CRYPT_STRING_BASE64, (BYTE*)&cat[0], &n, nullptr, nullptr); cat.resize(n); } }
  std::string id(item.begin(), item.end()); size_t p = cat.find("{\"id\":\"" + id + "\",\"namespace\""); if (p == std::string::npos) return L"";
  size_t e = cat.find("\"entitlementName\"", p); if (e != std::string::npos) e = cat.find("\"entitlementName\"", e + 5);
  size_t t = cat.find("\"DieselGameBoxTall\"", p); return t == std::string::npos || t >= e ? L"" : val(cat, "url", t, e);
}
static std::wstring fuente(const Item& it) {
  std::wstring u = urlOf(it.path), id, src, web = lee(L"portadas", it.name, L""); const std::wstring ks = L"steam://rungameid/", ke = L"com.epicgames.launcher://apps/";
  if (!web.empty()) { id = it.name; for (wchar_t& c : id) if (c == L'=') c = L'-'; src = web; }
  else if (!u.compare(0, ks.size(), ks)) { id = u.substr(ks.size()); if (id.find_first_not_of(L"0123456789") != std::wstring::npos) return L""; src = L"https://shared.steamstatic.com/store_item_assets/steam/apps/" + id + L"/library_600x900.jpg"; }
  else if (!u.compare(0, ke.size(), ke)) { for (size_t p; (p = u.find(L"%3A")) != std::wstring::npos;) u.replace(p, 3, L":"); size_t a = u.find(L':', ke.size()), b = a == std::wstring::npos ? a : u.find(L':', a + 1); if (b == std::wstring::npos) return L""; id = u.substr(a + 1, b - a - 1); src = epicCover(id); }
  if (src.empty()) return L""; int tries = GetPrivateProfileIntW(L"caratulas", id.c_str(), 0, ini().c_str()); if (tries >= 4) return L""; WritePrivateProfileStringW(L"caratulas", id.c_str(), std::to_wstring(tries + 1).c_str(), ini().c_str());
  for (size_t p; (p = src.find(L' ')) != std::wstring::npos;) src.replace(p, 1, L"%20"); return src;
}
static int guardaPortada(Bitmap* im, const std::wstring& name, bool pisa) {
  Bitmap* o = sized(im, 600, 900); static const CLSID jpg = {0x557cf401,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}}; ULONG q = 92; EncoderParameters ep; ep.Count = 1; ep.Parameter[0] = {{0x1d5be4b5,0xfa4a,0x452d,{0x9c,0xdd,0x5d,0xb3,0x51,0x05,0xe7,0xeb}}, 1, EncoderParameterValueTypeLong, &q};
  std::wstring f = root() + L"\\Iconos\\Portadas\\" + name + L".jpg", t = f + L".tmp"; if (!pisa && exists(f)) return 0;
  if (o->Save(t.c_str(), &jpg, &ep) != Ok) return 6;
  return MoveFileExW(t.c_str(), f.c_str(), MOVEFILE_REPLACE_EXISTING) ? 0 : 7;
}
static int download(const std::wstring& url, const std::wstring& name) {         // solo las webs de imágenes de Steam, Epic y SteamGridDB
  wchar_t host[128] = L"", path[2048] = L""; URL_COMPONENTS uc{}; uc.dwStructSize = sizeof uc; uc.lpszHostName = host; uc.dwHostNameLength = 128; uc.lpszUrlPath = path; uc.dwUrlPathLength = 2048;
  if (name.empty() || name != clean(name) || !WinHttpCrackUrl(url.c_str(), 0, 0, &uc) || uc.nScheme != INTERNET_SCHEME_HTTPS) return 1;
  std::wstring hs = host; auto ends = [&](const wchar_t* e) { size_t n = wcslen(e); return hs.size() > n && !_wcsicmp(hs.c_str() + hs.size() - n, e); };
  if (!ends(L".epicgames.com") && !ends(L".steamstatic.com") && !ends(L".steamgriddb.com")) return 2;
  HINTERNET s = WinHttpOpen(L"Lanzador/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0); if (!s) return 3; WinHttpSetTimeouts(s, 5000, 5000, 5000, 10000);
  HINTERNET c = WinHttpConnect(s, host, INTERNET_DEFAULT_HTTPS_PORT, 0), r = c ? WinHttpOpenRequest(c, L"GET", path, nullptr, nullptr, nullptr, WINHTTP_FLAG_SECURE) : nullptr;
  DWORD code = 0, n = sizeof code; std::string d;
  if (!r || !WinHttpSendRequest(r, nullptr, 0, nullptr, 0, 0, 0) || !WinHttpReceiveResponse(r, nullptr) || !WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &n, nullptr) || code != 200) return 4;
  char b[65536]; while (WinHttpReadData(r, b, sizeof b, &n) && n && d.size() < 20u << 20) d.append(b, n);
  IStream* m = SHCreateMemStream((const BYTE*)d.data(), (UINT)d.size()); Bitmap* im = m ? Bitmap::FromStream(m) : nullptr; if (!im || im->GetLastStatus() != Ok || !im->GetWidth()) return 5;
  return guardaPortada(im, name, false);
}

// Texto: DirectWrite, el mismo motor que usa Windows 11 (mucho más nítido que el antiguo).
struct Txt { std::wstring s; D2D1_RECT_F r; int style; UINT32 rgb; float a; };
static std::vector<Txt> txts;
static ID2D1DCRenderTarget* rt; static const int NF = 10; static IDWriteTextFormat *fmtA[NF], *fmtB[NF], **fmt = fmtA; static ID2D1Factory* d2; static IDWriteFactory* dw;      // A: el dock a su tamano; B: las tarjetas
static void text(const std::wstring& s, RectF r, int style, UINT32 rgb, float a = 1) { if (a > .01f) txts.push_back({s, {r.X, r.Y, r.X + r.Width, r.Y + r.Height}, style, rgb, a}); }
static void formatos(IDWriteTextFormat** f, float e) {
  if (!dw) return; static IDWriteFontCollection* fc = nullptr; if (!fc) dw->GetSystemFontCollection(&fc, FALSE); auto familia = [&](const wchar_t* n) { UINT32 i; BOOL ok = FALSE; if (fc) fc->FindFamilyName(n, &i, &ok); return ok ? n : L"Segoe UI"; };
  struct { float t; int peso, al, v; bool una; } q[NF] = {{20, 600, 0, 1, false}, {14, 500, 1, 0, false}, {14, 600, 1, 0, false}, {12.6f, 500, 1, 0, false}, {13.4f, 600, 0, 1, true}, {12, 500, 0, 1, true}, {12, 500, 2, 1, true}, {16, 600, 0, 1, true}, {25, 600, 0, 1, true}, {34, 600, 0, 1, true}};
  for (int i = 0; i < NF; i++) {
    if (f[i]) { f[i]->Release(); f[i] = nullptr; } dw->CreateTextFormat(familia(i == 0 || i >= 7 ? L"Segoe UI Variable Display" : L"Segoe UI Variable Text"), nullptr, (DWRITE_FONT_WEIGHT)q[i].peso, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, q[i].t * e, L"es-es", &f[i]); if (!f[i]) continue;
    f[i]->SetTextAlignment(q[i].al == 1 ? DWRITE_TEXT_ALIGNMENT_CENTER : q[i].al ? DWRITE_TEXT_ALIGNMENT_TRAILING : DWRITE_TEXT_ALIGNMENT_LEADING); f[i]->SetParagraphAlignment(q[i].v ? DWRITE_PARAGRAPH_ALIGNMENT_CENTER : DWRITE_PARAGRAPH_ALIGNMENT_NEAR); if (q[i].una) f[i]->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
    IDWriteInlineObject* dots = nullptr; DWRITE_TRIMMING t{DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0}; dw->CreateEllipsisTrimmingSign(f[i], &dots); f[i]->SetTrimming(&t, dots); if (dots) dots->Release();
  }
}
static void initText() {
  if (!d2 && (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory), nullptr, (void**)&d2)) || FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown**)&dw)))) return;
  D2D1_RENDER_TARGET_PROPERTIES p{}; p.type = D2D1_RENDER_TARGET_TYPE_SOFTWARE; p.pixelFormat = {DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED}; p.dpiX = p.dpiY = 96; if (!rt && FAILED(d2->CreateDCRenderTarget(&p, &rt))) { rt = nullptr; return; } formatos(fmtA, S);
  IDWriteRenderingParams* rp = nullptr; if (SUCCEEDED(dw->CreateCustomRenderingParams(1.8f, .6f, 0.f, DWRITE_PIXEL_GEOMETRY_FLAT, DWRITE_RENDERING_MODE_CLEARTYPE_NATURAL_SYMMETRIC, &rp))) { rt->SetTextRenderingParams(rp); rp->Release(); }
  rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
}
static void flushText() {
  if (rt) {
    GdiFlush(); RECT r{0, 0, W, H}; rt->BindDC(mem, &r); rt->BeginDraw();
    for (Txt& t : txts) if (fmt[t.style]) {
      ID2D1SolidColorBrush* b = nullptr; D2D1_COLOR_F c{((t.rgb >> 16) & 255) / 255.f, ((t.rgb >> 8) & 255) / 255.f, (t.rgb & 255) / 255.f, t.a}; rt->CreateSolidColorBrush(&c, nullptr, &b);
      rt->DrawText(t.s.c_str(), (UINT32)t.s.size(), fmt[t.style], &t.r, b, D2D1_DRAW_TEXT_OPTIONS_CLIP, DWRITE_MEASURING_MODE_NATURAL); if (b) b->Release();
    }
    rt->EndDraw(); GdiFlush();
  }
  txts.clear();
}

static void rr(GraphicsPath& p, float x, float y, float w, float h, float r) {
  float d = r * 2; p.Reset();
  p.AddArc(x, y, d, d, 180, 90); p.AddArc(x + w - d, y, d, d, 270, 90);
  p.AddArc(x + w - d, y + h - d, d, d, 0, 90); p.AddArc(x, y + h - d, d, d, 90, 90); p.CloseFigure();
}
static double ahora() { static LARGE_INTEGER f{}; LARGE_INTEGER c; if (!f.QuadPart) QueryPerformanceFrequency(&f); QueryPerformanceCounter(&c); return c.QuadPart * 1000.0 / f.QuadPart; }
static float lim(float v) { return std::max(0.f, std::min(1.f, v)); }
static float suave(float t) { t = 1 - lim(t); return 1 - t * t * t * t; }
static float ese(float t) { t = lim(t); return t * t * (3 - 2 * t); }
static Bitmap* pintaIcono(Bitmap* b);
#include "soltar.h"
#include "estilo.h"
#include "ventana.h"
#include "musica.h"
#include "barra.h"

// "Actualizar dock.exe": cierra el dock, guarda el anterior en Copia, se pone en su sitio y lo abre.
static int actualiza(const wchar_t* yo) {
  for (const wchar_t* c : {CLS, BAR}) if (HWND v = FindWindowW(c, nullptr)) { DWORD p = 0; GetWindowThreadProcessId(v, &p); HANDLE h = OpenProcess(SYNCHRONIZE, FALSE, p); PostMessageW(v, WM_CLOSE, 0, 0); if (h) { WaitForSingleObject(h, 5000); CloseHandle(h); } }
  std::wstring a = dir + L"\\Dock.exe", c = dir + L"\\Copia"; CreateDirectoryW(c.c_str(), nullptr); bool ok = !exists(a); for (int i = 0; !ok && i < 20; i++) { ok = MoveFileExW(a.c_str(), (c + L"\\Dock anterior.exe").c_str(), MOVEFILE_REPLACE_EXISTING) != 0; if (!ok) Sleep(150); }
  if (!ok || !CopyFileW(yo, a.c_str(), FALSE)) { if (!exists(a)) MoveFileW((c + L"\\Dock anterior.exe").c_str(), a.c_str()); MessageBoxW(nullptr, L"No se ha podido actualizar: cierra el dock con clic derecho y vuelve a abrir este archivo.", L"Dock", MB_ICONINFORMATION); return 1; }
  ShellExecuteW(nullptr, nullptr, a.c_str(), L"--dock", dir.c_str(), SW_SHOWNORMAL); return 0;
}
int WINAPI wWinMain(HINSTANCE in, HINSTANCE, LPWSTR, int) {
  int argc; LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc); wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH); dir = exe; dir = dir.substr(0, dir.rfind(L'\\')); raiz = dir;
  std::wstring yo = exe; yo = yo.substr(yo.rfind(L'\\') + 1); if (!_wcsnicmp(yo.c_str(), L"Actualizar dock", 15)) return actualiza(exe); cargaEstilo();
  return argc > 1 && !wcscmp(argv[1], L"--ventana") ? ventana(in) : barra(in);
}
