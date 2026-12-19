// ==== La ventana que se despliega. Hay UNA sola y va cambiando de contenido: nunca se pisan dos, por rapido que vayas. ====
static std::vector<UINT32> capaFondo, capaTodo, capaBase, capaVieja, capaChica; static bool anclado = true; static int anclaX = 0, anclaY = 0; static DWORD fuera = 0, cambia = 0; static HANDLE chg = INVALID_HANDLE_VALUE;
static bool recibe = false, vivo = false, fijo = false, visible = false, saliendo = false, sucio = false; static int lanza = -1, sentido = 0, deslizaDir = 0; static float lanzaT = 0, abierto = 0, alfa = 1, desliza = 1; static double vT = 0, ultDib = 0;
static struct { bool hay; std::wstring n; int x, y; UINT gen; } ped; static UINT gen = 0; static RECT zonaUtil;
static int perPage() { return cols * rows; }
static int pages() { return std::max(1, ((int)items.size() + perPage() - 1) / perPage()); }
static RECT tile(int slot) { int x = px(SH + PAD) + (slot % cols) * px(TW), y = px(SH + HEAD) + (slot / cols) * px(TH); return {x, y, x + px(TW), y + px(TH)}; }
static RECT folderBtn() { int r = W - px(SH + 14), t = px(SH + 11); return {r - px(30), t, r, t + px(30)}; }
static const int BTN = 10000;

// ---- Tarjetas: se preparan en segundo plano y se recuerdan, para que la ventana salga al momento
struct Tarea { int tipo; std::wstring clave, path, name, src; bool cub; int w, h, ic; }; struct Hecho { int tipo; std::wstring clave, name; Bitmap* b; bool plain; };
static CRITICAL_SECTION cerrojo; static HANDLE sem; static std::vector<Tarea> tareas; static std::map<std::wstring, std::pair<Bitmap*, bool>> cache; static std::set<std::wstring> encargo;
// Sacar el icono de un instalador grande tarda (el antivirus lo revisa). El dibujo se guarda en Iconos\memoria para que la proxima vez salga al instante.
static Bitmap* cartaRapida(const Tarea& t, bool& plain) {
  const wchar_t* e = wcsrchr(t.path.c_str(), L'.'); if (t.cub || (e && (!_wcsicmp(e, L".lnk") || !_wcsicmp(e, L".url")))) return card(t.path, t.name, t.cub, t.w, t.h, t.ic, plain);
  ULONGLONG k = 1469598103934665603ULL; for (wchar_t c : t.clave) k = (k ^ c) * 1099511628211ULL; wchar_t n[40]; swprintf(n, 40, L"%016llx.bin", k); std::wstring d = root() + L"\\Iconos\\memoria", f = d + L"\\" + n; std::vector<UINT32> v((size_t)t.w * t.h); DWORD tam = (DWORD)v.size() * 4, w = 0; Rect q(0, 0, t.w, t.h); BitmapData b;
  HANDLE h = CreateFileW(f.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); if (h != INVALID_HANDLE_VALUE) { BOOL ok = GetFileSize(h, nullptr) == tam && ReadFile(h, v.data(), tam, &w, nullptr) && w == tam; CloseHandle(h); if (ok) { Bitmap* o = new Bitmap(t.w, t.h, PixelFormat32bppPARGB); if (o->LockBits(&q, ImageLockModeWrite, PixelFormat32bppPARGB, &b) == Ok) { for (int y = 0; y < t.h; y++) memcpy((BYTE*)b.Scan0 + y * b.Stride, &v[(size_t)y * t.w], t.w * 4); o->UnlockBits(&b); return o; } delete o; } }
  DWORD t0 = GetTickCount(); Bitmap* o = card(t.path, t.name, t.cub, t.w, t.h, t.ic, plain); if (!o || GetTickCount() - t0 < 25) return o;
  if (o->LockBits(&q, ImageLockModeRead, PixelFormat32bppPARGB, &b) == Ok) { for (int y = 0; y < t.h; y++) memcpy(&v[(size_t)y * t.w], (BYTE*)b.Scan0 + y * b.Stride, t.w * 4); o->UnlockBits(&b); CreateDirectoryW(d.c_str(), nullptr); h = CreateFileW(f.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); if (h != INVALID_HANDLE_VALUE) { WriteFile(h, v.data(), tam, &w, nullptr); CloseHandle(h); } } return o;
}
static void podaMemoria() {            // que esa carpeta no crezca sin fin (unos 20 MB como mucho)
  std::wstring d = root() + L"\\Iconos\\memoria\\"; std::vector<std::wstring> v; WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((d + L"*.bin").c_str(), &f); if (h == INVALID_HANDLE_VALUE) return; do v.push_back(f.cFileName); while (FindNextFileW(h, &f)); FindClose(h); if (v.size() > 300) for (auto& n : v) DeleteFileW((d + n).c_str());
}
static DWORD WINAPI obrero(LPVOID) {
  OleInitialize(nullptr);
  for (;;) { WaitForSingleObject(sem, INFINITE); Tarea t; EnterCriticalSection(&cerrojo); if (tareas.empty()) { LeaveCriticalSection(&cerrojo); continue; } t = tareas.back(); tareas.pop_back(); LeaveCriticalSection(&cerrojo);
    Hecho* r = new Hecho{t.tipo, t.clave, t.name, nullptr, false}; if (t.tipo == 0) r->b = cartaRapida(t, r->plain); else if (t.tipo == 1) r->plain = download(t.src, t.name) == 0; else r->plain = addNew(t.path); PostMessageW(wnd, WM_APP + 7, 0, (LPARAM)r); }
}
static void encarga(const Tarea& t) { EnterCriticalSection(&cerrojo); if (t.tipo) tareas.insert(tareas.begin(), t); else tareas.push_back(t); LeaveCriticalSection(&cerrojo); ReleaseSemaphore(sem, 1, nullptr); }
static std::wstring clave(const Item& i, bool cub) { return i.path + L"|" + std::to_wstring(i.t) + L"|" + std::to_wstring(px(CW)) + (cub ? L"c" : L"") + (i.carp ? L"|" + std::to_wstring(colorCarpetas) : L""); }
static void pideCarta(Item& i, bool cub) { std::wstring k = clave(i, cub); auto c = cache.find(k); if (c != cache.end()) { i.icon = c->second.first; i.plain = c->second.second; return; } if (encargo.insert(k).second) encarga({0, k, i.path, i.name, L"", cub, px(CW), px(CH), px(ICON)}); }
static void reparte() { int a = page * perPage(), b = std::min((int)items.size(), a + perPage() * 2); for (int k = b - 1; k >= a; k--) if (!items[k].icon) pideCarta(items[k], covers); }
static void medidas(bool cub, size_t n) { if (cub) { bool m = n > 12; CW = m ? 150 : 168; CH = m ? 225 : 252; TW = m ? 166 : 184; TH = m ? 266 : 294; ICON = 100; } else { CW = CH = 132; TW = 148; TH = 186; ICON = 84; } }
static void bajaPortada(const Item& it) { std::wstring s = fuente(it); if (!s.empty()) encarga({1, clave(it, true), it.path, it.name, s, true, 0, 0, 0}); }
static bool recoge(Hecho* r) {            // devuelve si hay que repintar
  bool q = false;
  if (r->tipo == 0) { encargo.erase(r->clave); cache[r->clave] = {r->b, r->plain}; for (Item& i : items) if (!i.icon && clave(i, covers) == r->clave) { i.icon = r->b; i.plain = r->plain; if (visible && abierto >= 1) i.ap = 0; q = true; if (r->plain && covers) bajaPortada(i); } }
  else if (r->tipo == 1 && r->plain) { auto c = cache.find(r->clave); Bitmap* viejo = c != cache.end() ? c->second.first : nullptr; if (c != cache.end()) cache.erase(c); for (Item& i : items) if (i.icon && i.icon == viejo) { i.icon = nullptr; pideCarta(i, covers); q = true; } delete viejo; }
  else if (r->tipo == 2 && r->plain) cambia = GetTickCount() | 1;
  delete r; return q;
}

// Contorno del panel, con la flechita que senala a su icono del dock, como en Mac
static float flechaX() { return (float)std::max(px(SH + 46), std::min(W - px(SH + 46), anclaX - X)); }
static void ruta(GraphicsPath& p, float x, float y, float w, float h, float r, float ax) {
  float d = r * 2, al = 11 * S; p.Reset(); p.AddArc(x, y, d, d, 180, 90);
  p.AddLine(x + r, y, ax - 19 * S, y); p.AddBezier(ax - 19 * S, y, ax - 10 * S, y, ax - 6 * S, y - al, ax, y - al); p.AddBezier(ax, y - al, ax + 6 * S, y - al, ax + 10 * S, y, ax + 19 * S, y);
  p.AddArc(x + w - d, y, d, d, 270, 90); p.AddArc(x + w - d, y + h - d, d, d, 0, 90); p.AddArc(x, y + h - d, d, d, 90, 90); p.CloseFigure();
}
static void tarjeta(Graphics& g, int i, int k, float z, float esc, float al, bool conIcono) {
  RECT t = tile(i); float x = (float)t.left, tw = (float)(t.right - t.left), cw0 = (float)px(CW), ch0 = (float)px(CH), cw = cw0 * esc, ch = ch0 * esc, cx = x + (int)((tw - cw0) / 2) + (cw0 - cw) / 2, cy = t.top + px(6) + (ch0 - ch) / 2 - 3 * S * z, rad = 14 * S * esc; GraphicsPath p;
  if (z > .01f) { for (int q = 7; q > 0; q--) { float e = q * 2.2f * S; rr(p, cx - e, cy - e + 5 * S, cw + 2 * e, ch + 2 * e, rad + e); SolidBrush sh(Color((BYTE)(13 * std::min(1.f, z) * al), 0, 0, 0)); g.FillPath(&sh, &p); } for (int q = 4; q > 0; q--) { rr(p, cx - q * S, cy - q * S, cw + 2 * q * S, ch + 2 * q * S, rad + q * S); SolidBrush gl(acento((int)(26 * std::min(1.f, z) * al))); g.FillPath(&gl, &p); } }
  rr(p, cx, cy, cw, ch, rad); Bitmap* im = conIcono ? items[k].icon : nullptr;
  if (!im) { SolidBrush v(Color((BYTE)(16 * al), 255, 255, 255)); g.FillPath(&v, &p); }
  else if (al > .99f) { TextureBrush tb(im, WrapModeClamp); tb.TranslateTransform(cx, cy); tb.ScaleTransform(esc, esc); g.FillPath(&tb, &p); }
  else { Bitmap cop(px(CW), px(CH), PixelFormat32bppPARGB); { Graphics q(&cop); hq(q); GraphicsPath r; rr(r, 0, 0, cw0, ch0, 14 * S); TextureBrush tb(im, WrapModeClamp); q.FillPath(&tb, &r); } ImageAttributes at; ColorMatrix m = {{{1, 0, 0, 0, 0}, {0, 1, 0, 0, 0}, {0, 0, 1, 0, 0}, {0, 0, 0, al, 0}, {0, 0, 0, 0, 1}}}; at.SetColorMatrix(&m); g.DrawImage(&cop, RectF(cx, cy, cw, ch), 0, 0, cw0, ch0, UnitPixel, &at); }
  if (z > .01f) { Pen bd(acento((int)(255 * std::min(1.f, z) * al)), 2 * S); g.DrawPath(&bd, &p); } else { Pen bd(Color((BYTE)(38 * al), 255, 255, 255), S); g.DrawPath(&bd, &p); }
  UINT32 c = 0xD6 + (UINT32)(41 * std::min(1.f, z)), c2 = 0xCD + (UINT32)(50 * std::min(1.f, z)); if (al > .99f) text(items[k].name, RectF(x + 2 * S, t.top + px(6) + ch0 + 8 * S, tw - 4 * S, t.bottom - t.top - ch0 - 14 * S), 1, c << 16 | c2 << 8 | c2);
}
// Lo que se mueve (tarjeta bajo el raton, la que se abre, la recien llegada) se pinta encima de la base, que no se repite
static void encima() {
  Bitmap surf(W, H, W * 4, PixelFormat32bppPARGB, (BYTE*)bits); Graphics g(&surf); hq(g); g.SetInterpolationMode(InterpolationModeHighQualityBilinear);
  if (recibe) { GraphicsPath p; float q = SH * S; ruta(p, q, q, W - 2 * q, H - 2 * q, radio(24) * S, flechaX()); Pen a(acento(60), 7 * S), b(acento(255), 2 * S); g.DrawPath(&a, &p); g.DrawPath(&b, &p); }
  for (int i = 0; i < perPage(); i++) { int k = page * perPage() + i; if (k >= (int)items.size()) break; if (k == lanza) continue; Item& it = items[k]; if (it.icon && it.ap < 1) tarjeta(g, i, k, 0, 1, it.ap, true); if (it.z > .004f) tarjeta(g, i, k, it.z, 1 + .065f * it.z, 1, true); }
  if (lanza >= 0) tarjeta(g, lanza - page * perPage(), lanza, 1 - lanzaT, 1.065f + .55f * lanzaT, std::max(.01f, .98f - lanzaT), true);
  g.Flush(FlushIntentionSync); flushText();
}
static void draw() {
  sucio = false; ultDib = ahora(); Bitmap surf(W, H, W * 4, PixelFormat32bppPARGB, (BYTE*)bits); Graphics g(&surf); hq(g); g.Clear(Color(0, 0, 0, 0)); float s = SH * S, w = W - 2 * s, h = H - 2 * s, R = radio(24) * S; GraphicsPath p;
  if (!capaFondo.empty()) { g.Flush(FlushIntentionSync); memcpy(bits, capaFondo.data(), capaFondo.size() * 4); } else {
    for (int i = 12; i > 0; i--) { float e = i * 2.1f * S; rr(p, s - e, s - e + 5 * S, w + 2 * e, h + 2 * e, R + e); SolidBrush b(Color(7, 0, 0, 0)); g.FillPath(&b, &p); }
    g.Flush(FlushIntentionSync); int corte = std::max(0, anclaY - Y); if (corte < H) memset(bits, 0, (size_t)W * corte * 4);      // la sombra no pisa el dock: ni lo ensucia ni le roba el raton
    ruta(p, s, s, w, h, R, flechaX()); LinearGradientBrush bg(PointF(0, s - 12 * S), PointF(0, s + h), co(mezclaC(colorDe(C_VENTANAS), 0xFFFFFF, .035f), est.v[V_VENTANAS] / 100.f), co(mezclaC(colorDe(C_VENTANAS), 0, .3f), est.v[V_VENTANAS] / 100.f)); g.FillPath(&bg, &p);
    LinearGradientBrush bo(PointF(0, s - 13 * S), PointF(0, s + h + 1), acento(130), acento(34)); Pen pe(&bo, 1.2f * S); g.DrawPath(&pe, &p); g.Flush(FlushIntentionSync); capaFondo.assign((UINT32*)bits, (UINT32*)bits + (size_t)W * H); }
  text(title, RectF(s + (PAD + 8) * S, s + 4 * S, w - 80 * S, (HEAD - 2) * S), 0, 0xF6F1F1);
  RECT b = folderBtn(); float bx = (float)b.left, by = (float)b.top, bw = (float)(b.right - b.left); if (hover == BTN) { rr(p, bx, by, bw, bw, 9 * S); SolidBrush hb(acento(38)); g.FillPath(&hb, &p); }
  Pen ic(hover == BTN ? acento(255) : Color(255, 140, 130, 133), 1.5f * S); ic.SetLineJoin(LineJoinRound); PointF fp[] = {{bx + 8 * S, by + 21 * S}, {bx + 8 * S, by + 9.5f * S}, {bx + 13 * S, by + 9.5f * S}, {bx + 15 * S, by + 12 * S}, {bx + 22 * S, by + 12 * S}, {bx + 22 * S, by + 21 * S}}; g.DrawPolygon(&ic, fp, 6);
  for (int i = 0; i < perPage(); i++) { int k = page * perPage() + i; if (k >= (int)items.size()) break; tarjeta(g, i, k, 0, 1, 1, items[k].ap >= 1); }
  if (items.empty()) { text(L"Todavía no hay nada", RectF(s, s + h / 2 - 8 * S, w, 24 * S), 1, 0xC9BFC1); text(L"Arrastra aquí un archivo, un programa o un enlace", RectF(s + 14 * S, s + h / 2 + 16 * S, w - 28 * S, 22 * S), 3, 0x8F8587); }
  if (pages() > 12) text(std::to_wstring(page + 1) + L" de " + std::to_wstring(pages()) + L"   ·   gira la rueda para ver más", RectF(s, s + h - 25 * S, w, 20 * S), 3, 0x9A9094);
  else if (pages() > 1) { float n = (float)pages(), st = 13 * S, x = W / 2.f - (n - 1) * st / 2; for (int i = 0; i < pages(); i++) { SolidBrush d(i == page ? acento(255) : Color(255, 80, 72, 75)); g.FillEllipse(&d, x + i * st - 3 * S, s + h - 17 * S, 6 * S, 6 * S); } }
  g.Flush(FlushIntentionSync); flushText(); capaBase.assign((UINT32*)bits, (UINT32*)bits + (size_t)W * H); encima();
}
static void present(float k) { POINT src{0, 0}, dst{X, Y}; SIZE sz{W, H}; BLENDFUNCTION bf{AC_SRC_OVER, 0, (BYTE)(255 * lim(k)), AC_SRC_ALPHA}; GdiFlush(); UpdateLayeredWindow(wnd, nullptr, &dst, &sz, mem, &src, 0, &bf, ULW_ALPHA); }

// ---- Efecto genio, como en Mac: sale del icono por un embudo y vuelve a el. Va y viene por el mismo camino, asi que puede darse la vuelta a medias.
static HDC aDC; static UINT32* aBits; static int E; static const float ABRE = 400, CIERRA = 330;
static void preparaGenio() {
  capaTodo.assign((UINT32*)bits, (UINT32*)bits + (size_t)W * H);
  if (!aDC) { E = std::max(0, Y - (anclaY - px(64))); BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), W, -(H + E), 1, 32, BI_RGB}; aDC = CreateCompatibleDC(nullptr); void* q = nullptr; SelectObject(aDC, CreateDIBSection(aDC, &bi, DIB_RGB_COLORS, &q, nullptr, 0)); aBits = (UINT32*)q; }
  int w = W / 4; capaChica.assign((size_t)w * H, 0);                          // copia estrecha: la punta del embudo sale limpia, sin dientes
  for (int y = 0; y < H; y++) { const UINT32* f = &capaTodo[(size_t)y * W]; for (int x = 0; x < w; x++, f += 4) { UINT32 a = 0, b = 0; for (int i = 0; i < 4; i++) { a += f[i] & 0xFF00FF; b += (f[i] >> 8) & 0xFF00FF; } capaChica[(size_t)y * w + x] = ((a >> 2) & 0xFF00FF) | (((b >> 2) & 0xFF00FF) << 8); } }
}
static void cuadro() {
  float q = std::pow(1 - abierto, 1.75f), dobla = ese(q / .5f), sube = ese((q - .12f) / .88f); int T = H + E, w4 = W / 4; GdiFlush(); memset(aBits, 0, (size_t)W * T * 4); float ic = flechaX(), med = 21 * S;      // q: 0 abierta, 1 dentro del icono
  for (int d = 0; d < T; d++) {
    int sy = d - E + (int)(sube * T); if (sy < 0) continue; if (sy >= H) break;
    float c = ese((float)d / T), l = (ic - med) * (1 - c) * dobla, r = W + (ic + med - W) * (1 - c) * dobla; if (r - l < 2) continue;
    int x0 = std::max(0, (int)l), x1 = std::min(W, (int)(r + .999f)); float k = W / (r - l); bool fino = k > 2.2f; const UINT32* f = fino ? &capaChica[(size_t)sy * w4] : &capaTodo[(size_t)sy * W]; UINT32* o = aBits + (size_t)d * W;
    if (dobla < .001f) { memcpy(o, f, W * 4); continue; }
    float esc = fino ? k / 4 : k; int paso = (int)(esc * 65536), u = (int)((x0 + .5f - l) * esc * 65536) - 32768, tope = (fino ? w4 : W) - 2;
    for (int x = x0; x < x1; x++, u += paso) { int i = u >> 16; if (i < 0 || i > tope) continue; UINT32 a = f[i], b = f[i + 1], t = (u >> 8) & 255; if (!(a | b)) continue;
      o[x] = ((((a & 0xFF00FF) * (256 - t) + (b & 0xFF00FF) * t) >> 8) & 0xFF00FF) | ((((a >> 8) & 0xFF00FF) * (256 - t) + ((b >> 8) & 0xFF00FF) * t) & 0xFF00FF00); }
  }
  POINT src{0, 0}, dst{X, Y - E}; SIZE sz{W, T}; BLENDFUNCTION bf{AC_SRC_OVER, 0, (BYTE)(255 * lim((1 - q) / .12f) * alfa), AC_SRC_ALPHA}; UpdateLayeredWindow(wnd, nullptr, &dst, &sz, aDC, &src, 0, &bf, ULW_ALPHA);
}
static void transparente(bool t) { LONG e = GetWindowLongW(wnd, GWL_EXSTYLE), q = t ? e | WS_EX_TRANSPARENT : e & ~WS_EX_TRANSPARENT; if (q != e) SetWindowLongW(wnd, GWL_EXSTYLE, q); }      // mientras se mueve, el raton la atraviesa y el dock no se entera
static void avisa() { if (HWND b = FindWindowW(BAR, nullptr)) PostMessageW(b, WM_APP + 6, gen, 0); }
static void sigue() { if (!vivo && visible) { vivo = true; } }

// ---- Contenido y tamano
static void compone() {
  medidas(covers, items.size()); int n = std::max(1, (int)items.size()), ancho = (zonaUtil.right - zonaUtil.left - px(2 * PAD + 24)) / px(TW), cabe = std::max(1, ((int)zonaUtil.bottom - anclaY - px(HEAD + 52)) / px(TH)); cols = n <= 4 ? std::max(n, 2) : n <= 8 ? 4 : n <= 10 ? 5 : 6;
  if (!covers) cabe = std::min(cabe, 4); while (covers && (n + cols - 1) / cols > cabe && cols < std::min(ancho, 9)) cols++; rows = std::min(cabe, (n + cols - 1) / cols); page = std::min(page, pages() - 1);
  W = px(2 * SH + 2 * PAD) + cols * px(TW); H = px(2 * SH + HEAD + (pages() > 1 ? 28 : 8)) + rows * px(TH); if (items.empty()) W = px(2 * SH + 360);
  const RECT& a = zonaUtil; int sh = px(SH); X = std::max((int)a.left - sh + px(12), std::min(anclaX - W / 2, (int)a.right - W + sh - px(12))); Y = anclaY + px(12) - sh;
  static HBITMAP viejo = nullptr; BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), W, -H, 1, 32, BI_RGB}; if (!mem) mem = CreateCompatibleDC(nullptr); dib = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, &bits, nullptr, 0); SelectObject(mem, dib); if (viejo) DeleteObject(viejo); viejo = dib;
  capaFondo.clear(); if (aDC) { HGDIOBJ b = GetCurrentObject(aDC, OBJ_BITMAP); DeleteDC(aDC); DeleteObject(b); aDC = nullptr; } hover = -1; desliza = 1;
}
static void vigila(bool si) { if (chg != INVALID_HANDLE_VALUE) FindCloseChangeNotification(chg); chg = si ? FindFirstChangeNotificationW(dir.c_str(), FALSE, FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME) : INVALID_HANDLE_VALUE; cambia = 0; }
static void espera(DWORD ms) { DWORD t = GetTickCount(); for (;;) { bool falta = false; for (int k = page * perPage(); k < std::min((int)items.size(), (page + 1) * perPage()); k++) falta |= !items[k].icon; if (!falta || GetTickCount() - t > ms) return; MSG m; while (PeekMessageW(&m, wnd, WM_APP + 7, WM_APP + 7, PM_REMOVE)) recoge((Hecho*)m.lParam); Sleep(1); } }
static void recarga() {
  if (!visible) return; std::vector<Item> antes = items; items = carga(dir, title); bool igual = antes.size() == items.size(); for (size_t i = 0; igual && i < items.size(); i++) igual = antes[i].path == items[i].path && antes[i].t == items[i].t && antes[i].icon;
  if (igual) { items = antes; return; } int h0 = hover; compone(); for (Item& i : items) if (std::none_of(antes.begin(), antes.end(), [&](const Item& a) { return a.path == i.path; })) i.z = 2.4f; reparte(); espera(120); hover = h0 < (int)items.size() || h0 == BTN ? h0 : -1; draw(); if (abierto < 1) preparaGenio(); else present(alfa); sigue();      // lo nuevo entra con un pequeno salto
}
static void muestra() {
  ped.hay = false; gen = ped.gen; title = ped.n; dir = rutaDe(title); anclaX = ped.x; anclaY = ped.y; covers = title == lee(L"dock", L"caratulas", L"Juegos"); page = 0; hover = -1; recibe = tracking = false; fuera = 0; lanza = -1; KillTimer(wnd, 9);
  MONITORINFO mi{sizeof mi}; GetMonitorInfoW(MonitorFromPoint({anclaX, anclaY}, MONITOR_DEFAULTTONEAREST), &mi); zonaUtil = mi.rcWork; CreateDirectoryW(dir.c_str(), nullptr); items = carga(dir, title); compone(); reparte(); espera(170); draw(); preparaGenio();
  abierto = 0; alfa = 1; sentido = 1; saliendo = false; visible = true; transparente(true); cuadro(); SetWindowPos(wnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW); SetTimer(wnd, 3, 30, nullptr); vigila(true); vT = ahora(); if (covers) encarga({2, L"", dir, L"", L"", true, 0, 0, 0});
}
static void esconde() {
  visible = vivo = saliendo = sucio = recibe = false; sentido = 0; abierto = 0; lanza = -1; alfa = 1; ShowWindow(wnd, SW_HIDE); KillTimer(wnd, 3); vigila(false); avisa(); if (ped.hay) return muestra();
  if (cache.size() > 320) { items.clear(); for (auto& c : cache) delete c.second.first; cache.clear(); } SetTimer(wnd, 9, 90000, nullptr); SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
}
static void pedir() {            // lo que manda el dock: "ensena esta seccion"
  if (!visible) return muestra(); if (ped.n == title) { ped.hay = false; gen = ped.gen; saliendo = false; if (sentido < 0) sentido = 1; vT = ahora(); return; } saliendo = true; vT = ahora();
}
static void cerrar() { ped.hay = false; if (!visible || fijo) return; if (!saliendo && sentido >= 0) { if (abierto >= 1) { preparaGenio(); transparente(true); vT = ahora(); } sentido = -1; } avisa(); }
static bool activo() { return visible && (sentido || saliendo || alfa < 1 || vivo || sucio || desliza < 1); }
static void paso() {
  double t = ahora(); float dt = (float)std::max(0., std::min(34., t - vT)); vT = t;
  alfa = lim(alfa + (saliendo ? -dt / 95 : dt / 95)); if (saliendo && alfa <= 0) { if (ped.hay) muestra(); else esconde(); return; }
  if (sentido) { abierto = lim(abierto + sentido * dt / (sentido > 0 ? ABRE : CIERRA)); if (abierto >= 1 && sentido > 0) { sentido = 0; transparente(false); sucio = true; } else if (abierto <= 0 && sentido < 0) return esconde(); }
  if (abierto < 1) { if (sucio && sentido > 0 && !saliendo && t - ultDib > 110) { draw(); preparaGenio(); } return cuadro(); }
  if (sucio) draw(); bool mas = false; float k = 1 - std::exp(-dt / 48);
  for (int i = 0; i < (int)items.size(); i++) { Item& it = items[i]; float q = i == hover ? 1.f : 0.f; if (it.z != q) { it.z += (q - it.z) * k; if (std::fabs(q - it.z) > .005f) mas = true; else it.z = q; } if (it.icon && it.ap < 1) { it.ap = lim(it.ap + dt / 160); if (it.ap >= 1) sucio = true; mas = true; } }
  GdiFlush(); memcpy(bits, capaBase.data(), capaBase.size() * 4);
  if (desliza < 1) { desliza = lim(desliza + dt / 260); int a = px(SH + 5), b = W - px(SH + 5), y0 = px(SH + HEAD - 4), y1 = H - px(SH + 28), n = (int)(suave(desliza) * (b - a)); UINT32* o = (UINT32*)bits; if (capaVieja.size() == capaBase.size()) for (int y = y0; y < y1; y++) { UINT32* d = o + (size_t)y * W; const UINT32 *v = &capaVieja[(size_t)y * W], *w = &capaBase[(size_t)y * W]; if (deslizaDir > 0) { memcpy(d + a, v + a + n, (b - a - n) * 4); memcpy(d + b - n, w + a, n * 4); } else { memcpy(d + a + n, v + a, (b - a - n) * 4); memcpy(d + a, w + b - n, n * 4); } } }
  else encima();
  present(alfa); if (!mas) vivo = false;
}
static void preparaTodo() {            // al acercar el raton al dock se van preparando todas las secciones
  for (auto& n : trozos(lee(L"dock", L"carpetas", L""))) { std::wstring d = rutaDe(n); bool cub = n == lee(L"dock", L"caratulas", L"Juegos"); std::vector<Item> v = carga(d, n); medidas(cub, v.size()); for (int i = std::min(24, (int)v.size()) - 1; i >= 0; i--) pideCarta(v[i], cub); } if (visible) medidas(covers, items.size());
}

// ---- Abrir, sacar y meter cosas
static DWORD WINAPI lanzador(LPVOID q) { std::wstring* p = (std::wstring*)q; OleInitialize(nullptr); std::wstring d = padre(*p); SHELLEXECUTEINFOW e{}; e.cbSize = sizeof e; e.fMask = SEE_MASK_NOASYNC; e.lpFile = p->c_str(); e.lpDirectory = d.c_str(); e.nShow = SW_SHOWNORMAL; ShellExecuteExW(&e); delete p; OleUninitialize(); return 0; }
static void run(const std::wstring& p, int k = -1) {
  AllowSetForegroundWindow(ASFW_ANY); std::wstring c = p; if (HANDLE h = CreateThread(nullptr, 0, lanzador, new std::wstring(c), 0, nullptr)) CloseHandle(h);
  if (k >= 0 && k < (int)items.size()) { double t = ahora(); lanza = k; for (float q = 0; q < 1;) { q = lim((float)(ahora() - t) / 200); lanzaT = suave(q * .8f); GdiFlush(); memcpy(bits, capaBase.data(), capaBase.size() * 4); encima(); present(1 - q * q); if (FAILED(DwmFlush())) Sleep(8); } }      // la tarjeta crece y se deshace, como al abrir una app en Mac
  ped.hay = false; esconde();
}
static int hit(int x, int y) { POINT p{x, y}; RECT b = folderBtn(); if (PtInRect(&b, p)) return BTN; for (int i = 0; i < perPage(); i++) { int k = page * perPage() + i; if (k >= (int)items.size()) break; RECT t = tile(i); if (PtInRect(&t, p)) return k; } return -1; }
static void setHover(int k) { if (k == hover) return; if (k == BTN || hover == BTN) sucio = true; hover = k; if (!activo()) vT = ahora(); sigue(); }
static void pagina(int p) { p = std::max(0, std::min(pages() - 1, p)); if (p == page || abierto < 1) return; deslizaDir = p > page ? 1 : -1; capaVieja = capaBase; page = p; hover = -1; for (Item& i : items) i.z = 0; reparte(); espera(90); draw(); desliza = 0; vT = ahora(); }
static std::wstring encimaVent(POINT, bool f) { bool q = !f && visible; fuera = 0; if (q != recibe) { recibe = q; vT = ahora(); sigue(); } return visible ? title : L""; }
static bool sueltaVent(POINT, IDataObject* d) { if (!mete(dir, d)) return false; PostMessageW(wnd, WM_APP + 2, 0, 0); return true; }
static void arrastra(int k) {
  IShellItem* it = nullptr; IDataObject* d = nullptr; if (FAILED(SHCreateItemFromParsingName(items[k].path.c_str(), nullptr, IID_PPV_ARGS(&it)))) return;
  if (SUCCEEDED(it->BindToHandler(nullptr, BHID_DataObject, IID_PPV_ARGS(&d)))) { DWORD e = 0; fijo = true; hover = -1; SetTimer(wnd, 1, 10, nullptr); SHDoDragDrop(wnd, d, nullptr, DROPEFFECT_COPY | DROPEFFECT_MOVE | DROPEFFECT_LINK, &e); KillTimer(wnd, 1); fijo = false; fuera = 0; d->Release(); recarga(); } it->Release();
}
static void alEscritorio(const std::wstring& p) {
  std::wstring esc = conocida(FOLDERID_Desktop), d = !_wcsicmp(ext(p).c_str(), L".lnk") ? destinoDe(p) : L"";
  if (dentroDe(d, aparcamiento()) && exists(d)) { if (mueveA(d, libre(esc, sinExt(d), esCarpeta(d) ? L"" : ext(d)))) DeleteFileW(p.c_str()); } else mueveA(p, libre(esc, sinExt(p), esCarpeta(p) ? L"" : ext(p)));
}
static void olvidaCarta(const Item& i) { auto c = cache.find(clave(i, covers)); if (c == cache.end()) return; Bitmap* b = c->second.first; cache.erase(c); for (Item& x : items) if (x.icon == b) x.icon = nullptr; delete b; }
static void eligePortada(const Item& it) {
  wchar_t f[MAX_PATH] = L""; OPENFILENAMEW o{}; o.lStructSize = sizeof o; o.hwndOwner = wnd; o.lpstrFilter = L"Imágenes\0*.jpg;*.jpeg;*.png;*.bmp\0"; o.lpstrFile = f; o.nMaxFile = MAX_PATH; o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR; o.lpstrTitle = L"Elige una carátula (mejor vertical)";
  if (!GetOpenFileNameW(&o)) return; if (Bitmap* b = file(f)) { DeleteFileW((root() + L"\\Iconos\\Portadas\\" + it.name + L".png").c_str()); guardaPortada(b, it.name, true); olvidaCarta(it); }
}
static void menuItem(int k) {
  HMENU q = CreatePopupMenu(), t = CreatePopupMenu(); bool enl = enlazada(title); std::vector<std::wstring> otras; for (auto& n : trozos(lee(L"dock", L"carpetas", L""))) if (n != title) { otras.push_back(n); AppendMenuW(t, MF_STRING, 100 + otras.size(), n.c_str()); } std::wstring p; Item it{};
  if (k >= 0) { it = items[k]; p = it.path; AppendMenuW(q, MF_STRING, 1, L"Abrir"); AppendMenuW(q, MF_STRING, 2, L"Abrir dónde está"); AppendMenuW(q, MF_SEPARATOR, 0, nullptr); AppendMenuW(q, MF_STRING, 3, L"Cambiar nombre…"); if (covers) AppendMenuW(q, MF_STRING, 4, L"Cambiar carátula…"); AppendMenuW(q, MF_POPUP, (UINT_PTR)t, enl ? L"Añadir un acceso en" : L"Mover a"); AppendMenuW(q, MF_STRING, 5, enl ? L"Mover al escritorio" : L"Devolver al escritorio"); AppendMenuW(q, MF_STRING, 6, enl ? L"Borrar (a la Papelera)" : L"Quitar (a la Papelera)"); AppendMenuW(q, MF_SEPARATOR, 0, nullptr); }
  AppendMenuW(q, MF_STRING, 7, L"Abrir esta carpeta en el Explorador"); POINT c; GetCursorPos(&c); fijo = true; SetTimer(wnd, 1, 10, nullptr); SetForegroundWindow(wnd); int r = TrackPopupMenu(q, TPM_RETURNCMD | TPM_NONOTIFY, c.x, c.y, 0, wnd, nullptr); KillTimer(wnd, 1); DestroyMenu(q); if (k < 0) DestroyMenu(t);
  if (r == 1) { fijo = false; return run(p, k); } if (r == 7) { fijo = false; return run(dir); }
  if (r == 2) { std::wstring d = !_wcsicmp(ext(p).c_str(), L".lnk") ? destinoDe(p) : L""; if (d.empty() || !exists(d)) d = p; ShellExecuteW(nullptr, nullptr, L"explorer.exe", (L"/select,\"" + d + L"\"").c_str(), nullptr, SW_SHOWNORMAL); }
  if (r == 3) { Editor e; e.titulo = L"Cambiar nombre"; e.nombre = it.name; if (edita(wnd, e) && e.nombre != it.name) { std::wstring n = libre(dir, e.nombre, esCarpeta(p) ? L"" : ext(p)), b = root() + L"\\Iconos\\Portadas\\"; if (MoveFileW(p.c_str(), n.c_str()) && covers) for (const wchar_t* x : {L".jpg", L".png"}) MoveFileW((b + it.name + x).c_str(), (b + sinExt(n) + x).c_str()); } }
  if (r == 4) eligePortada(it); if (r == 5) alEscritorio(p); if (r == 6) aLaPapelera(wnd, {p}); if (r > 100) { std::wstring a = rutaDe(otras[r - 101]); if (enl || !dentroDe(a, root())) meteRuta(a, p); else mueveA(p, libre(a, sinExt(p), esCarpeta(p) ? L"" : ext(p))); }
  fijo = false; fuera = 0; if (r >= 3) recarga();
}
static int bajo = -1; static POINT bajoP;
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_TIMER:
      if (w == 1) { if (activo()) paso(); }
      else if (w == 3 && visible) {            // se cierra sola al alejar el raton de ella y del dock
        POINT c; GetCursorPos(&c); RECT r{X + px(SH - 14), anclaY - px(8), X + W - px(SH - 14), Y + H - px(SH - 14)}; HWND q = FindWindowW(BAR, nullptr); bool enDock = q && c.y >= 0 && c.y < anclaY && c.x >= (INT_PTR)GetPropW(q, L"izq") && c.x <= (INT_PTR)GetPropW(q, L"der"), pulsa = GetAsyncKeyState(VK_LBUTTON) < 0 || GetAsyncKeyState(VK_RBUTTON) < 0;
        if (recibe && !fijo && !pulsa) { recibe = false; sigue(); }
        if (fijo || recibe || enDock || PtInRect(&r, c) || (GetCapture() == h && pulsa)) fuera = 0; else if (!fuera) fuera = GetTickCount() | 1; else if (GetTickCount() - fuera > 240 && sentido >= 0 && !saliendo) cerrar();
        if (chg != INVALID_HANDLE_VALUE && WaitForSingleObject(chg, 0) == WAIT_OBJECT_0) { cambia = GetTickCount() | 1; FindNextChangeNotification(chg); }
        if (cambia && GetTickCount() - cambia > 180 && abierto >= 1 && !fijo && !saliendo && !sentido && !recibe) { cambia = 0; recarga(); }
      } else if (w == 8) { KillTimer(h, 8); preparaTodo(); } else if (w == 9) { KillTimer(h, 9); if (!visible && !fijo) DestroyWindow(h); }
      return 0;
    case WM_APP + 10: { auto v = trozos(lee(L"dock", L"carpetas", L"")); UINT i = LOWORD(w); if (i >= v.size()) return 0; ped.hay = true; ped.n = v[i]; ped.x = GET_X_LPARAM(l); ped.y = GET_Y_LPARAM(l); ped.gen = HIWORD(w); MSG q; if (!PeekMessageW(&q, h, WM_APP + 10, WM_APP + 10, PM_NOREMOVE)) pedir(); return 0; }      // si ya hay otra peticion detras, solo cuenta la ultima
    case WM_APP + 1: cerrar(); return 0;
    case WM_APP + 11: cargaEstilo(); capaFondo.clear(); if (visible) sucio = true; return 0;      // han cambiado los colores
    case WM_APP + 2: if (abierto >= 1 && !fijo) recarga(); else cambia = GetTickCount() | 1; return 0;
    case WM_APP + 7: if (recoge((Hecho*)l) && visible) { if (!activo()) vT = ahora(); sucio = true; } return 0;
    case WM_APP + 9: KillTimer(h, 9); SetTimer(h, 8, 10, nullptr); SetTimer(h, 9, 90000, nullptr); return 0;
    case WM_MOUSEMOVE: { int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l); if (abierto < 1 || saliendo) return 0; if (!tracking) { TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); tracking = true; }
      if (bajo >= 0 && bajo < (int)items.size() && (std::abs(x - bajoP.x) > px(7) || std::abs(y - bajoP.y) > px(7))) { int k = bajo; bajo = -1; ReleaseCapture(); arrastra(k); return 0; } setHover(hit(x, y)); return 0; }
    case WM_MOUSELEAVE: tracking = false; setHover(-1); return 0;
    case WM_SETCURSOR: SetCursor(LoadCursorW(nullptr, hover >= 0 ? (LPCWSTR)IDC_HAND : (LPCWSTR)IDC_ARROW)); return TRUE;
    case WM_LBUTTONDOWN: if (abierto >= 1 && !saliendo) { bajoP = {GET_X_LPARAM(l), GET_Y_LPARAM(l)}; bajo = hit(bajoP.x, bajoP.y); SetCapture(h); } return 0;
    case WM_LBUTTONUP: { int b = bajo; bajo = -1; ReleaseCapture(); if (b < 0 || b != hit(GET_X_LPARAM(l), GET_Y_LPARAM(l))) return 0; if (b == BTN) run(dir); else if (b < (int)items.size()) run(items[b].path, b); return 0; }
    case WM_RBUTTONUP: { if (abierto < 1) return 0; int k = hit(GET_X_LPARAM(l), GET_Y_LPARAM(l)); menuItem(k == BTN ? -1 : k); return 0; }
    case WM_MOUSEWHEEL: pagina(page + (GET_WHEEL_DELTA_WPARAM(w) < 0 ? 1 : -1)); return 0;
    case WM_KEYDOWN: if (w == VK_ESCAPE) cerrar(); else if (w == VK_NEXT || w == VK_RIGHT) pagina(page + 1); else if (w == VK_PRIOR || w == VK_LEFT) pagina(page - 1); return 0;
    case WM_DESTROY: RevokeDragDrop(h); PostQuitMessage(0); return 0;
  }
  return DefWindowProcW(h, m, w, l);
}
static int ventana(HINSTANCE in) {
  OleInitialize(nullptr); GdiplusStartupInput gi; ULONG_PTR tok; GdiplusStartup(&tok, &gi, nullptr); menusOscuros();
  if (FindWindowW(CLS, nullptr)) return 0;
  InitializeCriticalSection(&cerrojo); sem = CreateSemaphoreW(nullptr, 0, 100000, nullptr); WNDCLASSW c{}; c.lpfnWndProc = proc; c.hInstance = in; c.lpszClassName = CLS; RegisterClassW(&c);
  wnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_TRANSPARENT, CLS, L"Dock", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, in, nullptr); S = GetDpiForWindow(wnd) / 96.f; initText(); SYSTEM_INFO si; GetSystemInfo(&si); for (int i = 0; i < std::max(2, std::min(8, (int)si.dwNumberOfProcessors - 1)); i++) if (HANDLE q = CreateThread(nullptr, 0, obrero, nullptr, 0, nullptr)) { SetThreadPriority(q, THREAD_PRIORITY_BELOW_NORMAL); CloseHandle(q); }
  podaMemoria(); RegisterDragDrop(wnd, new Destino(wnd, encimaVent, sueltaVent)); SetTimer(wnd, 8, 250, nullptr); SetTimer(wnd, 9, 90000, nullptr);
  for (MSG m;;) {
    if (activo()) { paso(); if (FAILED(DwmFlush())) Sleep(8); while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) return 0; TranslateMessage(&m); DispatchMessageW(&m); } }
    else { if (GetMessageW(&m, nullptr, 0, 0) <= 0) return 0; TranslateMessage(&m); DispatchMessageW(&m); }
  }
}
