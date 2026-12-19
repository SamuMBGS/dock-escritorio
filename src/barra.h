// ==== El dock. Pegado al escritorio; solo trabaja cuando pasas el raton o le arrastras algo. ====
struct Boton { std::wstring name; Bitmap* icon; float z, ancho, dx, x, w; double salto; float ab = 0; };      // z aumento, ancho 0..1 al aparecer, dx desliz al recolocarse
static std::vector<Boton> bot; static Boton mas{L"Nueva", nullptr, 0, 0, 0, 0, 0, 0};              // "mas": hueco que aparece al arrastrar algo
static const int PASO = 80; static int ALTO = 84; static const int MAS = 5000, MUS = 6000, TIE = 7000;
#include "tiempo.h"
#include "tarjetas.h"
static int bCentro = 0, sobre = -1, pulsado = -1, moviendo = -1, pulsaX = 0, hueco = -1; static bool conPanel = true, lleno = false, subida = false, arrastre = false, ola = false, salirDock = false;
static std::wstring abierta; static UINT nped = 0; static bool dentro = false; static DWORD lanzado = 0;
static float ratonX = 0, aum = 0, pIzq = 0, pDer = 0; static double bT0 = 0, bAnt = 0; static Bitmap* papel[2];
struct Silueta { int l; std::vector<BYTE> m; }; static std::map<std::wstring, Silueta> siluetas;
static Bitmap* ico(const std::wstring& f) {
  int l = px(112), m = px(8); Silueta& q = siluetas[f]; if (q.l != l) {
    HICON h = nullptr; UINT id = 0; if (PrivateExtractIconsW(f.c_str(), 0, 256, 256, &h, &id, 1, 0) == 0 || !h) return nullptr; Bitmap* b = fromIcon(h, false); if (!b) return nullptr; int w = b->GetWidth(), t = b->GetHeight(); auto d = dibujo(b); delete b;
    b = sized(tinta(d, w, t, 0xFFFFFF, false), l, l); q.l = l; int n = l + 2 * m; q.m.assign((size_t)n * n, 0); BitmapData z; Rect r(0, 0, l, l); b->LockBits(&r, ImageLockModeRead, PixelFormat32bppPARGB, &z); for (int y = 0; y < l; y++) for (int x = 0; x < l; x++) q.m[(size_t)(y + m) * n + x + m] = ((UINT32*)((BYTE*)z.Scan0 + y * z.Stride))[x] >> 24; b->UnlockBits(&z); delete b; }      // con un margen transparente: asi el borde no se refleja al reescalar
  return tinta(q.m, l + 2 * m, l + 2 * m, colorDe(C_ICONOS), false);
}
static bool papelera() { SHQUERYRBINFO q{sizeof q}; return SUCCEEDED(SHQueryRecycleBinW(nullptr, &q)) && q.i64NumItems > 0; }
static int secciones() { return (int)bot.size() - 1; }
static std::wstring rutaSec(int i) { return rutaDe(bot[i].name); }

// Aumento como en Mac: crecen los que estan cerca del raton y empujan a los demas. Las zonas sensibles (cual esta bajo el raton) son siempre las de reposo,
// asi que lo que se ve moverse nunca cambia lo que esta elegido. El icono de la seccion abierta se queda centrado sobre su flechita.
static float anchoMus() { return px(PM) * ex; } static float piezaA = 172; static float anchoTie() { return piezaA * S * te; }
static float inicio() { return (W - px(PASO) * (bot.size() + mas.ancho) + anchoMus() - anchoTie()) / 2; }
static float reposoX(int i) { float P = (float)px(PASO), x = inicio() + P * (i + .5f); return i == secciones() ? x + P * mas.ancho : x; }
static void coloca() {
  float P = (float)px(PASO), r0 = inicio(), x = 0, r = r0, mx = std::max(r0, std::min(W - r0, ratonX)), ancla = 0, peso = 0, anclaAb = 0; size_t n = bot.size(); bool hay = false; std::vector<Boton*> v; for (size_t i = 0; i < n; i++) { if (i == n - 1) v.push_back(&mas); v.push_back(&bot[i]); }
  for (Boton* b : v) { float c = r + P * b->ancho / 2; b->z = std::max(aum * ese(1 - std::fabs(mx - c) / (P * 1.9f)), .55f * ese(b->ab)) * est.v[V_AUMENTO] / 100.f; b->w = P * b->ancho * (1 + .26f * b->z); if (!hay && mx <= r + P * b->ancho + .01f) { float f = P * b->ancho > 1 ? lim((mx - r) / (P * b->ancho)) : 0; ancla = mx - (x + f * b->w); hay = true; } if (b->ab > 0) { peso += b->ab; anclaAb += b->ab * (c - (x + b->w / 2)); } r += P * b->ancho; x += b->w; }
  float centro = (W - x + anchoMus() - anchoTie()) / 2; if (!hay) ancla = centro; ancla = centro + (ancla - centro) * aum; if (peso > 0) { float q = std::min(1.f, peso); ancla = ancla * (1 - q) + anclaAb / peso * q; }
  x = ancla; pIzq = x; for (Boton* b : v) { b->x = x + b->w / 2 + b->dx; x += b->w; } pDer = x;
}
static void pintaBoton(Graphics& g, Boton& b, float dy, bool foco) {
  if (b.ancho < .05f) return; float s = lim(b.ancho), lado = 46 * S * (1 + .32f * b.z) * s, y0 = 7 * S + dy, t = (float)((ahora() - b.salto) / 720); if (b.salto && t < 1) y0 += std::fabs(std::sin(t * 3.14159f * 2.5f)) * (1 - t) * 20 * S; GraphicsPath p;
  if (foco) for (int q = 6; q > 0; q--) { float e = q * 2.f * S; rr(p, b.x - lado / 2 - e, y0 - e, lado + 2 * e, lado + 2 * e, lado * .27f + e); SolidBrush gl(acento(24)); g.FillPath(&gl, &p); }
  { int ct = colorDe(C_TRAS); float al = est.v[V_TRAS] / 100.f * s; rr(p, b.x - lado / 2, y0, lado, lado, lado * .27f); SolidBrush q(co(ct, .2f * al)); g.FillPath(&q, &p); if (al > .01f) { Pen q2(co(ct, .5f * al), 1.1f * S); g.DrawPath(&q2, &p); } } float op = s * est.v[V_ICONOS] / 100.f;
  if (b.icon) { float e = 128.f / 112 * lado; RectF d(b.x - e / 2, y0 + lado / 2 - e / 2, e, e); if (b.z < .002f && s > .999f) { d.X = std::floor(d.X + .5f); d.Y = std::floor(d.Y + .5f); }
    if (op > .999f) g.DrawImage(b.icon, d); else { ImageAttributes at; ColorMatrix m = {{{1, 0, 0, 0, 0}, {0, 1, 0, 0, 0}, {0, 0, 1, 0, 0}, {0, 0, 0, op, 0}, {0, 0, 0, 0, 1}}}; at.SetColorMatrix(&m); g.DrawImage(b.icon, d, 0, 0, (REAL)b.icon->GetWidth(), (REAL)b.icon->GetHeight(), UnitPixel, &at); } }
  UINT32 k = (UINT32)((200 + 55 * b.z) * s); if (s > .6f && est.t[T_NOMBRES]) text(b.name, RectF(b.x - 52 * S, y0 + lado + 3 * S, 104 * S, 18 * S), 3, k << 16 | k << 8 | k);
}
// La barra se pinta por capas que se guardan: con musica solo se mezclan de nuevo, sin volver a dibujar iconos ni textos.
static std::vector<UINT32> capaCuerpo, capaIconos; static std::vector<BYTE> capaDist; static float altoB = 0, lejosIzq = 0, lejosDer = 0; static bool capas = false; static double tMus0 = 0;
static float margenB() { return 20 * S; }
static void encimaDe(UINT32* d, const UINT32* s, size_t n) { for (size_t i = 0; i < n; i++) { UINT32 a = s[i], k = 256 - (a >> 24) - (a >> 31), b = d[i]; d[i] = a + ((((b & 0xFF00FF) * k) >> 8) & 0xFF00FF) + ((((b >> 8) & 0xFF00FF) * k) & 0xFF00FF00); } }
static void contorno(GraphicsPath& p, float dy) { float m = margenB(); rr(p, lejosIzq - m, -60 * S + dy, lejosDer - lejosIzq + 2 * m, 60 * S + altoB, std::min(radio(40) * S, (60 * S + altoB) / 2)); }
static void capasBarra(float dy) {
  coloca(); size_t n = (size_t)W * H; lejosIzq = pIzq - anchoMus(); lejosDer = pDer + anchoTie(); float m = margenB(), zm = 0; for (Boton& b : bot) zm = std::max(zm, b.z); altoB = (ALTO + 9 * std::min(1.f, zm)) * S; GraphicsPath p; Bitmap surf(W, H, W * 4, PixelFormat32bppPARGB, (BYTE*)bits); Graphics g(&surf); hq(g); g.SetInterpolationMode(InterpolationModeHighQualityBilinear);
  GdiFlush(); memset(bits, 0, n * 4); float a = est.v[V_BARRA] / 100.f, w = lejosDer - lejosIzq, r = std::min(radio(40) * S, (60 * S + altoB) / 2);
  for (int i = 6; i > 0; i--) { float e = i * 1.6f * S; rr(p, lejosIzq - m - e, -60 * S + dy, w + 2 * (m + e), 60 * S + altoB + e, r + e); SolidBrush f(Color((BYTE)(9 * a), 0, 0, 0)); if (conPanel) g.FillPath(&f, &p); }
  contorno(p, dy); if (conPanel) { int c = colorDe(C_BARRA); LinearGradientBrush f(PointF(0, -1), PointF(0, altoB + 1), co(mezclaC(c, 0xFFFFFF, .035f), std::max(.012f, a)), co(mezclaC(c, 0, .3f), std::max(.012f, a))); g.FillPath(&f, &p); } else { SolidBrush f(Color(2, 0, 0, 0)); g.FillPath(&f, &p); }
  g.Flush(FlushIntentionSync); GdiFlush(); capaCuerpo.assign((UINT32*)bits, (UINT32*)bits + n); memset(bits, 0, n * 4);
  Boton& pa = bot.back(); float lx = pa.x - pa.w / 2 - pa.dx; Pen li(Color(46, 255, 255, 255), 1.2f * S); g.DrawLine(&li, lx, 15 * S + dy, lx, (altoB - 24 * S) + dy);      // separador antes de la Papelera
  if (ex > .3f) { float q = lim((ex - .3f) / .6f), sx = pIzq - 6 * S; Pen l2(Color((BYTE)(46 * q), 255, 255, 255), 1.2f * S); g.DrawLine(&l2, sx, 15 * S + dy, sx, (altoB - 24 * S) + dy); float tx = lejosIzq - m + (16 + ladoDisco() + 12) * S, tw = sx - 12 * S - tx, cy = ALTO * .5f, up = est.t[T_BARRITAS] ? (est.t[T_NOMBRES] ? 11.f : 8.f) : 0; if (tw > 20 * S) { text(tituloMus(), RectF(tx, (cy - 20 - up) * S + dy, tw, 20 * S), 4, 0xF6F1F1, q); text(artistaMus(), RectF(tx, (cy - 1 - up) * S + dy, tw, 18 * S), 5, 0xB4A9AC, q); } }
  if (te > .3f) { float q = lim((te - .3f) / .6f), x0 = pDer + 6 * S, cy = ALTO * .5f; Cielo c = cieloAhora(); std::wstring n = nombreTiempo(codAhora(), c); if (est.t[T_CIELO]) { float tx = x0 + 26 * S; text(grados(tie.t), RectF(tx, (cy - 27) * S + dy, 90 * S, 32 * S), 8, 0xFFFFFF, q); text(n, RectF(tx, (cy + 4) * S + dy, 112 * S, 18 * S), 5, 0xF3EEEF, q); }
    else { Pen l3(Color((BYTE)(46 * q), 255, 255, 255), 1.2f * S); g.DrawLine(&l3, x0, 15 * S + dy, x0, (altoB - 24 * S) + dy); float y = (est.t[T_NOMBRES] ? 30.f : 30.f) * S + dy; simbolo(g, c.tipo, c.noche, x0 + 26 * S, y, 26 * S, co(est.color, q)); text(grados(tie.t), RectF(x0 + 45 * S, y - 15 * S, 60 * S, 30 * S), 0, 0xF6F1F1, q); if (est.t[T_NOMBRES]) text(n, RectF(x0 + 2 * S, 56 * S + dy, 106 * S, 18 * S), 3, 0xC8C8C8, q); } }
  pintaBoton(g, mas, dy, hueco == MAS); for (int i = 0; i < (int)bot.size(); i++) if (i != moviendo) pintaBoton(g, bot[i], dy, hueco == i); if (moviendo >= 0) pintaBoton(g, bot[moviendo], dy, true);
  g.Flush(FlushIntentionSync); flushText(); GdiFlush(); capaIconos.assign((UINT32*)bits, (UINT32*)bits + n); capas = true;
  capaDist.assign(n, 0); if (est.t[T_BRILLO] && ex > .02f) { float x0 = lejosIzq - m + r, x1 = lejosDer + m - r, y1 = altoB + dy - r; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float qx = std::max(0.f, std::max(x0 - x, x - x1)), qy = std::max(0.f, y - y1), d = (qx > 0 && qy > 0 ? std::hypot(qx, qy) : std::max(qx, qy)) - r; capaDist[(size_t)y * W + x] = d <= -1 ? 0 : (BYTE)std::min(255.f, 1 + (d + 1) * 4 / S); } }
}
static bool conClima() { return te > .02f && est.t[T_CIELO] && est.t[T_CLIMA]; }
static bool conEfectos() { return ex > .02f && (est.t[T_BARRITAS] || est.t[T_BRILLO] || (est.t[T_VINILO] && mus.va)); }
static void pintaBarra() {
  float in = suave((float)(ahora() - bT0) / 700), dy = (in - 1) * 100 * S; size_t n = (size_t)W * H; if (ola || !capas) capasBarra(dy); double t = ahora(); float dt = (float)std::min(.1, (t - tMus0) / 1000), fz = est.v[V_FUERZA] / 100.f; tMus0 = t;
  float ni = mus.va ? nivelReal : 0; gol += (ni - gol) * (1 - std::exp(-dt * (ni > gol ? 26 : 7))); golLento += (ni - golLento) * (1 - std::exp(-dt * 1.6f)); float pulso = lim(.35f * golLento + 2.4f * std::max(0.f, gol - golLento)); if (mus.va) giro = std::fmod(giro + dt * 80, 360.f);
  GdiFlush(); UINT32* o = (UINT32*)bits; int cd = colorEf(); if (est.t[T_BRILLO] && ex > .02f) { UINT32 lut[256] = {}; float E = 24 * (.7f + .8f * pulso), k = .62f * fz * (.45f + pulso) * ex * enc; for (int i = 1; i < 256; i++) { float q = lim(1 - (i - 1) / 4.f / E), a = std::min(.85f, k * q * q * 1.25f); int A = (int)(a * 255 + .5f); lut[i] = (UINT32)A << 24 | (UINT32)((cd >> 16 & 255) * A / 255) << 16 | (UINT32)((cd >> 8 & 255) * A / 255) << 8 | (UINT32)((cd & 255) * A / 255); } const BYTE* d = capaDist.data(); for (size_t i = 0; i < n; i++) o[i] = lut[d[i]]; } else memset(o, 0, n * 4);
  encimaDe(o, capaCuerpo.data(), n); Bitmap surf(W, H, W * 4, PixelFormat32bppPARGB, (BYTE*)bits); Graphics g(&surf); hq(g); GraphicsPath p; contorno(p, dy); float m = margenB(), seg = (float)std::fmod(t / 1000, 3600.);
  if (te > .02f) { Cielo c = cieloAhora();  if (est.t[T_CIELO]) { float x0 = pDer + 2 * S, x1 = lejosDer + m; int w = (int)(x1 - x0) + 1, h = (int)(altoB + dy) + 1; if (w > 4 && h > 4) { static Bitmap* b = nullptr; static int bw = 0, bh = 0; if (!b || bw < w || bh < h) { delete b; bw = std::max(bw, w + 40); bh = std::max(bh, h + 14); b = new Bitmap(bw, bh, PixelFormat32bppPARGB); } { static Bitmap* bc = nullptr; static double uc = 0; static int cw = 0, ch = 0, ck = 0; float an = (piezaA + 18) * S; RectF rp(w - an, dy, an, altoB); int kk = c.tipo * 8 + c.noche * 4 + c.alba * 2 + est.t[T_CLIMA]; bool nuevo = !bc || bc->GetWidth() != b->GetWidth() || bc->GetHeight() != b->GetHeight(); if (nuevo) { delete bc; bc = new Bitmap(bw, bh, PixelFormat32bppPARGB); }
          if (nuevo || ola || w != cw || h != ch || kk != ck || t - uc > 160) { uc = t; cw = w; ch = h; ck = kk; Graphics q(bc); hq(q); q.SetClip(Rect(0, 0, w, h)); escena(q, rp, c, seg, S, est.t[T_CLIMA]); halo(q, rp.X + 64 * S, dy + ALTO * S * .52f, 74 * S, 0x0A121C, .42f); }      // las nubes van despacio: basta con repintarlas 6 veces por segundo
          BitmapData s1, s2; Rect ar(0, 0, w, h); bc->LockBits(&ar, ImageLockModeRead, PixelFormat32bppPARGB, &s1); b->LockBits(&ar, ImageLockModeWrite, PixelFormat32bppPARGB, &s2); for (int y = 0; y < h; y++) memcpy((BYTE*)s2.Scan0 + y * s2.Stride, (BYTE*)s1.Scan0 + y * s1.Stride, w * 4); bc->UnlockBits(&s1); static Cristal vidrio; int ix = std::max(0, (int)rp.X); if (w - ix > 8) { Lamina la{(UINT32*)s2.Scan0, (int)(s2.Stride / 4), ix, 0, w - ix, h}; if (est.t[T_CLIMA]) cae(la, c, vidrio, t, S); else quieto(la, c, S); } b->UnlockBits(&s2); }
        BitmapData z; Rect a(0, 0, w, h); b->LockBits(&a, ImageLockModeRead | ImageLockModeWrite, PixelFormat32bppPARGB, &z); float op = std::max(.35f, est.v[V_BARRA] / 100.f) * lim(te * 1.3f); std::vector<UINT32> k(w); for (int x = 0; x < w; x++) k[x] = (UINT32)(256 * op * ese(x / (46 * S))); for (int y = 0; y < h; y++) { UINT32* f = (UINT32*)((BYTE*)z.Scan0 + y * z.Stride); for (int x = 0; x < w; x++) f[x] = (((f[x] & 0xFF00FF) * k[x] >> 8) & 0xFF00FF) | (((f[x] >> 8 & 0xFF00FF) * k[x]) & 0xFF00FF00); } b->UnlockBits(&z);
        GraphicsPath q; float r = std::min(std::min(radio(40) * S, (float)w / 2), altoB), f = 2 * r; q.AddLine(x0, -2.f, x1, -2.f); q.AddArc(x1 - f, altoB + dy - f, f, f, 0, 90); q.AddLine(x1 - r, altoB + dy, x0, altoB + dy); q.CloseFigure(); TextureBrush tb(b, WrapModeClamp); tb.TranslateTransform(x0, 0); g.FillPath(&tb, &q); } } }
  g.Flush(FlushIntentionSync); encimaDe(o, capaIconos.data(), n);
  if (conPanel) { int cb = colorDe(C_BORDE); float ab = .37f; if (est.t[T_BRILLO]) { cb = mezclaC(cb, cd, ex * enc); ab += (.1f + .5f * pulso * fz) * ex * enc; } Pen e(co(cb, ab), 1.2f * S); g.DrawPath(&e, &p); }
  if (ex > .3f) { float q = lim((ex - .3f) / .6f), l = ladoDisco() * S, x = lejosIzq - m + 16 * S, y = (ALTO * S - l) / 2 - 1 * S + dy; if (disco) { GraphicsState z = g.Save(); float e = (float)disco->GetWidth(); g.SetInterpolationMode(InterpolationModeHighQualityBilinear); g.TranslateTransform(x + l / 2, y + l / 2); if (est.t[T_VINILO]) g.RotateTransform(giro); float k = .6f + .4f * q; g.ScaleTransform(k, k); ImageAttributes at; ColorMatrix cm = {{{1, 0, 0, 0, 0}, {0, 1, 0, 0, 0}, {0, 0, 1, 0, 0}, {0, 0, 0, q, 0}, {0, 0, 0, 0, 1}}}; at.SetColorMatrix(&cm); g.DrawImage(disco, RectF(-e / 2, -e / 2, e, e), 0, 0, e, e, UnitPixel, q < .999f ? &at : nullptr); g.Restore(z); }
    if (est.t[T_BARRITAS]) { SolidBrush b(co(cd, .95f * q)); float bx = x + l + 13 * S, by = (ALTO * .5f + (est.t[T_NOMBRES] ? 29 : 22)) * S + dy; for (int i = 0; i < 17; i++) { float v = mus.va ? gol * (.3f + .7f * std::fabs(std::sin(seg * (3.1f + i % 5 * .83f) + i * 1.7f) * std::cos(seg * 1.7f + i * .9f))) : 0; barr[i] += (v - barr[i]) * (1 - std::exp(-dt * 18)); float h = (2.4f + 15 * barr[i] * (.5f + .5f * fz)) * S; rr(p, bx + i * 6.6f * S, by - h, 3.8f * S, h, std::min(1.9f * S, h / 2)); g.FillPath(&b, &p); } } }
  g.Flush(FlushIntentionSync); present(1); SetPropW(wnd, L"izq", (HANDLE)(INT_PTR)(X + (int)(lejosIzq - m))); SetPropW(wnd, L"der", (HANDLE)(INT_PTR)(X + (int)(lejosDer + m)));
}
static void ritmo() {            // solo se repinta lo necesario: con musica unas 40 veces por segundo, con lluvia 30, con sol 8; con el dock tapado, nada
  static UINT va = 0; UINT q = !IsWindowVisible(wnd) ? 0 : conEfectos() && (mus.va || gol > .01f) ? 22 : conClima() ? pasoClima(cieloAhora()) : 0; if (q != va) { va = q; if (q) SetTimer(wnd, 20, q, nullptr); else KillTimer(wnd, 20); }
}
static void mueve() { if (!ola) { ola = true; bAnt = ahora(); } }
static void pasoBarra() {
  double t = ahora(); float d = (float)std::min(50., t - bAnt), k = 1 - std::exp(-d / 60), kr = 1 - std::exp(-d / 85); bAnt = t; bool sigue = t - bT0 < 720;
  auto va = [&](float& a, float q, float f, float e) { a += (q - a) * f; if (std::fabs(q - a) > e) sigue = true; else a = q; };
  va(enc, mus.va ? 1.f : 0.f, 1 - std::exp(-d / 260), .004f); va(ex, hayReproductor() ? 1.f : 0.f, 1 - std::exp(-d / 110), .002f);
  va(te, hayTiempo() ? 1.f : 0.f, 1 - std::exp(-d / 110), .002f); va(piezaA, (float)anchoPieza(), 1 - std::exp(-d / 90), .5f);
  for (Tarjeta* q : TODAS) { float a0 = q->ab; va(q->ab, q->abierta ? 1.f : 0.f, 1 - std::exp(-d / 55), .004f); if (q->sucia && q->ab > 0) { if (q == &tMus) pintaMusica(); else if (q == &tTie) pintaTiempo(); else pintaApariencia(); ponTarjeta(*q); } else if (a0 != q->ab) ponTarjeta(*q); }
  va(aum, ((sobre >= 0 && sobre < MUS) || hueco >= 0) && moviendo < 0 ? 1.f : 0.f, k, .004f); va(mas.ancho, arrastre ? 1.f : 0.f, k, .004f);
  for (int i = 0; i < (int)bot.size(); i++) { va(bot[i].ancho, 1, k, .004f); va(bot[i].ab, bot[i].name == abierta && moviendo < 0 ? 1.f : 0.f, k, .004f); if (i != moviendo) va(bot[i].dx, 0, kr, .4f); if (bot[i].salto) { if (t - bot[i].salto < 720) sigue = true; else bot[i].salto = 0; } }
  pintaBarra(); if (!sigue) ola = false; ritmo();
}
static void lienzoBarra() {
  static HBITMAP viejo = nullptr; capas = false; ALTO = est.t[T_NOMBRES] ? 84 : 62; W = px((int)(bot.size() + 1) * PASO + 190 + PM + 172); H = px(ALTO + 46); BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), W, -H, 1, 32, BI_RGB};
  if (!mem) mem = CreateCompatibleDC(nullptr); dib = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, &bits, nullptr, 0); SelectObject(mem, dib); if (viejo) DeleteObject(viejo); viejo = dib;
}
static void guarda() { std::wstring l; for (int i = 0; i < secciones(); i++) l += (i ? L"," : L"") + bot[i].name; pon(L"dock", L"carpetas", l); }

static HWND ventanita() { return FindWindowW(CLS, nullptr); }
static void cierraVentanita() { nped++; abierta.clear(); mueve(); if (HWND h = ventanita()) PostMessageW(h, WM_APP + 1, 0, 0); }
static void arrancaVentana(const std::wstring& extra) {            // la ventana vive en un proceso aparte que se cierra solo al rato: en reposo el dock casi no gasta
  if (lanzado && GetTickCount() - lanzado < 3000) return; wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH); std::wstring c = std::wstring(L"\"") + exe + L"\" --ventana" + extra; STARTUPINFOW si{sizeof si}; si.dwFlags = STARTF_FORCEOFFFEEDBACK; PROCESS_INFORMATION pi;
  if (CreateProcessW(exe, &c[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) { lanzado = GetTickCount() | 1; AllowSetForegroundWindow(pi.dwProcessId); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); }
}
static void calienta() { if (HWND v = ventanita()) PostMessageW(v, WM_APP + 9, 0, 0); else arrancaVentana(L""); }      // al acercar el raton, se va preparando
static void pideAhora() {
  if (abierta.empty()) return; int i = -1; for (int k = 0; k < secciones(); k++) if (bot[k].name == abierta) i = k; if (i < 0) return; int x = X + (int)(reposoX(i) + .5f), y = Y + px(ALTO + 10);
  if (HWND v = ventanita()) { DWORD p = 0; GetWindowThreadProcessId(v, &p); AllowSetForegroundWindow(p); PostMessageW(v, WM_APP + 10, MAKEWPARAM(i, nped & 0xFFFF), MAKELPARAM(x, y)); lanzado = 0; return; } else arrancaVentana(L""); SetTimer(wnd, 4, 30, nullptr);      // aun no estaba lista: se insiste
}
static void sacaTarjeta(Tarjeta& t, int centro) {            // centro: donde apunta, en la pantalla
  int sw = GetSystemMetrics(SM_CXSCREEN), g = (int)(MG * Sd); t.l.X = std::max(8 - g, std::min(sw - t.l.W + g - 8, centro - t.l.W / 2)); t.l.Y = Y + px(ALTO + 12) - g; t.abierta = true; t.lejos = 0; t.sucia = true; t.sobre = t.coge = -1; SetTimer(wnd, 11, 30, nullptr); mueve();
}
static void cierraTarjetas(Tarjeta* menos = nullptr) { for (Tarjeta* t : TODAS) if (t != menos && t->abierta) { t->abierta = false; if (t->coge >= 0) ReleaseCapture(); t->coge = -1; mueve(); } }
static void abreMusica() { if (tMus.abierta) return; cierraVentanita(); cierraTarjetas(); nuevaCancion(); sacaTarjeta(tMus, X + (int)(lejosIzq - margenB()) + (int)(170 * Sd)); }
static void abreTiempo() { if (tTie.abierta) return; cierraVentanita(); cierraTarjetas(); sacaTarjeta(tTie, X + (int)(lejosDer + margenB()) - (int)(180 * Sd)); }
static void abreApariencia() { float s, v; aHsv(est.color, hh, s, v); cierraVentanita(); cierraTarjetas(); GetAsyncKeyState(VK_LBUTTON); GetAsyncKeyState(VK_RBUTTON); sacaTarjeta(tApa, X + (int)((lejosIzq + lejosDer) / 2)); }
static void abre(int i) { if (i == MUS) return abreMusica(); if (i == TIE) return abreTiempo(); if (i < 0 || i >= secciones() || bot[i].name == abierta) return; cierraTarjetas(); abierta = bot[i].name; nped++; mueve(); pideAhora(); }

// ---- Altura: justo encima del escritorio y por debajo de todo lo demas
static bool esEscritorio(HWND h) { wchar_t c[64] = L""; GetClassNameW(GetAncestor(h, GA_ROOT), c, 64); return !wcscmp(c, L"Progman") || !wcscmp(c, L"WorkerW"); }
static HWND escritorio() { HWND d = nullptr; EnumWindows([](HWND h, LPARAM l) -> BOOL { if (!FindWindowExW(h, nullptr, L"SHELLDLL_DefView", nullptr)) return TRUE; *(HWND*)l = h; return FALSE; }, (LPARAM)&d); return d ? d : GetShellWindow(); }
static void alFondo() {            // (lo mas abajo del todo no vale: en Windows 11 quedaria detras de la capa de iconos y no notaria el raton)
  const UINT F = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE; HWND d = escritorio(), q = d ? GetWindow(d, GW_HWNDPREV) : nullptr; bool alto = GetWindowLongW(wnd, GWL_EXSTYLE) & WS_EX_TOPMOST;
  if (!d) { SetWindowPos(wnd, HWND_BOTTOM, 0, 0, 0, 0, F); return; } if (q == wnd) { if (!alto) return; q = nullptr; }
  if (q && !(GetWindowLongW(q, GWL_EXSTYLE) & WS_EX_TOPMOST)) SetWindowPos(wnd, q, 0, 0, 0, 0, F);      // directo a su sitio, sin pasar ni un instante por delante de lo que tengas abierto
  else if (alto || q) SetWindowPos(wnd, HWND_NOTOPMOST, 0, 0, 0, 0, F);
}
// Un juego o un programa llena la pantalla del dock? Entonces el dock se esconde del todo: ni se ve, ni se abre, ni estorba.
static bool llena(HWND h, const RECT& m) { RECT r; return GetWindowRect(h, &r) && r.left <= m.left + 2 && r.top <= m.top + 2 && r.right >= m.right - 2 && r.bottom >= m.bottom - 2; }
static bool tapado() {
  struct B { HWND d, f; RECT m; bool si; } b{escritorio(), GetForegroundWindow(), {}, false}; MONITORINFO mi{sizeof mi}; GetMonitorInfoW(MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY), &mi); b.m = mi.rcWork;
  EnumWindows([](HWND h, LPARAM l) -> BOOL {            // de delante hacia atras, hasta llegar al escritorio
    B& b = *(B*)l; if (h == b.d) return FALSE; if (!IsWindowVisible(h) || IsIconic(h) || !llena(h, b.m)) return TRUE; DWORD p = 0; GetWindowThreadProcessId(h, &p); if (p == GetCurrentProcessId() || esEscritorio(h)) return TRUE;
    LONG e = GetWindowLongW(h, GWL_EXSTYLE); if (e & WS_EX_TRANSPARENT) return TRUE; if (h != b.f && (e & (WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE))) return TRUE;      // capas invisibles (NVIDIA y parecidos) no cuentan
    wchar_t c[64] = L""; GetClassNameW(h, c, 64); if (!wcscmp(c, CLS)) return TRUE; DWORD oculta = 0; if (SUCCEEDED(DwmGetWindowAttribute(h, 14, &oculta, sizeof oculta)) && oculta) return TRUE; b.si = true; return FALSE; }, (LPARAM)&b);
  return b.si;
}
static void capaZ() {
  if (!arrastre && moviendo < 0) { bool t = tapado(), v = IsWindowVisible(wnd); if (t) { subida = false; if (v) { if (!abierta.empty()) cierraVentanita(); cierraTarjetas(); ShowWindow(wnd, SW_HIDE); for (Tarjeta* q : TODAS) { q->ab = 0; ponTarjeta(*q); } SetTimer(wnd, 9, 3000, nullptr); musOculta = tieOculto = true; ritmo(); } alFondo(); return; } if (!v) { SetTimer(wnd, 9, 1000, nullptr); musOculta = tieOculto = false; SetEvent(despierta); SetEvent(evTie); alFondo(); ShowWindow(wnd, SW_SHOWNOACTIVATE); mueve(); } }
  HWND f = GetForegroundWindow(); wchar_t c[64] = L""; GetClassNameW(f, c, 64);
  if (!f || f == wnd || !wcscmp(c, CLS) || !wcscmp(c, L"LanzadorEditor") || !wcscmp(c, L"DockMusica") || !wcscmp(c, L"DockApariencia") || !wcscmp(c, L"DockTiempo") || !wcscmp(c, L"Shell_TrayWnd") || !wcscmp(c, L"Shell_SecondaryTrayWnd")) return;
  bool sube = esEscritorio(f) && (subida || esEscritorio(WindowFromPoint({X + W / 2, Y + px(4)})));      // Windows+D: el escritorio sube por delante de todo, y el dock con el
  if (!sube) { subida = false; alFondo(); return; } if (subida) return; subida = true; SetWindowPos(wnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}
static void CALLBACK foco(HWINEVENTHOOK, DWORD, HWND, LONG, LONG, DWORD, DWORD) { SetTimer(wnd, 5, 60, nullptr); }
static void sitio() { int sw = GetSystemMetrics(SM_CXSCREEN); X = (bCentro ? bCentro : sw / 2) - W / 2; X = std::max(-px(80), std::min(sw - W + px(80), X)); Y = 0; if (!subida) alFondo(); }

// ---- Ajustes de Windows que el dock enciende y apaga
static const wchar_t* RUN = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"; static const wchar_t* RUNV = L"Dock";
static bool arranca() { DWORD n = 0; return RegGetValueW(HKEY_CURRENT_USER, RUN, RUNV, RRF_RT_REG_SZ, nullptr, nullptr, &n) == ERROR_SUCCESS; }
static void ponArranque(bool si) { wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH); std::wstring v = std::wstring(L"\"") + exe + L"\" --dock"; if (si) RegSetKeyValueW(HKEY_CURRENT_USER, RUN, RUNV, REG_SZ, v.c_str(), (DWORD)(v.size() + 1) * 2); else RegDeleteKeyValueW(HKEY_CURRENT_USER, RUN, RUNV); }
static void papeleraDeWindows(bool ver) {            // el icono suelto del escritorio: sobra, porque ya esta en el dock
  DWORD v = !ver, a = 0, n = sizeof a; const wchar_t* K = L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\HideDesktopIcons\\NewStartPanel"; const wchar_t* G = L"{645FF040-5081-101B-9F08-00AA002F954E}";
  RegGetValueW(HKEY_CURRENT_USER, K, G, RRF_RT_REG_DWORD, nullptr, &a, &n); if (a == v) return; RegSetKeyValueW(HKEY_CURRENT_USER, K, G, REG_DWORD, &v, sizeof v); SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST | SHCNF_FLUSH, nullptr, nullptr);
}

// ---- Secciones
static bool reservado(const std::wstring& n) { for (const wchar_t* r : {L"Iconos", L"Copia", L"Fondos", L"Papelera", L"Codigo"}) if (!_wcsicmp(n.c_str(), r)) return true; return false; }
static std::wstring nombreLibre(std::wstring n, int salvo = -1) { std::wstring b = n; for (int k = 2;; k++) { bool ya = reservado(n); for (int i = 0; i < secciones(); i++) ya |= i != salvo && !_wcsicmp(bot[i].name.c_str(), n.c_str()); if (!ya) return n; n = b + L" " + std::to_wstring(k); } }
static void mete1(Boton b, int en) { bot.insert(bot.begin() + en, b); lienzoBarra(); sitio(); mueve(); }
static int nueva(const std::wstring& n, const std::wstring& icono) { CreateDirectoryW((dir + L"\\" + n).c_str(), nullptr); pon(L"iconos", n, icono); int i = secciones(); mete1({n, ico(iconoDe(n)), 0, 0, 0, 0, 0, ahora()}, i); guarda(); return i; }
static std::wstring iconoRel(const std::wstring& n) { std::wstring b = dir + L"\\Iconos\\", p = iconoDe(n); return dentroDe(p, dir + L"\\Iconos") ? p.substr(b.size()) : L""; }
static void editaSec(int i) {
  Editor e; e.titulo = L"Editar secci\u00f3n"; e.nombre = bot[i].name; e.icono = iconoRel(bot[i].name); e.conIconos = true; if (!edita(nullptr, e)) return; std::wstring v = bot[i].name, n = nombreLibre(e.nombre, i);
  if (n != v) { std::wstring d = dir + L"\\" + n; if (_wcsicmp(n.c_str(), v.c_str()) && exists(d)) { MessageBoxW(nullptr, (L"Ya hay una carpeta llamada \u00ab" + n + L"\u00bb dentro de la del dock. Elige otro nombre.").c_str(), L"Dock", MB_ICONINFORMATION); return; } if (enlazada(v)) { pon(L"destinos", n, lee(L"destinos", v, L"")); WritePrivateProfileStringW(L"destinos", v.c_str(), nullptr, ajustes().c_str()); MoveFileW((dir + L"\\" + v).c_str(), d.c_str()); } else if (!MoveFileW(rutaSec(i).c_str(), d.c_str())) { MessageBoxW(nullptr, L"No se ha podido cambiar el nombre: hay algo de esa secci\u00f3n abierto.", L"Dock", MB_ICONINFORMATION); return; } if (lee(L"dock", L"caratulas", L"Juegos") == v) pon(L"dock", L"caratulas", n); WritePrivateProfileStringW(L"iconos", v.c_str(), nullptr, ajustes().c_str()); bot[i].name = n; }
  pon(L"iconos", n, e.icono); delete bot[i].icon; bot[i].icon = ico(iconoDe(n)); bot[i].salto = ahora(); guarda(); mueve();
}
static void enlaza(int i, const std::wstring& a) {            // que la seccion ensene una carpeta de verdad; vacio = la suya propia
  if (a.empty()) WritePrivateProfileStringW(L"destinos", bot[i].name.c_str(), nullptr, ajustes().c_str()); else pon(L"destinos", bot[i].name, a); bot[i].salto = ahora(); mueve();
}
static void eligeCarpeta(int i) {
  IFileDialog* f = nullptr; if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f)))) return; DWORD o = 0; f->GetOptions(&o); f->SetOptions(o | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM); f->SetTitle((L"Carpeta que ense\u00f1ar\u00e1 \u00ab" + bot[i].name + L"\u00bb").c_str());
  IShellItem* it = nullptr; PWSTR p = nullptr; if (SUCCEEDED(f->Show(nullptr)) && SUCCEEDED(f->GetResult(&it))) { if (SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &p)) && p) { if (std::wstring(p).size() > 3) enlaza(i, p); CoTaskMemFree(p); } it->Release(); } f->Release();
}
static void nuevaSec() { Editor e; e.titulo = L"Nueva secci\u00f3n"; e.conIconos = true; e.icono = L"galeria\\estrella.ico"; if (edita(nullptr, e)) nueva(nombreLibre(e.nombre), e.icono); }
static void quitaSec(int i) {
  if (MessageBoxW(nullptr, (L"\u00bfQuitar \u00ab" + bot[i].name + L"\u00bb del dock?\n\nNo se borra nada: su carpeta sigue en " + rutaSec(i) + L". Si creas otra secci\u00f3n con el mismo nombre, vuelve con todo dentro.").c_str(), L"Dock", MB_OKCANCEL | MB_ICONQUESTION | MB_TOPMOST) != IDOK) return;
  delete bot[i].icon; bot.erase(bot.begin() + i); sobre = -1; cierraVentanita(); guarda(); lienzoBarra(); sitio(); mueve();
}
static void avisaVentana() { if (HWND v = ventanita()) PostMessageW(v, WM_APP + 11, 0, 0); }
static void repinta(bool iconos) { ponAcento(); if (iconos) { for (int i = 0; i < secciones(); i++) { delete bot[i].icon; bot[i].icon = ico(iconoDe(bot[i].name)); } std::wstring b = dir + L"\\Iconos\\"; for (int i = 0; i < 2; i++) { delete papel[i]; papel[i] = ico(b + (i ? L"papelera-llena.ico" : L"papelera-vacia.ico")); } bot.back().icon = papel[lleno]; delete mas.icon; mas.icon = ico(b + L"galeria\\mas.ico"); if (!arte) hazDisco(); } tApa.sucia = tMus.sucia = tTie.sucia = true; capas = false; mueve(); }
static void rehaz() { S = Sd * est.v[V_TAMANO] / 100.f; formatos(fmtA, S); lienzoBarra(); sitio(); hazDisco(); repinta(true); }      // otro tamano, o con y sin nombres
static void tamano(int t) { est.v[V_TAMANO] = t; guardaEstilo(); rehaz(); }
// Cambios desde la tarjeta: se ven al momento y se guardan al soltar el raton
static void ajusta(int id, float fx) {
  if (id == Z_TONO) { hh = std::min(.9999f, lim(fx)); est.color = deHsv(hh, .7f, 1); repinta(true); } else if (id == Z_VALOR + V_BARRA) { transparencia((int)(lim(fx) * 100 + .5f)); repinta(false); }
  else if (id >= Z_VALOR && id < Z_VALOR + NV) { int i = id - Z_VALOR; est.v[i] = VMIN[i] + (int)(lim(fx) * (VMAX[i] - VMIN[i]) + .5f); if (i == V_TAMANO) tApa.sucia = true, mueve(); else repinta(false); }
}
static void termina(int id, bool color = false) { guardaEstilo(); avisaVentana(); if (id == Z_VALOR + V_TAMANO) rehaz(); aplicaFondo(); if (est.t[T_WINDOWS] && (id == Z_TONO || color)) { colorWindows(); SetTimer(wnd, 30, 1800, nullptr); } }
static void cambiaLugar() { cierraTarjetas(); Editor e; e.titulo = L"\u00bfDe qu\u00e9 pueblo o ciudad?"; e.nombre = lugar; if (!edita(nullptr, e) || e.nombre.empty() || e.nombre == lugar) return; EnterCriticalSection(&csTie); buscaLugar = e.nombre; LeaveCriticalSection(&csTie); SetEvent(evTie); }
static void pulsaTie(int id) { if (id == Z_LUGAR) PostMessageW(wnd, WM_APP + 23, 0, 0); }
static void pulsaApa(int id) {
  if (id == Z_CERRAR) return cierraTarjetas();
  if (id >= Z_MUESTRA && id < Z_MUESTRA + 6) { float s, v; est.color = MUESTRAS[id - Z_MUESTRA]; aHsv(est.color, hh, s, v); repinta(true); } else if (id == Z_DISCO || id == Z_DOCK) { est.t[T_DISCO] = id == Z_DISCO; repinta(false); } else if (id == Z_DISCRETO || id == Z_VIVO) { est.t[T_CIELO] = id == Z_VIVO; repinta(false); }
  else if (id >= Z_EFECTO && id < Z_EFECTO + NT) { int i = id - Z_EFECTO; est.t[i] = !est.t[i]; if (i == T_VINILO) hazDisco(); if (i == T_TIEMPO) SetEvent(evTie); if (i == T_NOMBRES) rehaz(); else repinta(false); } else return; termina(-1, (id >= Z_MUESTRA && id < Z_MUESTRA + 6) || id == Z_EFECTO + T_WINDOWS);
}
static void abreSpotifast() { AllowSetForegroundWindow(ASFW_ANY); cierraTarjetas(); mandaMus(SACA); }
static LRESULT CALLBACK procTarjeta(HWND h, UINT m, WPARAM w, LPARAM l) {
  Tarjeta& t = h == tMus.h ? tMus : h == tTie.h ? tTie : tApa; bool mu = &t == &tMus, ti = &t == &tTie; int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l); auto frac = [&](int id, float& a, float& b) { RectF r = zona(t, id); float e = id >= Z_VALOR ? 6 * Sd : id == Z_TONO ? 10 * Sd : 0; a = (x - r.X - e) / std::max(1.f, r.Width - 2 * e); b = (y - r.Y) / std::max(1.f, r.Height); };
  switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_SETCURSOR: SetCursor(LoadCursorW(nullptr, t.sobre >= 0 ? (LPCWSTR)IDC_HAND : (LPCWSTR)IDC_ARROW)); return TRUE;
    case WM_MOUSEMOVE: if (!t.abierta) return 0; if (t.coge >= 0) { float a, b; frac(t.coge, a, b); if (mu) { saltaA = (INT64)(lim(a) * mus.dura); t.sucia = true; mueve(); } else ajusta(t.coge, a); return 0; } { int k = toca(t, x, y); if (k != t.sobre) { t.sobre = k; t.sucia = true; mueve(); } } return 0;
    case WM_LBUTTONDOWN: { int k = toca(t, x, y); if (k < 0) return 0; if (mu ? k == SALTA : ti ? false : k == Z_TONO || (k >= Z_VALOR && k < Z_VALOR + NV)) { t.coge = k; SetCapture(h); float a, b; frac(k, a, b); if (mu) { saltaA = (INT64)(lim(a) * mus.dura); t.sucia = true; mueve(); } else ajusta(k, a); } return 0; }
    case WM_LBUTTONUP: { int c = t.coge; if (c >= 0) { t.coge = -1; ReleaseCapture(); if (mu) { mus.pos = saltaA; mus.at = reloj(); mandaMus(SALTA); t.sucia = true; mueve(); } else termina(c); return 0; } int k = toca(t, x, y); if (k < 0) return 0; if (mu) { if (k == PAUSA) { mus.pos = (INT64)posMus(); mus.at = reloj(); if (mus.on) mus.va = !mus.va; } if (k == SACA) abreSpotifast(); else if (k != SALTA) mandaMus(k); t.sucia = true; mueve(); } else if (ti) pulsaTie(k); else pulsaApa(k); return 0; }
    case WM_CAPTURECHANGED: if (t.coge >= 0 && (HWND)l != h) t.coge = -1; return 0;
  }
  return DefWindowProcW(h, m, w, l);
}
static void cercaDeTarjetas() {            // se cierran solas al alejar el raton
  POINT c; GetCursorPos(&c); bool alguna = false;
  for (Tarjeta* t : TODAS) { if (!t->abierta) { alguna |= t->ab > 0; continue; } alguna = true; int g = (int)((MG - 12) * Sd); RECT r{t->l.X + g, Y + px(ALTO) - 2, t->l.X + t->l.W - g, t->l.Y + t->l.H - g - (int)(t->quita * Sd)}; int bx = X + (int)pIzq; bool arriba = c.y >= 0 && c.y < Y + px(ALTO + 9) && (t == &tTie ? c.x > X + pDer && c.x < X + lejosDer + margenB() : c.x < bx && c.x > X + lejosIzq - margenB());
    if (t->sobre >= 0 && t->coge < 0 && !PtInRect(&r, c)) { t->sobre = -1; t->sucia = true; mueve(); } if (t == &tApa) { bool pulsa = ((GetAsyncKeyState(VK_LBUTTON) | GetAsyncKeyState(VK_RBUTTON)) & 0x8001) != 0; if (pulsa && t->coge < 0 && !PtInRect(&r, c)) cierraTarjetas(); continue; }      // Apariencia se queda hasta que pulses fuera
    if (t->coge >= 0 || PtInRect(&r, c) || arriba) t->lejos = 0; else if (!t->lejos) t->lejos = GetTickCount() | 1; else if (GetTickCount() - t->lejos > 260) cierraTarjetas(&tApa); if (t == &tTie && t->abierta && est.t[T_CIELO] && est.t[T_CLIMA]) { static DWORD u = 0; if (GetTickCount() - u >= pasoClima(cieloAhora())) { u = GetTickCount(); if (ola) t->sucia = true; else { pintaTiempo(); ponTarjeta(*t); } } } }
  static DWORD seg = 0; if (tMus.abierta && mus.va && GetTickCount() - seg > 300) { seg = GetTickCount(); tMus.sucia = true; mueve(); } if (!alguna) KillTimer(wnd, 11);
}

// ---- Arrastrar cosas encima
static int enPunto(int x, int y) { if (y < 0 || y > px(ALTO + 9)) return -1; float P = (float)px(PASO), r = x - inicio(); int n = secciones(); if (r < -px(8) && ex > .5f) return r > -px(26) - anchoMus() ? MUS : -1; if (r < -px(18)) return -1; if (r < 0) return 0; if (r < P * n) return (int)(r / P); r -= P * n; if (mas.ancho > .3f && r < P * mas.ancho) return MAS; r -= P * mas.ancho; if (te > .5f && r > P + px(4)) return r < P + px(26) + anchoTie() ? TIE : -1; return r < P + px(18) ? n : -1; }
// Se mira donde esta el raton de verdad, no los avisos de Windows de "ha entrado / ha salido", que se lian cuando otra ventana pasa por encima.
static bool enBarra(POINT c) { if (c.y < 0 || c.y > Y + px(ALTO + 9) || c.x < X + lejosIzq - 20 * S || c.x > X + lejosDer + 20 * S) return false; HWND q = GetAncestor(WindowFromPoint(c), GA_ROOT); return q == wnd || q == ventanita(); }
static void atiende(int x, int y) {
  int k = enPunto(x, y); ratonX = (float)x; if (k != sobre) { sobre = k; KillTimer(wnd, 2); if (k >= 0 && pulsado < 0) SetTimer(wnd, 2, abierta.empty() ? 120 : 85, nullptr); } mueve();
}
static void mira() {
  POINT c; GetCursorPos(&c); if (arrastre || moviendo >= 0) return; bool d = enBarra(c); if (d) { int x = c.x - X; if (!dentro || (float)x != ratonX || sobre < 0) { dentro = true; atiende(x, c.y - Y); } }
  else if (GetCapture() != wnd) { dentro = false; sobre = -1; KillTimer(wnd, 2); KillTimer(wnd, 10); mueve(); }
}
static std::wstring encimaBarra(POINT p, bool fuera) {
  int k = fuera ? -1 : enPunto(p.x, p.y); if (k >= MUS) k = -1; bool a = !fuera; if (a) ratonX = (float)p.x; if (a != arrastre) { arrastre = a; if (a) calienta(); else { dentro = false; sobre = -1; } SetTimer(wnd, 7, 400, nullptr); }
  if (k != hueco) { hueco = k; KillTimer(wnd, 6); if (k >= 0 && k < secciones()) SetTimer(wnd, 6, 520, nullptr); } mueve();
  return k < 0 ? L"" : k == MAS ? L"una secci\u00f3n nueva" : k == secciones() ? L"!Papelera" : bot[k].name;
}
static bool sueltaBarra(POINT p, IDataObject* d) {
  int k = enPunto(p.x, p.y); KillTimer(wnd, 6); if (k < 0 || k >= MUS) return false;
  if (k == secciones()) { static std::vector<std::wstring> v; v = rutas(d); if (v.empty()) return false; PostMessageW(wnd, WM_APP + 4, 0, (LPARAM)&v); return true; }
  if (k == MAS) { int i = nueva(nombreLibre(L"Nueva"), L"galeria\\estrella.ico"); mete(rutaSec(i), d); cierraVentanita(); PostMessageW(wnd, WM_APP + 3, i, 0); return true; }
  int n = mete(rutaSec(k), d); if (!n) return false; bot[k].salto = ahora(); mueve(); if (HWND h = ventanita()) if (bot[k].name == abierta) PostMessageW(h, WM_APP + 2, 0, 0); return true;
}

static void menuBarra(HWND h) {
  int i = sobre; bool s = i >= 0 && i < secciones(), pp = i == secciones(); HMENU q = CreatePopupMenu(), c = CreatePopupMenu();
  if (s) { AppendMenuW(q, MF_STRING, 1, L"Cambiar nombre e icono\u2026"); std::wstring d = lee(L"destinos", bot[i].name, L""); bool otra = !d.empty(); AppendMenuW(c, MF_STRING | (d.empty() ? MF_CHECKED : 0), 300, L"La suya propia (accesos)"); AppendMenuW(c, MF_SEPARATOR, 0, nullptr); for (int k = 0; k < 5; k++) { if (d == CON[k].marca) otra = false; AppendMenuW(c, MF_STRING | (d == CON[k].marca ? MF_CHECKED : 0), 301 + k, CON[k].nombre); } AppendMenuW(c, MF_SEPARATOR, 0, nullptr); AppendMenuW(c, MF_STRING | (otra ? MF_CHECKED : 0), 310, otra ? (L"Otra: " + d).c_str() : L"Otra carpeta\u2026"); AppendMenuW(q, MF_POPUP, (UINT_PTR)c, L"Carpeta que ense\u00f1a"); AppendMenuW(q, MF_STRING, 2, L"Abrir en el Explorador"); AppendMenuW(q, MF_STRING, 3, L"Quitar del dock"); AppendMenuW(q, MF_SEPARATOR, 0, nullptr); }
  if (pp) { AppendMenuW(q, MF_STRING, 4, L"Abrir la Papelera"); AppendMenuW(q, lleno ? MF_STRING : MF_GRAYED, 5, L"Vaciar la Papelera\u2026"); AppendMenuW(q, MF_SEPARATOR, 0, nullptr); }
  AppendMenuW(q, MF_STRING, 9, L"Apariencia\u2026"); AppendMenuW(q, MF_STRING, 6, L"Nueva secci\u00f3n\u2026"); AppendMenuW(q, MF_STRING | (arranca() ? MF_CHECKED : 0), 7, L"Arrancar con Windows"); AppendMenuW(q, MF_SEPARATOR, 0, nullptr); AppendMenuW(q, MF_STRING, 8, L"Cerrar el dock");
  POINT pt; GetCursorPos(&pt); cierraVentanita(); cierraTarjetas(); KillTimer(h, 2); SetForegroundWindow(h); int r = TrackPopupMenu(q, TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, 0, h, nullptr); PostMessageW(h, WM_NULL, 0, 0); DestroyMenu(q); if (!s) DestroyMenu(c);
  sobre = -1; dentro = false; mueve();
  if (r == 1) editaSec(i); else if (r == 2) ShellExecuteW(nullptr, L"open", rutaSec(i).c_str(), nullptr, nullptr, SW_SHOWNORMAL); else if (r == 3) quitaSec(i); else if (r == 4) ShellExecuteW(nullptr, L"open", L"shell:RecycleBinFolder", nullptr, nullptr, SW_SHOWNORMAL);
  else if (r == 5) SHEmptyRecycleBinW(nullptr, nullptr, 0); else if (r == 6) nuevaSec(); else if (r == 7) ponArranque(!arranca()); else if (r == 9) abreApariencia(); else if (r == 8) { papeleraDeWindows(true); DestroyWindow(h); } else if (r == 300) enlaza(i, L""); else if (r == 310) eligeCarpeta(i); else if (r > 300) enlaza(i, CON[r - 301].marca);
}
static LRESULT CALLBACK procBarra(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_TIMER:
      if (w == 2) { KillTimer(h, 2); if (!tApa.abierta && sobre >= 0 && pulsado < 0 && GetAsyncKeyState(VK_LBUTTON) >= 0) { if (sobre < secciones() || sobre >= MUS) abre(sobre); else { if (!abierta.empty()) cierraVentanita(); cierraTarjetas(); } } }
      else if (w == 4) { KillTimer(h, 4); pideAhora(); }
      else if (w == 30) { KillTimer(h, 30); if (est.t[T_WINDOWS] && !revisaCarpetas()) SetTimer(h, 30, 20000, nullptr); }      // carpetas a juego: solo con "Color de Windows a juego" encendido
      else if (w == 10) mira();
      else if (w == 11) cercaDeTarjetas();
      else if (w == 20) { if (!ola) pintaBarra(); ritmo(); }
      else if (w == 5) { KillTimer(h, 5); capaZ(); }
      else if (w == 9) { capaZ(); static double u = 0; if (hayTiempo() && IsWindowVisible(h) && ahora() - u > 60000) { u = ahora(); capas = false; tTie.sucia = true; mueve(); } }
      else if (w == 6) { KillTimer(h, 6); if (hueco >= 0 && hueco < secciones()) abre(hueco); }
      else if (w == 7) { KillTimer(h, 7); if (arrastre) { if (GetAsyncKeyState(VK_LBUTTON) >= 0 && GetAsyncKeyState(VK_RBUTTON) >= 0) { arrastre = false; hueco = -1; mueve(); } else SetTimer(h, 7, 400, nullptr); } bool v = papelera(); if (v != lleno) { lleno = v; bot.back().icon = papel[v]; bot.back().salto = ahora(); mueve(); } }
      else if (w == 8) { KillTimer(h, 8); if (!ola) SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1); }
      return 0;
    case WM_MOUSEMOVE: {
      if (!dentro) { dentro = true; SetTimer(h, 10, 15, nullptr); SetTimer(h, 7, 10, nullptr); calienta(); } int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
      if (pulsado >= 0 && pulsado < secciones() && moviendo < 0 && std::abs(x - pulsaX) > px(9)) { moviendo = pulsado; KillTimer(h, 2); cierraVentanita(); cierraTarjetas(); mueve(); }
      if (moviendo >= 0) {            // recolocar una seccion arrastrandola: las demas se apartan
        float P = (float)px(PASO), b0 = inicio(); int d = std::max(0, std::min(secciones() - 1, (int)((x - b0) / P)));
        while (d != moviendo) { int n = moviendo + (d > moviendo ? 1 : -1); std::swap(bot[n], bot[moviendo]); bot[moviendo].dx += (n > moviendo ? P : -P); moviendo = n; }
        bot[moviendo].dx = x - (b0 + P * (moviendo + .5f)); mueve(); return 0;
      }
      atiende(x, y); return 0; }
    case WM_APP + 6: if ((UINT)w == (nped & 0xFFFF) && !abierta.empty()) { abierta.clear(); mueve(); SetTimer(h, 8, 1500, nullptr); } return 0;      // la ventana avisa de que se ha cerrado
    case WM_SETCURSOR: SetCursor(LoadCursorW(nullptr, sobre >= 0 ? (LPCWSTR)IDC_HAND : (LPCWSTR)IDC_ARROW)); return TRUE;
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_LBUTTONDOWN: pulsado = enPunto(GET_X_LPARAM(l), GET_Y_LPARAM(l)); pulsaX = GET_X_LPARAM(l); SetCapture(h); return 0;
    case WM_CAPTURECHANGED: if (moviendo >= 0) { moviendo = -1; guarda(); mueve(); } pulsado = -1; return 0;
    case WM_LBUTTONUP: { bool mov = moviendo >= 0; int k = pulsado; ReleaseCapture(); KillTimer(h, 2); if (mov || k < 0 || k != enPunto(GET_X_LPARAM(l), GET_Y_LPARAM(l))) return 0;
      if (k == secciones()) { bot[k].salto = ahora(); mueve(); ShellExecuteW(nullptr, L"open", L"shell:RecycleBinFolder", nullptr, nullptr, SW_SHOWNORMAL); } else if (k == MUS) abreSpotifast(); else abre(k); return 0; }
    case WM_RBUTTONUP: menuBarra(h); return 0;
    case WM_APP + 20: nuevaCancion(); mueve(); return 0;      // ha cambiado lo que suena
    case WM_APP + 21: { EnterCriticalSection(&csTie); tie = tieNuevo; LeaveCriticalSection(&csTie); lugar = lee(L"tiempo", L"lugar", L"Madrid"); capas = false; tTie.sucia = true; mueve(); return 0; }      // tiempo nuevo
    case WM_APP + 22: MessageBoxW(nullptr, w ? L"No he podido conectar para buscar ese sitio. Prueba otra vez en un rato." : L"No encuentro ese sitio. Prueba a escribirlo de otra forma, o con el pueblo grande m\u00e1s cercano.", L"Dock", MB_ICONINFORMATION | MB_TOPMOST); return 0;
    case WM_APP + 23: cambiaLugar(); return 0;
    case WM_APP + 3: editaSec((int)w); return 0;
    case WM_APP + 4: aLaPapelera(h, *(std::vector<std::wstring>*)l); SetTimer(h, 7, 300, nullptr); if (HWND v = ventanita()) PostMessageW(v, WM_APP + 2, 0, 0); return 0;
    case WM_SETTINGCHANGE: if (l && !wcscmp((const wchar_t*)l, L"ImmersiveColorSet")) SetTimer(h, 30, 1800, nullptr); break;      // espera a que termines de elegir
    case WM_DISPLAYCHANGE: sitio(); mueve(); return 0;
    case WM_CLOSE: DestroyWindow(h); return 0;
    case WM_DESTROY: if (HWND v = ventanita()) PostMessageW(v, WM_CLOSE, 0, 0); RevokeDragDrop(h); PostQuitMessage(0); return 0;
  }
  return DefWindowProcW(h, m, w, l);
}
static int barra(HINSTANCE in) {
  if (HWND v = FindWindowW(L"DockVigia", nullptr)) PostMessageW(v, WM_CLOSE, 0, 0);      // el dock de antes
  if (HWND v = FindWindowW(CLS, nullptr)) PostMessageW(v, WM_CLOSE, 0, 0); if (HWND v = FindWindowW(BAR, nullptr)) { PostMessageW(v, WM_CLOSE, 0, 0); for (int i = 0; i < 40 && IsWindow(v); i++) Sleep(50); if (IsWindow(v)) return 0; }      // iniciarlo otra vez lo reinicia
  OleInitialize(nullptr); GdiplusStartupInput gi; ULONG_PTR tok; GdiplusStartup(&tok, &gi, nullptr); menusOscuros(); if (arranca()) ponArranque(true);
  bCentro = _wtoi(lee(L"dock", L"centro", L"0").c_str()); conPanel = lee(L"dock", L"panel", L"1") != L"0";
  WNDCLASSW c{}; c.lpfnWndProc = procBarra; c.hInstance = in; c.lpszClassName = BAR; RegisterClassW(&c);
  wnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, BAR, L"Dock", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, in, nullptr); Sd = GetDpiForWindow(wnd) / 96.f; S = Sd * est.v[V_TAMANO] / 100.f;
  { std::wstring l; bool esta = false; for (auto& n : trozos(lee(L"dock", L"carpetas", L"Juegos,Tiendas,Herramientas,Archivos"))) if (n == L"Apariencia") esta = true; else l += (l.empty() ? L"" : L",") + n; if (esta) pon(L"dock", L"carpetas", l); if (lee(APA, L"fondo", L"").empty()) pon(APA, L"fondo", std::to_wstring(ROJO)); }      // en la version anterior era un icono mas
  std::wstring ic = dir + L"\\Iconos\\"; for (auto& n : trozos(lee(L"dock", L"carpetas", L"Juegos,Tiendas,Herramientas,Archivos"))) { if (!enlazada(n)) CreateDirectoryW((dir + L"\\" + n).c_str(), nullptr); bot.push_back({n, ico(iconoDe(n)), 0, 1, 0, 0, 0, 0}); }
  papel[0] = ico(ic + L"papelera-vacia.ico"); papel[1] = ico(ic + L"papelera-llena.ico"); lleno = papelera(); bot.push_back({L"Papelera", papel[lleno], 0, 1, 0, 0, 0, 0}); mas.icon = ico(ic + L"galeria\\mas.ico");
  initText(); formatos(fmtB, Sd); creaTarjeta(tMus, L"DockMusica", procTarjeta, 340, 170); creaTarjeta(tApa, L"DockApariencia", procTarjeta, 360, 644); creaTarjeta(tTie, L"DockTiempo", procTarjeta, 360, 234); lienzoBarra(); ratonX = W / 2.f; bT0 = ahora(); sitio(); pintaBarra(); ShowWindow(wnd, SW_SHOWNOACTIVATE); sitio(); mueve(); evFondo = CreateEventW(nullptr, FALSE, FALSE, nullptr); CloseHandle(CreateThread(nullptr, 0, pintorFondo, nullptr, 0, nullptr)); enciendeMusica(); InitializeCriticalSection(&csTie); evTie = CreateEventW(nullptr, FALSE, FALSE, nullptr); lugar = lee(L"tiempo", L"lugar", L"Madrid"); if (lee(L"tiempo", L"lat", L"").empty()) { pon(L"tiempo", L"lugar", L"Madrid"); pon(L"tiempo", L"lat", L"40.42"); pon(L"tiempo", L"lon", L"-3.70"); } { std::wstring q = lee(L"tiempo", L"buscar", L""); if (!q.empty()) buscaLugar = q; }      // el pueblo del instalador; se borra al encontrarlo
  CloseHandle(CreateThread(nullptr, 0, meteo, nullptr, 0, nullptr)); RegisterDragDrop(wnd, new Destino(wnd, encimaBarra, sueltaBarra)); papeleraDeWindows(lee(L"dock", L"papelera_windows", L"0") == L"1");
  latido = [] { if (!ola) return false; pasoBarra(); if (FAILED(DwmFlush())) Sleep(8); return true; };
  SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, foco, 0, 0, WINEVENT_OUTOFCONTEXT); SetTimer(wnd, 5, 300, nullptr); SetTimer(wnd, 9, 1000, nullptr); SetTimer(wnd, 30, 4000, nullptr);
  for (MSG m;;) {
    if (ola) { pasoBarra(); if (FAILED(DwmFlush())) Sleep(8); while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) return 0; TranslateMessage(&m); DispatchMessageW(&m); } }
    else { if (GetMessageW(&m, nullptr, 0, 0) <= 0) return 0; TranslateMessage(&m); DispatchMessageW(&m); }
  }
}
