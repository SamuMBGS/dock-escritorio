// ==== Las dos tarjetas que despliega el propio dock: la del reproductor y la de Apariencia ====
struct Lienzo { HDC mem = nullptr; HBITMAP dib = nullptr; void* bits = nullptr; int W = 0, H = 0, X = 0, Y = 0; float S = 1; IDWriteTextFormat** f = fmtB; };
struct Dentro { Lienzo& l; void gira() { std::swap(mem, l.mem); std::swap(dib, l.dib); std::swap(bits, l.bits); std::swap(W, l.W); std::swap(H, l.H); std::swap(X, l.X); std::swap(Y, l.Y); std::swap(S, l.S); std::swap(fmt, l.f); } Dentro(Lienzo& q) : l(q) { gira(); } ~Dentro() { gira(); } };
struct Zona { int id; RectF r; };
struct Tarjeta { HWND h = nullptr; Lienzo l; float ab = 0; bool abierta = false; int sobre = -1, coge = -1, ancla = 0; DWORD lejos = 0; std::vector<Zona> z; bool sucia = false; int ancho, alto; float quita = 0; };      // quita: lo que encoge por abajo
static Tarjeta tMus, tApa, tTie; static Tarjeta* const TODAS[3] = {&tMus, &tApa, &tTie}; static const int MG = 26; static float Sd = 1;            // MG: margen para la sombra
static void mueve(); static bool ultimoDentro = false;
static void creaTarjeta(Tarjeta& t, const wchar_t* cls, WNDPROC pr, int w, int h) {
  WNDCLASSW c{}; c.lpfnWndProc = pr; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = cls; RegisterClassW(&c); t.ancho = w; t.alto = h; t.h = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, cls, L"Dock", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, c.hInstance, nullptr);
  t.l.S = Sd; t.l.W = (int)((w + 2 * MG) * Sd); t.l.H = (int)((h + 2 * MG) * Sd); BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), t.l.W, -t.l.H, 1, 32, BI_RGB}; t.l.mem = CreateCompatibleDC(nullptr); t.l.dib = CreateDIBSection(t.l.mem, &bi, DIB_RGB_COLORS, &t.l.bits, nullptr, 0); SelectObject(t.l.mem, t.l.dib);
}
static void ponTarjeta(Tarjeta& t) {
  if (t.ab < .004f) { if (IsWindowVisible(t.h)) ShowWindow(t.h, SW_HIDE); return; } float k = suave(t.ab); POINT o{0, 0}, d{t.l.X, t.l.Y - (int)((1 - k) * 18 * Sd)}; SIZE s{t.l.W, t.l.H}; BLENDFUNCTION b{AC_SRC_OVER, 0, (BYTE)(255 * lim(t.ab * 1.4f)), AC_SRC_ALPHA};
  GdiFlush(); UpdateLayeredWindow(t.h, nullptr, &d, &s, t.l.mem, &o, 0, &b, ULW_ALPHA); if (!IsWindowVisible(t.h)) SetWindowPos(t.h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}
static void fondoTarjeta(Graphics& g, int borde, float quita = 0) {            // dentro del lienzo de la tarjeta
  GdiFlush(); memset(bits, 0, (size_t)W * H * 4); hq(g); GraphicsPath p; float m = MG * S, w = W - 2 * m, h = H - 2 * m - quita * S, r = radio(24) * S;
  for (int i = 10; i > 0; i--) { float e = i * 2.1f * S; rr(p, m - e, m - e + 4 * S, w + 2 * e, h + 2 * e, r + e); SolidBrush b(Color(8, 0, 0, 0)); g.FillPath(&b, &p); }
  g.Flush(FlushIntentionSync); GdiFlush(); memset(bits, 0, (size_t)W * (int)((MG - 3) * S) * 4);      // la sombra no pisa la barra: ni la ensucia ni le roba el raton
  rr(p, m, m, w, h, r); float a = est.v[V_VENTANAS] / 100.f; LinearGradientBrush b(PointF(0, m - 1), PointF(0, m + h + 1), co(mezclaC(colorDe(C_VENTANAS), 0xFFFFFF, .035f), a), co(mezclaC(colorDe(C_VENTANAS), 0, .3f), a)); g.SetCompositingMode(CompositingModeSourceOver); g.FillPath(&b, &p); Pen q(co(borde, .5f), 1.2f * S); g.DrawPath(&q, &p);
}
static int toca(Tarjeta& t, int x, int y) { for (auto& z : t.z) if (z.r.Contains((REAL)x, (REAL)y)) return z.id; return -1; }
static RectF zona(Tarjeta& t, int id) { for (auto& z : t.z) if (z.id == id) return z.r; return RectF(); }

// ---- Reproductor
static Suena mus; static Bitmap *arte = nullptr, *disco = nullptr; static int nArte = -1, colorDisco = ROJO; static int colorEf() { return est.t[T_DISCO] ? colorDisco : est.color; } static float ex = 0, gol = 0, golLento = 0, giro = 0; static float barr[17];
static const int PM = 232;      // lo que se estira la barra
static double posMus() { double p = (double)mus.pos; if (mus.va && mus.at > 0) p += (double)(reloj() - mus.at); return std::max(0., std::min((double)mus.dura, p)); }
static bool hayReproductor() { return est.t[T_MUSICA] && (mus.viva || mus.va); }      // mientras haya algo que controlar, o Spotifast abierto en la bandeja
static std::wstring tituloMus() { return mus.titulo.empty() ? (mus.app.empty() ? L"M\u00fasica" : mus.app) : mus.titulo; } static std::wstring artistaMus() { return mus.titulo.empty() ? L"Nada sonando" : mus.artista; }
static float enc = 0;      // 0 en pausa, 1 sonando: los efectos se apagan y se encienden suaves
static int colorVivo(Bitmap* b) {            // el color que mas manda en la caratula, un poco avivado
  Bitmap c(32, 32, PixelFormat32bppARGB); { Graphics g(&c); hq(g); g.DrawImage(b, 0, 0, 32, 32); } float pe[24] = {}, sh[24] = {}, ss[24] = {}, sv[24] = {}; for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) { Color q; c.GetPixel(x, y, &q); float h, s, v; aHsv(q.GetValue() & 0xFFFFFF, h, s, v); float w = s * s * v * v; int i = std::min(23, (int)(h * 24)); pe[i] += w; sh[i] += h * w; ss[i] += s * w; sv[i] += v * w; }
  int m = 0; for (int i = 1; i < 24; i++) if (pe[i] > pe[m]) m = i; if (pe[m] < 1) return 0xD8D8E0; return deHsv(sh[m] / pe[m], std::min(.85f, std::max(.5f, ss[m] / pe[m])), std::max(.88f, sv[m] / pe[m]));
}
static Bitmap* cuadrado(Bitmap* b, int l) {            // algunas caratulas llegan con margenes transparentes y el logo debajo
  float w = (float)b->GetWidth(), h = (float)b->GetHeight(), sx = 0, sy = 0, sw = std::min(w, h); Color c; b->GetPixel((INT)(5 * w / 300), (INT)(h / 2), &c); if (w == h && c.GetA() < 10) { sx = w * 33.5f / 300; sy = w / 300; sw = w * 233 / 300; } else { sx = (w - sw) / 2; sy = (h - sw) / 2; }
  Bitmap* o = new Bitmap(l, l, PixelFormat32bppPARGB); Graphics g(o); hq(g); ImageAttributes at; at.SetWrapMode(WrapModeTileFlipXY); g.DrawImage(b, RectF(0, 0, (REAL)l, (REAL)l), sx, sy, sw, sw, UnitPixel, &at); return o;
}
static int ladoDisco() { return est.t[T_NOMBRES] ? 56 : 42; }
static void notaMus(Graphics& g, float x, float y, float l, Color c) { float s = l / 24; SolidBrush b(c); Pen p(c, 2 * s); p.SetLineJoin(LineJoinRound); g.FillEllipse(&b, x - 7 * s, y + 3 * s, 6 * s, 5 * s); g.FillEllipse(&b, x + 2.5f * s, y + 1 * s, 6 * s, 5 * s); PointF q[4] = {{x - 2 * s, y + 5.5f * s}, {x - 2 * s, y - 6 * s}, {x + 7.5f * s, y - 8 * s}, {x + 7.5f * s, y + 3.5f * s}}; g.DrawLines(&p, q, 4); }
static void hazDisco() {            // se dibuja una vez; luego solo se gira
  delete disco; disco = nullptr; int l = px((float)ladoDisco()); l += l & 1; disco = new Bitmap(l + 2, l + 2, PixelFormat32bppPARGB); Graphics g(disco); hq(g); float c = l / 2.f + 1, r = l / 2.f; GraphicsPath p;
  if (!est.t[T_VINILO]) { rr(p, 1, 1, (REAL)l, (REAL)l, l * .22f); } else { SolidBrush n(Color(255, 12, 10, 11)); g.FillEllipse(&n, c - r, c - r, 2 * r, 2 * r); for (float q : {.95f, .88f, .81f, .74f}) { Pen s(Color(30, 255, 255, 255), .8f * S); g.DrawEllipse(&s, c - r * q, c - r * q, 2 * r * q, 2 * r * q); } Pen br(Color(60, 255, 255, 255), 1.4f * S); for (float a : {-62.f, 118.f}) g.DrawArc(&br, c - r * .84f, c - r * .84f, 2 * r * .84f, 2 * r * .84f, a, 24); p.AddEllipse(c - r * .66f, c - r * .66f, 2 * r * .66f, 2 * r * .66f); }
  float d = est.t[T_VINILO] ? 2 * r * .66f : (float)l, x = c - d / 2; if (!arte) { SolidBrush b(co(mezclaC(est.color, 0, .72f), 1)); g.FillPath(&b, &p); notaMus(g, c - .5f * S, c, l * .4f, co(est.color, 1)); return; } Bitmap* q = sized(arte->Clone(0, 0, arte->GetWidth(), arte->GetHeight(), PixelFormat32bppPARGB), (int)(d + 1.5f), (int)(d + 1.5f)); TextureBrush tb(q, WrapModeClamp); tb.TranslateTransform(x, x); g.FillPath(&tb, &p); delete q; if (est.t[T_VINILO]) { SolidBrush n(Color(255, 12, 10, 11)); g.FillEllipse(&n, c - r * .09f, c - r * .09f, r * .18f, r * .18f); }
}
static void nuevaCancion() {
  { EnterCriticalSection(&csMus); mus = suena_; LeaveCriticalSection(&csMus); }
  if (mus.narte != nArte) { nArte = mus.narte; delete arte; arte = nullptr; if (IStream* m = SHCreateMemStream((const BYTE*)mus.arte.data(), (UINT)mus.arte.size())) { Bitmap* b = Bitmap::FromStream(m); if (b && b->GetLastStatus() == Ok && b->GetWidth()) { arte = cuadrado(b, (int)(120 * Sd)); colorDisco = colorVivo(arte); } delete b; m->Release(); } hazDisco(); }
  tMus.sucia = true;
}
static std::wstring minutos(double t) { int s = (int)(t / 1e7); wchar_t b[16]; swprintf(b, 16, L"%d:%02d", s / 60, s % 60); return b; }
static void pintaMusica() {
  Tarjeta& t = tMus; t.sucia = false; Dentro d(t.l); Bitmap sf(W, H, W * 4, PixelFormat32bppPARGB, (BYTE*)bits); Graphics g(&sf); int cd = colorEf(); fondoTarjeta(g, cd); t.z.clear(); float m = MG * S; GraphicsPath p; auto R = [&](float x, float y, float w, float h) { return RectF(m + x * S, m + y * S, w * S, h * S); };
  RectF a = R(16, 16, 96, 96); t.z.push_back({SACA, a}); rr(p, a.X, a.Y, a.Width, a.Height, 14 * S); if (arte) { ImageAttributes at; at.SetWrapMode(WrapModeTileFlipXY); TextureBrush tb(arte, RectF(0, 0, (REAL)arte->GetWidth(), (REAL)arte->GetHeight())); tb.SetWrapMode(WrapModeTileFlipXY); tb.TranslateTransform(a.X, a.Y); float e = a.Width / arte->GetWidth(); tb.ScaleTransform(e, e); g.FillPath(&tb, &p); } else { SolidBrush b(co(mezclaC(est.color, 0, .78f), 1)); g.FillPath(&b, &p); notaMus(g, a.X + a.Width / 2, a.Y + a.Height / 2, 52 * S, co(est.color, 1)); } if (t.sobre == SACA) { Pen q(co(cd, .9f), 2 * S); g.DrawPath(&q, &p); }
  text(tituloMus(), R(126, 18, 198, 24), 7, 0xF6F1F1); text(artistaMus(), R(126, 41, 198, 20), 5, 0xB4A9AC);
  auto boton = [&](int id, float x) { bool s = t.sobre == id; RectF z = R(x - 18, 70, 36, 36); t.z.push_back({id, z}); if (s) { SolidBrush b(co(cd, .18f)); g.FillEllipse(&b, z); } SolidBrush b(s ? co(cd, 1) : Color(255, 241, 236, 236)); float cx = z.X + z.Width / 2, cy = z.Y + z.Height / 2;
    if (id == PAUSA && mus.va) { g.FillRectangle(&b, cx - 6.5f * S, cy - 8 * S, 4.6f * S, 16 * S); g.FillRectangle(&b, cx + 1.9f * S, cy - 8 * S, 4.6f * S, 16 * S); return; } float q = (id == ANTES ? -1 : 1) * S, e = id == PAUSA ? 1.2f : 1; PointF f[3] = {{cx - 5 * q * e, cy - 7.5f * S * e}, {cx + 7 * q * e, cy}, {cx - 5 * q * e, cy + 7.5f * S * e}}; g.FillPolygon(&b, f, 3); if (id != PAUSA) g.FillRectangle(&b, cx + (id == ANTES ? -9.2f : 7) * S, cy - 7.5f * S, 2.2f * S, 15 * S); };
  boton(ANTES, 168); boton(PAUSA, 218); boton(LUEGO, 268);
  if (mus.dura > 0) { float f = t.coge == SALTA ? (float)((double)saltaA / mus.dura) : (float)(posMus() / mus.dura); f = lim(f); RectF b = R(16, 130, 308, 4); t.z.push_back({SALTA, RectF(b.X, b.Y - 9 * S, b.Width, 22 * S)}); rr(p, b.X, b.Y, b.Width, b.Height, 2 * S); SolidBrush v(Color(40, 255, 255, 255)), l(co(cd, 1)), w(Color(255, 255, 255, 255)); g.FillPath(&v, &p); rr(p, b.X, b.Y, std::max(4.1f * S, b.Width * f), b.Height, 2 * S); g.FillPath(&l, &p); float q = (t.sobre == SALTA || t.coge == SALTA ? 7.f : 5.f) * S; g.FillEllipse(&w, b.X + b.Width * f - q, b.Y + 2 * S - q, 2 * q, 2 * q);
    text(minutos(f * (double)mus.dura), R(16, 140, 80, 18), 5, 0xA99EA1); text(minutos((double)mus.dura), R(244, 140, 80, 18), 6, 0xA99EA1); }
  g.Flush(FlushIntentionSync); flushText();
}

// ---- El tiempo
static float te = 0; enum { Z_LUGAR = 600 }; static int anchoPieza() { return est.t[T_CIELO] ? 172 : est.t[T_NOMBRES] ? 104 : 92; }
static bool hayTiempo() { return est.t[T_TIEMPO] && tie.hay; }
static void pintaTiempo() {
  Tarjeta& t = tTie; t.sucia = false; Dentro d(t.l); Bitmap sf(W, H, W * 4, PixelFormat32bppPARGB, (BYTE*)bits); Graphics g(&sf); fondoTarjeta(g, est.color); t.z.clear(); float m = MG * S; auto R = [&](float x, float y, float w, float h) { return RectF(m + x * S, m + y * S, w * S, h * S); }; Cielo c = cieloAhora(); bool ci = est.t[T_CIELO]; static Cristal vidrio; float seg = (float)std::fmod(ahora() / 1000, 3600.);
  if (ci) { int w = (int)(W - 2 * m), h = (int)(112 * S); static Bitmap* b = nullptr; if (!b || (int)b->GetWidth() != w || (int)b->GetHeight() != h) { delete b; b = new Bitmap(w, h, PixelFormat32bppPARGB); } { Graphics q(b); hq(q); escena(q, RectF(0, 0, (REAL)w, (REAL)h), c, seg, S * 1.15f, est.t[T_CLIMA]); halo(q, 60 * S, 58 * S, 100 * S, 0x0A121C, .42f); halo(q, w - 60 * S, 74 * S, 110 * S, 0x0A121C, .4f); } BitmapData z; Rect a(0, 0, w, h); b->LockBits(&a, ImageLockModeRead | ImageLockModeWrite, PixelFormat32bppPARGB, &z); { Lamina la{(UINT32*)z.Scan0, (int)(z.Stride / 4), 0, 0, w, h}; if (est.t[T_CLIMA]) cae(la, c, vidrio, ahora(), S * 1.15f); else quieto(la, c, S * 1.15f, false); } for (int y = h * 6 / 10; y < h; y++) { UINT32 k = (UINT32)(256 * (1 - ese((float)(y - h * .6f) / (h * .4f)))), *p = (UINT32*)((BYTE*)z.Scan0 + y * z.Stride); for (int x = 0; x < w; x++) p[x] = (((p[x] & 0xFF00FF) * k >> 8) & 0xFF00FF) | (((p[x] >> 8 & 0xFF00FF) * k) & 0xFF00FF00); } b->UnlockBits(&z);
    GraphicsPath p; float r = radio(24) * S, f = 2 * r; p.AddArc(m, m, f, f, 180, 90); p.AddArc(m + w - f, m, f, f, 270, 90); p.AddLine(m + w, m + h, m, m + h); p.CloseFigure(); TextureBrush tb(b, WrapModeClamp); tb.TranslateTransform(m, m); g.FillPath(&tb, &p); Pen q(co(est.color, .5f), 1.2f * S); GraphicsPath o; rr(o, m, m, W - 2 * m, H - 2 * m, r); g.DrawPath(&q, &o); }
  int cod = codAhora(); float x = ci ? 20.f : 78.f; if (!ci) simbolo(g, c.tipo, c.noche, m + 42 * S, m + 48 * S, 44 * S, co(est.color, 1)); text(grados(tie.t), R(x, 26, 130, 42), 9, 0xFFFFFF); text(nombreTiempo(cod, c), R(x + 1, 66, 170, 20), 5, 0xECE6E7);
  { RectF r = R(186, 14, 156, 24); bool s = t.sobre == Z_LUGAR; t.z.push_back({Z_LUGAR, r}); text(lugar, r, 6, 0xFFFFFF); if (s) { SolidBrush b(Color(150, 255, 255, 255)); g.FillRectangle(&b, R(290, 35, 52, 1)); } } text(L"M\u00e1x. " + grados(tie.max) + L"   M\u00edn. " + grados(tie.min), R(182, 66, 160, 20), 6, 0xECE6E7);
  if (!ci) { SolidBrush b(Color(24, 255, 255, 255)); g.FillRectangle(&b, R(20, 100, 320, 1)); }
  for (int i = 0; i < 6; i++) { const Hora& h = tie.h[i]; float w = 324.f / 6, q = 18 + w * i; text(i ? std::to_wstring(h.h) + L" h" : L"Ahora", R(q, 110, w, 18), 3, 0xB4A9AC); simbolo(g, tipoDe(h.cod), !h.dia, m + (q + w / 2) * S, m + 144 * S, 22 * S, co(est.color, 1)); text(grados(h.t), R(q, 161, w, 20), 2, 0xF6F1F1); }
  { SolidBrush b(Color(24, 255, 255, 255)); g.FillRectangle(&b, R(20, 190, 320, 1)); } text(L"Amanece a las " + horaDe(tie.sale), R(20, 198, 160, 22), 5, 0xB4A9AC); text(L"Anochece a las " + horaDe(tie.pone), R(180, 198, 160, 22), 6, 0xB4A9AC);
  g.Flush(FlushIntentionSync); flushText();
}

// ---- Apariencia: se abre con clic derecho
static float hh = 0; static const int MUESTRAS[6] = {ROJO, 0x4D9BFF, 0xA06BFF, 0x35D07F, 0xE9B44C, 0xE8E8EE};
enum { Z_TONO = 201, Z_MUESTRA = 210, Z_DISCO = 220, Z_DOCK, Z_DISCRETO = 230, Z_VIVO, Z_VALOR = 300, Z_EFECTO = 400, Z_CERRAR = 500 };
static void pintaApariencia() {
  Tarjeta& t = tApa; t.sucia = false; Dentro d(t.l); Bitmap sf(W, H, W * 4, PixelFormat32bppPARGB, (BYTE*)bits); Graphics g(&sf); t.quita = est.t[T_CIELO] ? 0.f : 32.f; fondoTarjeta(g, est.color, t.quita); t.z.clear(); float m = MG * S; GraphicsPath p; int ac = est.color; auto R = [&](float x, float y, float w, float h) { return RectF(m + x * S, m + y * S, w * S, h * S); };
  auto caja = [&](RectF r, float rad, Color c) { rr(p, r.X, r.Y, r.Width, r.Height, rad * S); SolidBrush b(c); g.FillPath(&b, &p); };
  auto linea = [&](float y) { SolidBrush b(Color(22, 255, 255, 255)); g.FillRectangle(&b, R(24, y, 312, 1)); };
  text(L"Apariencia", R(24, 12, 240, 34), 0, 0xF6F1F1); { RectF r = R(310, 15, 28, 28); bool s = t.sobre == Z_CERRAR; t.z.push_back({Z_CERRAR, r}); if (s) caja(r, 8, Color(34, 255, 255, 255)); Pen q(Color(255, s ? 255 : 170, s ? 255 : 160, s ? 255 : 163), 1.6f * S); float a = 9.5f * S, b = 18.5f * S; g.DrawLine(&q, r.X + a, r.Y + a, r.X + b, r.Y + b); g.DrawLine(&q, r.X + b, r.Y + a, r.X + a, r.Y + b); }
  for (int i = 0; i < 6; i++) { RectF r = R(26.f + i * 56.4f, 60, 26, 26); t.z.push_back({Z_MUESTRA + i, RectF(r.X - 6 * S, r.Y - 6 * S, r.Width + 12 * S, r.Height + 12 * S)}); bool s = t.sobre == Z_MUESTRA + i, e = est.color == MUESTRAS[i]; SolidBrush b(co(MUESTRAS[i], 1)); g.FillEllipse(&b, r); if (s || e) { Pen w(Color(e ? 255 : 120, 255, 255, 255), 2 * S); g.DrawEllipse(&w, r.X - 4 * S, r.Y - 4 * S, r.Width + 8 * S, r.Height + 8 * S); } }
  RectF to = R(24, 106, 312, 12); t.z.push_back({Z_TONO, RectF(to.X, to.Y - 6 * S, to.Width, to.Height + 12 * S)}); { LinearGradientBrush b(PointF(to.X, 0), PointF(to.X + to.Width, 0), Color(255, 255, 0, 0), Color(255, 255, 0, 0)); Color cs[7]; REAL ps[7]; for (int i = 0; i < 7; i++) { cs[i] = co(deHsv(i / 6.f, .7f, 1), 1); ps[i] = i / 6.f; } b.SetInterpolationColors(cs, ps, 7); rr(p, to.X + S, to.Y, to.Width - 2 * S, to.Height, 6 * S); g.FillPath(&b, &p); }
  { float r = 10 * S, x = to.X + r + hh * (to.Width - 2 * r), y = to.Y + to.Height / 2, e = r - 2.4f * S; SolidBrush n(Color(90, 0, 0, 0)), w(Color(255, 255, 255, 255)), q(co(ac, 1)); g.FillEllipse(&n, x - r - S, y - r, 2 * r + 2 * S, 2 * r + 2 * S); g.FillEllipse(&w, x - r, y - r, 2 * r, 2 * r); g.FillEllipse(&q, x - e, y - e, 2 * e, 2 * e); }
  const struct { int v; const wchar_t* n; } D[3] = {{V_BARRA, L"Transparencia"}, {V_TAMANO, L"Tama\u00f1o"}, {V_FUERZA, L"Fuerza de los efectos"}};
  for (int i = 0; i < 3; i++) { int k = D[i].v, val = k == V_BARRA ? 100 - est.v[k] : est.v[k]; float y = 136.f + i * 38, f = k == V_BARRA ? val / 100.f : (float)(val - VMIN[k]) / (VMAX[k] - VMIN[k]); text(D[i].n, R(24, y, 220, 18), 5, 0xD6CCCD); text(std::to_wstring(val) + L" %", R(256, y, 80, 18), 6, 0xF6F1F1); RectF r = R(24, y + 23, 312, 4); t.z.push_back({Z_VALOR + k, RectF(r.X - 6 * S, r.Y - 10 * S, r.Width + 12 * S, 22 * S)}); caja(r, 2, Color(40, 255, 255, 255)); caja(RectF(r.X, r.Y, std::max(4.1f * S, r.Width * f), r.Height), 2, co(ac, 1)); float q = (t.sobre == Z_VALOR + k || t.coge == Z_VALOR + k ? 7.5f : 6.f) * S; SolidBrush w(Color(255, 255, 255, 255)); g.FillEllipse(&w, r.X + r.Width * f - q, r.Y + 2 * S - q, 2 * q, 2 * q); }
  auto interruptor = [&](int i, const wchar_t* n, float y, bool vale = true) { if (!vale) { text(n, R(24, y + 1, 260, 20), 5, 0xD6CCCD, .35f); caja(R(304, y + 2, 32, 18), 9, Color(20, 255, 255, 255)); SolidBrush w(Color(70, 255, 255, 255)); g.FillEllipse(&w, R(est.t[i] ? 320.f : 306.f, y + 4, 14, 14)); return; } bool on = est.t[i], s = t.sobre == Z_EFECTO + i; t.z.push_back({Z_EFECTO + i, R(18, y - 3, 324, 28)}); text(n, R(24, y + 1, 260, 20), 5, s ? 0xFFFFFF : 0xD6CCCD); caja(R(304, y + 2, 32, 18), 9, on ? co(ac, 1) : Color(s ? 70 : 46, 255, 255, 255)); SolidBrush w(Color(255, 255, 255, 255)); g.FillEllipse(&w, R(on ? 320.f : 306.f, y + 4, 14, 14)); };
  linea(256); interruptor(T_MUSICA, L"Mostrar el reproductor", 268); bool mu = est.t[T_MUSICA], ti = est.t[T_TIEMPO]; interruptor(T_BRILLO, L"Brillo", 296, mu); interruptor(T_VINILO, L"Vinilo girando", 324, mu); interruptor(T_BARRITAS, L"Barritas al ritmo", 352, mu);
  auto doble = [&](const wchar_t* n, float y, int id, const wchar_t* a, const wchar_t* b, bool primero, bool vale) { text(n, R(24, y + 3, 130, 22), 5, 0xD6CCCD, vale ? 1.f : .35f); caja(R(160, y, 176, 28), 9, Color(vale ? 24 : 12, 255, 255, 255)); for (int i = 0; i < 2; i++) { RectF r = R(162.f + i * 86, y + 2, 86, 24); bool e = primero == !i, s = t.sobre == id + i; if (vale) { t.z.push_back({id + i, r}); if (e || s) caja(r, 7.5f, e ? co(ac, .34f) : Color(22, 255, 255, 255)); if (e) { Pen q(co(ac, .9f), 1.1f * S); g.DrawPath(&q, &p); } } text(i ? b : a, RectF(r.X, r.Y + 3.5f * S, r.Width, r.Height), 3, e ? 0xFFFFFF : 0xCFC5C7, vale ? 1.f : .35f); } };
  doble(L"Color de los efectos", 381, Z_DISCO, L"Del disco", L"Del dock", est.t[T_DISCO], mu);
  linea(422); interruptor(T_TIEMPO, L"Mostrar el tiempo", 434); doble(L"Dise\u00f1o", 463, Z_DISCRETO, L"Discreto", L"Cielo vivo", !est.t[T_CIELO], ti); if (est.t[T_CIELO]) interruptor(T_CLIMA, L"Efectos clim\u00e1ticos", 498, ti); float ab = -t.quita;
  linea(536 + ab); interruptor(T_NOMBRES, L"Nombres bajo los iconos", 548 + ab); interruptor(T_PANTALLA, L"Fondo de pantalla a juego", 576 + ab); interruptor(T_WINDOWS, L"Color de Windows a juego", 604 + ab);
  g.Flush(FlushIntentionSync); flushText();
}

// ---- Fondo de pantalla y color de Windows
static std::wstring carpetaFondos() { return padre(root()) + L"\\Fondos"; }
static volatile LONG pideFondo = -1; static HANDLE evFondo;
static bool tine(const std::wstring& de, const std::wstring& a, int rgb) {            // el mismo dibujo con otro tono: se conserva cada brillo
  Bitmap* b = file(de); if (!b) return false; int w = b->GetWidth(), h = b->GetHeight(); Bitmap* o = b->Clone(0, 0, w, h, PixelFormat24bppRGB); delete b; if (!o) return false; BitmapData d; Rect q(0, 0, w, h); if (o->LockBits(&q, ImageLockModeRead | ImageLockModeWrite, PixelFormat24bppRGB, &d) != Ok) { delete o; return false; }
  float H0, S0, V0, h1, s1, v1; aHsv(ROJO, H0, S0, V0); aHsv(rgb, h1, s1, v1); for (int y = 0; y < h; y++) { BYTE* p = (BYTE*)d.Scan0 + y * d.Stride; for (int x = 0; x < w; x++, p += 3) { float a, s, v; aHsv(p[2] << 16 | p[1] << 8 | p[0], a, s, v); float dh = a - H0; dh -= std::floor(dh + .5f); if (s < .25f || v < .06f) dh = 0; int c = deHsv(h1 + std::max(-.08f, std::min(.08f, dh)), std::min(1.f, s * s1 / S0), v * (.25f + .75f * v1)); p[2] = (BYTE)(c >> 16); p[1] = (BYTE)(c >> 8); p[0] = (BYTE)c; } }
  o->UnlockBits(&d); static const CLSID png = {0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}}; bool ok = o->Save(a.c_str(), &png, nullptr) == Ok; delete o; return ok;
}
static void ponSeda(const std::wstring& a) {            // solo en los monitores que ya tienen la Seda
  IDesktopWallpaper* w = nullptr; if (FAILED(CoCreateInstance(CLSID_DesktopWallpaper, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&w)))) return; UINT n = 0; w->GetMonitorDevicePathCount(&n);
  for (UINT i = 0; i < n; i++) { LPWSTR id = nullptr, f = nullptr; if (FAILED(w->GetMonitorDevicePathAt(i, &id)) || !id) continue; if (SUCCEEDED(w->GetWallpaper(id, &f)) && f && !_wcsnicmp(hoja(f).c_str(), L"seda-", 5) && _wcsicmp(f, a.c_str())) w->SetWallpaper(id, a.c_str()); CoTaskMemFree(f); CoTaskMemFree(id); } w->Release();
}
static DWORD WINAPI pintorFondo(void*) {
  CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); for (;;) { WaitForSingleObject(evFondo, INFINITE); LONG c = InterlockedExchange(&pideFondo, -1); if (c < 0) continue; std::wstring b = carpetaFondos() + L"\\", r = b + L"seda-roja.png"; if (!exists(r)) continue; if (c == ROJO) { ponSeda(r); continue; }
    wchar_t n[40]; swprintf(n, 40, L"seda-color-%06lx.png", c); std::wstring a = b + n; if (!exists(a) && !tine(r, a, c)) continue; ponSeda(a); for (auto& f : ls(b + L"seda-color-*.png")) if (_wcsicmp(f.c_str(), n)) DeleteFileW((b + f).c_str()); }      // solo se guarda el ultimo
}
static void aplicaFondo() { if (!est.t[T_PANTALLA]) return; int c = est.color; if (_wtoi(lee(APA, L"fondo", L"-1").c_str()) == c) return; pon(APA, L"fondo", std::to_wstring(c)); InterlockedExchange(&pideFondo, c); SetEvent(evFondo); }
struct Reg { const wchar_t* k; const wchar_t* v; DWORD tipo; };
static const Reg WIN[] = {{L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Accent", L"AccentPalette", REG_BINARY}, {L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Accent", L"StartColorMenu", REG_DWORD}, {L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Accent", L"AccentColorMenu", REG_DWORD}, {L"Software\\Microsoft\\Windows\\DWM", L"AccentColor", REG_DWORD}, {L"Software\\Microsoft\\Windows\\DWM", L"ColorizationColor", REG_DWORD}, {L"Software\\Microsoft\\Windows\\DWM", L"ColorizationAfterglow", REG_DWORD}};
// El aviso llega a todos los programas abiertos y alguno tarda en contestar: se hace en segundo plano para que el dock no se pare.
static LONG avisoPend = 0, avisoVivo = 0;
static DWORD WINAPI hiloAviso(void*) {
  do { while (InterlockedExchange(&avisoPend, 0)) { DWORD_PTR r; for (const wchar_t* s : {L"ImmersiveColorSet", L"WindowsThemeElement"}) SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)s, SMTO_ABORTIFHUNG, 250, &r); } InterlockedExchange(&avisoVivo, 0); } while (avisoPend && !InterlockedExchange(&avisoVivo, 1)); return 0;
}
static void avisaWindows() { InterlockedExchange(&avisoPend, 1); if (InterlockedExchange(&avisoVivo, 1)) return; if (HANDLE h = CreateThread(nullptr, 0, hiloAviso, nullptr, 0, nullptr)) CloseHandle(h); else InterlockedExchange(&avisoVivo, 0); }
// Pone en Windows el color del dock. Solo con el interruptor encendido y si el color es otro; al apagarlo, Windows se queda como este.
static void colorWindows() {
  if (!est.t[T_WINDOWS]) return; { int q = est.color; DWORD v = 0, n = sizeof v; if (RegGetValueW(HKEY_CURRENT_USER, WIN[3].k, WIN[3].v, RRF_RT_REG_DWORD, nullptr, &v, &n) == ERROR_SUCCESS && v == (DWORD)(0xFF000000 | (q & 255) << 16 | (q & 0xFF00) | (q >> 16 & 255))) return; }
  int c = est.color; BYTE pal[32]; const float q[7] = {.6f, .4f, .2f, 0, -.18f, -.36f, -.56f}; for (int i = 0; i < 7; i++) { int k = q[i] >= 0 ? mezclaC(c, 0xFFFFFF, q[i]) : mezclaC(c, 0, -q[i]); pal[i * 4] = (BYTE)(k >> 16); pal[i * 4 + 1] = (BYTE)(k >> 8); pal[i * 4 + 2] = (BYTE)k; pal[i * 4 + 3] = 0; } pal[28] = 0x88; pal[29] = 0x17; pal[30] = 0x98; pal[31] = 0; auto abgr = [](int k) { return (DWORD)(0xFF000000 | (k & 255) << 16 | (k & 0xFF00) | (k >> 16 & 255)); };
  DWORD v[6] = {0, abgr(mezclaC(c, 0, .18f)), abgr(c), abgr(c), 0xC4000000 | (DWORD)c, 0xC4000000 | (DWORD)c}; RegSetKeyValueW(HKEY_CURRENT_USER, WIN[0].k, WIN[0].v, REG_BINARY, pal, 32); for (int i = 1; i < 6; i++) RegSetKeyValueW(HKEY_CURRENT_USER, WIN[i].k, WIN[i].v, REG_DWORD, &v[i], 4); avisaWindows();
}
