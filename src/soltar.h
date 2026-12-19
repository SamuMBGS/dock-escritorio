// ==== Arrastrar y soltar: mete en una seccion lo que le sueltes, sin perder nunca nada. ====
static std::wstring conocida(REFKNOWNFOLDERID id) { PWSTR p = nullptr; std::wstring r; if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &p))) r = p; CoTaskMemFree(p); return r; }
static bool dentroDe(const std::wstring& p, const std::wstring& b) { return !b.empty() && p.size() > b.size() && p[b.size()] == L'\\' && !_wcsnicmp(p.c_str(), b.c_str(), b.size()); }
static std::wstring padre(const std::wstring& p) { return p.substr(0, p.rfind(L'\\')); }
static std::wstring hoja(const std::wstring& p) { return p.substr(p.rfind(L'\\') + 1); }
static std::wstring ext(const std::wstring& p) { std::wstring h = hoja(p); size_t d = h.rfind(L'.'); return d == std::wstring::npos || !d ? L"" : h.substr(d); }
static bool esAcceso(const std::wstring& p) { std::wstring e = ext(p); return !_wcsicmp(e.c_str(), L".lnk") || !_wcsicmp(e.c_str(), L".url") || !_wcsicmp(e.c_str(), L".appref-ms"); }
static bool esCarpeta(const std::wstring& p) { DWORD a = GetFileAttributesW(p.c_str()); return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY); }
static std::wstring libre(const std::wstring& d, const std::wstring& nombre, const std::wstring& e) { std::wstring r = d + L"\\" + nombre + e; for (int i = 2; exists(r); i++) r = d + L"\\" + nombre + L" (" + std::to_wstring(i) + L")" + e; return r; }
static std::wstring sinExt(const std::wstring& p) { std::wstring h = hoja(p); return esCarpeta(p) ? h : h.substr(0, h.size() - ext(p).size()); }
// ==== Ajustes del dock (dock.ini) ====
static std::wstring ajustes() { return root() + L"\\dock.ini"; }
static std::wstring lee(const wchar_t* s, const std::wstring& k, const wchar_t* def) { std::vector<wchar_t> b(4096); GetPrivateProfileStringW(s, k.c_str(), def, b.data(), 4096, ajustes().c_str()); return b.data(); }
static void pon(const wchar_t* s, const std::wstring& k, const std::wstring& v) { WritePrivateProfileStringW(s, k.c_str(), v.c_str(), ajustes().c_str()); }
static std::vector<std::wstring> trozos(const std::wstring& l) { std::vector<std::wstring> v; std::wstring n; for (wchar_t c : l + L",") { if (c != L',') { n += c; continue; } if (!n.empty()) v.push_back(n); n.clear(); } return v; }
struct Conocida { const wchar_t* marca; const wchar_t* nombre; const GUID* id; };
static const Conocida CON[] = {{L"*descargas", L"Descargas", &FOLDERID_Downloads}, {L"*documentos", L"Documentos", &FOLDERID_Documents}, {L"*imagenes", L"Im\u00e1genes", &FOLDERID_Pictures}, {L"*musica", L"M\u00fasica", &FOLDERID_Music}, {L"*videos", L"V\u00eddeos", &FOLDERID_Videos}};
static bool enlazada(const std::wstring& n) { return !lee(L"destinos", n, L"").empty(); }
static std::wstring rutaDe(const std::wstring& n) { std::wstring d = lee(L"destinos", n, L""); if (d.empty()) return root() + L"\\" + n; for (auto& c : CON) if (d == c.marca) { std::wstring p = conocida(*c.id); if (!p.empty()) return p; } return d; }
static std::wstring aparcamiento() { return conocida(FOLDERID_Documents) + L"\\Escritorio"; }        // aqui van los documentos que quitas del escritorio
static void apunta(const std::wstring& de, const std::wstring& a) {            // diario de movimientos, por si quieres deshacer algo
  CreateDirectoryW((root() + L"\\Copia").c_str(), nullptr); HANDLE h = CreateFileW((root() + L"\\Copia\\movimientos.txt").c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, 0, nullptr); if (h == INVALID_HANDLE_VALUE) return;
  SYSTEMTIME t; GetLocalTime(&t); wchar_t f[40]; swprintf(f, 40, L"%04d-%02d-%02d %02d:%02d  ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute); std::wstring l = f + de + L"  ->  " + a + L"\r\n"; DWORD w; LARGE_INTEGER z{}; GetFileSizeEx(h, &z); if (!z.QuadPart) l = L"\xFEFF" + l; WriteFile(h, l.data(), (DWORD)(l.size() * 2), &w, nullptr); CloseHandle(h);
}
static bool mueveA(const std::wstring& de, const std::wstring& a) { if (!MoveFileExW(de.c_str(), a.c_str(), MOVEFILE_COPY_ALLOWED)) return false; apunta(de, a); SHChangeNotify(SHCNE_UPDATEDIR, SHCNF_PATHW, padre(de).c_str(), nullptr); SHChangeNotify(SHCNE_UPDATEDIR, SHCNF_PATHW, padre(a).c_str(), nullptr); return true; }
static bool creaAcceso(const std::wstring& en, const std::wstring& destino, PCIDLIST_ABSOLUTE id = nullptr) {
  IShellLinkW* l = nullptr; IPersistFile* f = nullptr; if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void**)&l))) return false;
  if (id) l->SetIDList(id); else { l->SetPath(destino.c_str()); l->SetWorkingDirectory(esCarpeta(destino) ? destino.c_str() : padre(destino).c_str()); }
  bool ok = SUCCEEDED(l->QueryInterface(IID_IPersistFile, (void**)&f)) && SUCCEEDED(f->Save(en.c_str(), TRUE)); if (f) f->Release(); l->Release(); return ok;
}
static std::wstring destinoDe(const std::wstring& lnk) {
  std::wstring r; IShellLinkW* l = nullptr; IPersistFile* f = nullptr; if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void**)&l))) return r;
  if (SUCCEEDED(l->QueryInterface(IID_IPersistFile, (void**)&f)) && SUCCEEDED(f->Load(lnk.c_str(), STGM_READ))) { wchar_t p[1024] = L""; if (SUCCEEDED(l->GetPath(p, 1024, nullptr, 0))) r = p; } if (f) f->Release(); l->Release(); return r;
}
// Una ruta a una seccion. Accesos: se mueven. Documentos del escritorio: se guardan en Documentos\Escritorio y queda su acceso. Lo demas: solo un acceso, el original no se toca.
static bool meteReal(const std::wstring& sec, const std::wstring& p);
static bool meteRuta(const std::wstring& sec, const std::wstring& p) {
  if (!dentroDe(sec, root())) return meteReal(sec, p);
  std::wstring esc = conocida(FOLDERID_Desktop), com = conocida(FOLDERID_PublicDesktop); if (p.size() < 4 || !_wcsicmp(p.c_str(), root().c_str()) || !_wcsicmp(padre(p).c_str(), root().c_str()) || dentroDe(root(), p) || !_wcsicmp(p.c_str(), esc.c_str())) return false;
  if (!_wcsicmp(padre(p).c_str(), sec.c_str())) return false;                                  // ya estaba ahi
  bool enEsc = !_wcsicmp(padre(p).c_str(), esc.c_str());
  if (dentroDe(p, root())) return mueveA(p, libre(sec, sinExt(p), esCarpeta(p) ? L"" : ext(p)));
  if (esAcceso(p)) { std::wstring a = libre(sec, sinExt(p), ext(p)); return enEsc ? mueveA(p, a) : CopyFileW(p.c_str(), a.c_str(), TRUE) != 0; }
  std::wstring real = p;
  if (enEsc) { std::wstring ap = aparcamiento(); CreateDirectoryW(ap.c_str(), nullptr); std::wstring a = libre(ap, sinExt(p), esCarpeta(p) ? L"" : ext(p)); if (mueveA(p, a)) real = a; }
  return creaAcceso(libre(sec, sinExt(real), L".lnk"), real);
}
// Una seccion enlazada es una carpeta real: ahi se guardan los archivos de verdad (los del escritorio y el dock se mueven; los de otros sitios se copian)
static bool meteReal(const std::wstring& sec, const std::wstring& p) {
  std::wstring esc = conocida(FOLDERID_Desktop); if (p.size() < 4 || !_wcsicmp(padre(p).c_str(), sec.c_str()) || !_wcsicmp(p.c_str(), sec.c_str()) || dentroDe(sec, p) || !_wcsicmp(padre(p).c_str(), root().c_str()) || !_wcsicmp(p.c_str(), esc.c_str())) return false;
  if (!_wcsicmp(padre(p).c_str(), esc.c_str()) || dentroDe(p, root())) return mueveA(p, libre(sec, sinExt(p), esCarpeta(p) ? L"" : ext(p)));
  std::wstring a = p + L'\0', b = sec + L'\0'; SHFILEOPSTRUCTW o{}; o.wFunc = FO_COPY; o.pFrom = a.c_str(); o.pTo = b.c_str(); o.fFlags = FOF_ALLOWUNDO | FOF_RENAMEONCOLLISION; return !SHFileOperationW(&o) && !o.fAnyOperationsAborted;
}
static int mete(const std::wstring& sec, IDataObject* d) {
  int n = 0; IShellItemArray* v = nullptr; CreateDirectoryW(sec.c_str(), nullptr);
  if (SUCCEEDED(SHCreateShellItemArrayFromDataObject(d, IID_PPV_ARGS(&v)))) {
    DWORD c = 0; v->GetCount(&c);
    for (DWORD i = 0; i < c; i++) { IShellItem* it = nullptr; if (FAILED(v->GetItemAt(i, &it))) continue; PWSTR s = nullptr;
      if (SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &s)) && s) { n += meteRuta(sec, s); CoTaskMemFree(s); }
      else { PIDLIST_ABSOLUTE id = nullptr; PWSTR nm = nullptr; it->GetDisplayName(SIGDN_NORMALDISPLAY, &nm); if (nm && SUCCEEDED(SHGetIDListFromObject(it, &id))) { std::wstring q = clean(nm); if (!q.empty()) n += creaAcceso(libre(sec, q, L".lnk"), L"", id); } CoTaskMemFree(nm); CoTaskMemFree(id); }      // apps de la Tienda
      it->Release(); }
    v->Release(); if (n) return n;
  }
  FORMATETC f{(CLIPFORMAT)RegisterClipboardFormatW(L"UniformResourceLocatorW"), nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL}; STGMEDIUM m{};      // un enlace del navegador
  if (SUCCEEDED(d->GetData(&f, &m))) { std::wstring u = (wchar_t*)GlobalLock(m.hGlobal); GlobalUnlock(m.hGlobal); ReleaseStgMedium(&m); u = u.substr(0, u.find_first_of(L"\r\n"));
    if (!u.compare(0, 7, L"http://") || !u.compare(0, 8, L"https://")) { size_t a = u.find(L"//") + 2; std::wstring h = u.substr(a, u.find(L'/', a) - a); if (!h.compare(0, 4, L"www.")) h = h.substr(4); std::wstring p = libre(sec, clean(h), L".url"); if (WritePrivateProfileStringW(L"InternetShortcut", L"URL", u.c_str(), p.c_str())) n++; } }
  return n;
}
static void aLaPapelera(HWND h, const std::vector<std::wstring>& v) { std::wstring s; for (auto& p : v) { s += p; s += L'\0'; } s += L'\0'; if (v.empty()) return; SHFILEOPSTRUCTW o{}; o.hwnd = h; o.wFunc = FO_DELETE; o.pFrom = s.c_str(); o.fFlags = FOF_ALLOWUNDO | FOF_WANTNUKEWARNING; SHFileOperationW(&o); }
static std::vector<std::wstring> rutas(IDataObject* d) { std::vector<std::wstring> r; FORMATETC f{CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL}; STGMEDIUM m{}; if (FAILED(d->GetData(&f, &m))) return r; HDROP h = (HDROP)m.hGlobal; UINT n = DragQueryFileW(h, ~0u, nullptr, 0); for (UINT i = 0; i < n; i++) { std::wstring s(DragQueryFileW(h, i, nullptr, 0) + 1, 0); s.resize(DragQueryFileW(h, i, &s[0], (UINT)s.size())); r.push_back(s); } ReleaseStgMedium(&m); return r; }

static void rotulo(IDataObject* d, int tipo, const wchar_t* msg, const std::wstring& que) {      // el texto que Windows pone junto al cursor: "Anadir a Juegos"
  HGLOBAL g = GlobalAlloc(GHND, sizeof(DROPDESCRIPTION)); DROPDESCRIPTION* p = (DROPDESCRIPTION*)GlobalLock(g); p->type = (DROPIMAGETYPE)tipo; lstrcpynW(p->szMessage, msg, MAX_PATH); lstrcpynW(p->szInsert, que.c_str(), MAX_PATH); GlobalUnlock(g);
  FORMATETC f{(CLIPFORMAT)RegisterClipboardFormatW(CFSTR_DROPDESCRIPTION), nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL}; STGMEDIUM m{}; m.tymed = TYMED_HGLOBAL; m.hGlobal = g; if (FAILED(d->SetData(&f, &m, TRUE))) GlobalFree(g);
}
struct Destino : IDropTarget {
  std::wstring (*encima)(POINT, bool fuera); bool (*suelta)(POINT, IDataObject*); HWND h; IDropTargetHelper* ay = nullptr; IDataObject* d = nullptr; std::wstring ult;
  Destino(HWND w, std::wstring (*e)(POINT, bool), bool (*s)(POINT, IDataObject*)) : encima(e), suelta(s), h(w) { CoCreateInstance(CLSID_DragDropHelper, nullptr, CLSCTX_INPROC_SERVER, IID_IDropTargetHelper, (void**)&ay); }
  virtual ~Destino() {}
  STDMETHODIMP QueryInterface(REFIID i, void** p) override { if (i == IID_IUnknown || i == IID_IDropTarget) { *p = this; return S_OK; } *p = nullptr; return E_NOINTERFACE; }
  STDMETHODIMP_(ULONG) AddRef() override { return 2; } STDMETHODIMP_(ULONG) Release() override { return 1; }
  DWORD ve(POINTL p, DWORD ef) {
    POINT q{p.x, p.y}; ScreenToClient(h, &q); std::wstring t = encima(q, false); DWORD r = t.empty() ? DROPEFFECT_NONE : ef & DROPEFFECT_COPY ? DROPEFFECT_COPY : ef & DROPEFFECT_LINK ? DROPEFFECT_LINK : ef & DROPEFFECT_MOVE;
    if (d && t != ult) { ult = t; if (t.empty()) rotulo(d, DROPIMAGE_INVALID, L"", L""); else if (t[0] == L'!') rotulo(d, DROPIMAGE_WARNING, L"Mover a la %1", t.substr(1)); else rotulo(d, DROPIMAGE_COPY, L"Añadir a %1", t); } return r;
  }
  STDMETHODIMP DragEnter(IDataObject* o, DWORD, POINTL p, DWORD* e) override { d = o; d->AddRef(); ult = L"\x1"; *e = ve(p, *e); POINT q{p.x, p.y}; if (ay) ay->DragEnter(h, o, &q, *e); return S_OK; }
  STDMETHODIMP DragOver(DWORD, POINTL p, DWORD* e) override { *e = ve(p, *e); POINT q{p.x, p.y}; if (ay) ay->DragOver(&q, *e); return S_OK; }
  void fin() { encima({-1, -1}, true); if (d) { rotulo(d, DROPIMAGE_INVALID, L"", L""); d->Release(); d = nullptr; } }
  STDMETHODIMP DragLeave() override { if (ay) ay->DragLeave(); fin(); return S_OK; }
  STDMETHODIMP Drop(IDataObject* o, DWORD, POINTL p, DWORD* e) override { POINT q{p.x, p.y}; if (ay) ay->Drop(o, &q, *e); ScreenToClient(h, &q); bool ok = suelta(q, o); *e = ok && (*e & DROPEFFECT_COPY) ? DROPEFFECT_COPY : ok && (*e & DROPEFFECT_LINK) ? DROPEFFECT_LINK : DROPEFFECT_NONE; fin(); return S_OK; }      // nunca se responde "mover": el original no lo borra nadie
};

static std::wstring minus(std::wstring s) { if (!s.empty()) CharLowerBuffW(&s[0], (DWORD)s.size()); return s; }
static std::wstring iconoDe(const std::wstring& n) { std::wstring b = root() + L"\\Iconos\\", i = lee(L"iconos", n, L""); if (!i.empty() && exists(b + i)) return b + i; i = b + minus(n) + L".ico"; return exists(i) ? i : b + L"galeria\\estrella.ico"; }
static void menusOscuros() { if (HMODULE u = LoadLibraryExW(L"uxtheme.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32)) { auto f = (int(WINAPI*)(int))(void*)GetProcAddress(u, MAKEINTRESOURCEA(135)); auto g = (void(WINAPI*)())(void*)GetProcAddress(u, MAKEINTRESOURCEA(136)); if (f) f(2); if (g) g(); } }

// ==== Ventana para poner nombre (y elegir icono) ====
struct Editor { std::wstring titulo, nombre, icono; bool conIconos = false, ok = false, fin = false; HWND w = nullptr, e = nullptr; std::vector<std::pair<std::wstring, Bitmap*>> gal; int sel = -1, hov = -1; };
static Editor* ed; static bool (*latido)() = nullptr;      // deja que el dock siga animandose mientras tanto
static const int EC = 60, EN = 7;
static RECT edIcono(int i) { int x = px(24) + i % EN * px(EC), y = px(122) + i / EN * px(EC); return {x, y, x + px(52), y + px(52)}; }
static RECT edBoton(int i) { RECT r; GetClientRect(ed->w, &r); int x = r.right - px(24) - px(110) * (2 - i) - (i ? 0 : px(10)), y = r.bottom - px(56); return {x, y, x + px(110), y + px(36)}; }
static int edHit(POINT p) { for (size_t i = 0; i < ed->gal.size(); i++) { RECT r = edIcono((int)i); if (PtInRect(&r, p)) return (int)i; } for (int i = 0; i < 2; i++) { RECT r = edBoton(i); if (PtInRect(&r, p)) return 1000 + i; } return -1; }
static void edPinta(HDC dst) {
  RECT c; GetClientRect(ed->w, &c); Bitmap b(c.right, c.bottom, PixelFormat32bppPARGB); Graphics g(&b); hq(g); g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit); g.Clear(Color(255, 24, 23, 27)); GraphicsPath p;
  auto txt = [&](const std::wstring& s, RectF r, float t, bool neg, UINT32 col, bool cen) { FontFamily ff(L"Segoe UI"); Font f(&ff, t * S, neg ? FontStyleBold : FontStyleRegular, UnitPixel); StringFormat sf; if (cen) sf.SetAlignment(StringAlignmentCenter); sf.SetLineAlignment(StringAlignmentCenter); SolidBrush q(Color(0xFF000000 | col)); g.DrawString(s.c_str(), -1, &f, r, &sf, &q); };
  txt(ed->titulo, RectF(22 * S, 14 * S, c.right - 44 * S, 30 * S), 17, true, 0xF4F1F1, false);
  rr(p, 24 * S, 56 * S, c.right - 48 * S, 38 * S, 9 * S); SolidBrush cb(Color(255, 38, 37, 43)); g.FillPath(&cb, &p); Pen cp(acento(150), 1.4f * S); g.DrawPath(&cp, &p);
  if (ed->conIconos) txt(L"Icono", RectF(22 * S, 98 * S, 200 * S, 20 * S), 12, false, 0xA9A3A8, false);
  for (size_t i = 0; i < ed->gal.size(); i++) { RECT r = edIcono((int)i); bool s = ed->sel == (int)i, h = ed->hov == (int)i; float m = (s || h ? 0 : 3) * S; if (s || h) { rr(p, r.left - 2 * S, r.top - 2 * S, 56 * S, 56 * S, 15 * S); SolidBrush q(acento(s ? 120 : 40)); g.FillPath(&q, &p); } if (ed->gal[i].second) g.DrawImage(ed->gal[i].second, RectF(r.left + m, r.top + m, 52 * S - 2 * m, 52 * S - 2 * m)); }
  for (int i = 0; i < 2; i++) { RECT r = edBoton(i); bool h = ed->hov == 1000 + i; rr(p, (float)r.left, (float)r.top, 110 * S, 36 * S, 10 * S); SolidBrush q(i ? acento(h ? 255 : 220) : Color(255, h ? 58 : 46, h ? 56 : 45, h ? 64 : 52)); g.FillPath(&q, &p); txt(i ? L"Guardar" : L"Cancelar", RectF((float)r.left, (float)r.top, 110 * S, 35 * S), 13.5f, true, i ? 0x101418 : 0xE8E4E6, true); }
  Graphics o(dst); o.DrawImage(&b, 0, 0);
}
static void edAcaba(bool ok) { if (ok) { wchar_t t[200]; GetWindowTextW(ed->e, t, 200); std::wstring n = clean(t); std::wstring m; for (wchar_t q : n) if (q != L',' && q != L'=' && q != L'[' && q != L']') m += q; if (m.empty()) { MessageBeep(MB_ICONWARNING); return; } ed->nombre = m.substr(0, 40); if (ed->sel >= 0) ed->icono = ed->gal[ed->sel].first; } ed->ok = ok; ed->fin = true; }
static LRESULT CALLBACK edProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_PAINT: { PAINTSTRUCT ps; edPinta(BeginPaint(h, &ps)); EndPaint(h, &ps); return 0; }
    case WM_ERASEBKGND: return 1;
    case WM_CTLCOLOREDIT: { static HBRUSH b = CreateSolidBrush(RGB(38, 37, 43)); SetTextColor((HDC)w, RGB(255, 255, 255)); SetBkColor((HDC)w, RGB(38, 37, 43)); return (LRESULT)b; }
    case WM_MOUSEMOVE: { int k = edHit({GET_X_LPARAM(l), GET_Y_LPARAM(l)}); if (k != ed->hov) { ed->hov = k; InvalidateRect(h, nullptr, FALSE); } return 0; }
    case WM_LBUTTONDOWN: { int k = edHit({GET_X_LPARAM(l), GET_Y_LPARAM(l)}); if (k < 0) { ReleaseCapture(); SendMessageW(h, WM_NCLBUTTONDOWN, HTCAPTION, 0); } else if (k < 1000) { ed->sel = k; InvalidateRect(h, nullptr, FALSE); } else edAcaba(k == 1001); return 0; }
    case WM_CLOSE: edAcaba(false); return 0;
  }
  return DefWindowProcW(h, m, w, l);
}
static bool edita(HWND dueno, Editor& x) {
  ed = &x; static bool reg = false; if (!reg) { WNDCLASSW c{}; c.lpfnWndProc = edProc; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"LanzadorEditor"; c.hCursor = LoadCursorW(nullptr, (LPCWSTR)IDC_ARROW); c.style = CS_DROPSHADOW; RegisterClassW(&c); reg = true; }
  if (x.conIconos) { std::wstring b = root() + L"\\Iconos\\"; for (const wchar_t* q : {L"", L"galeria\\"}) for (auto& f : ls(b + q + L"*.ico")) { if (f == L"transparente.ico" || f == L"mas.ico" || !f.compare(0, 8, L"papelera")) continue; HICON ic = nullptr; UINT id = 0; PrivateExtractIconsW((b + q + f).c_str(), 0, 128, 128, &ic, &id, 1, 0); if (!_wcsicmp((std::wstring(q) + f).c_str(), x.icono.c_str())) x.sel = (int)x.gal.size(); x.gal.push_back({q + f, ic ? pintaIcono(fromIcon(ic, false)) : nullptr}); } }
  int fil = ((int)x.gal.size() + EN - 1) / EN, W0 = px(24 * 2 + EN * EC - 8), H0 = x.conIconos ? px(122 + 72) + fil * px(EC) : px(172); POINT c; GetCursorPos(&c); MONITORINFO mi{sizeof mi}; GetMonitorInfoW(MonitorFromPoint(c, MONITOR_DEFAULTTONEAREST), &mi);
  x.w = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"LanzadorEditor", x.titulo.c_str(), WS_POPUP | WS_CLIPCHILDREN, (mi.rcWork.left + mi.rcWork.right - W0) / 2, (mi.rcWork.top + mi.rcWork.bottom - H0) / 2, W0, H0, dueno, nullptr, GetModuleHandleW(nullptr), nullptr);
  int red = 2; DwmSetWindowAttribute(x.w, 33, &red, sizeof red);
  x.e = CreateWindowExW(0, L"EDIT", x.nombre.c_str(), WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, px(36), px(65), W0 - px(72), px(22), x.w, nullptr, GetModuleHandleW(nullptr), nullptr);
  HFONT f = CreateFontW(-px(15), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI"); SendMessageW(x.e, WM_SETFONT, (WPARAM)f, TRUE); SendMessageW(x.e, EM_LIMITTEXT, 40, 0); SendMessageW(x.e, EM_SETSEL, 0, -1);
  ShowWindow(x.w, SW_SHOW); SetForegroundWindow(x.w); SetFocus(x.e);
  MSG m; while (!x.fin) { if (latido && latido()) { if (!PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) continue; } else if (GetMessageW(&m, nullptr, 0, 0) <= 0) break; if (m.message == WM_KEYDOWN && (m.wParam == VK_RETURN || m.wParam == VK_ESCAPE)) { edAcaba(m.wParam == VK_RETURN); continue; } TranslateMessage(&m); DispatchMessageW(&m); }
  DestroyWindow(x.w); DeleteObject(f); for (auto& g : x.gal) delete g.second; x.gal.clear(); ed = nullptr; return x.ok;
}
