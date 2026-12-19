// ==== Apariencia: colores, transparencias y efectos. Se guarda en dock.ini, apartado [apariencia]. ====
static const wchar_t* APA = L"apariencia";
enum { C_TODO, C_BARRA, C_BORDE, C_ICONOS, C_TRAS, C_VENTANAS };      // un solo color: las partes salen de el
enum { V_BARRA, V_VENTANAS, V_ICONOS, V_TRAS, V_RADIO, V_TAMANO, V_AUMENTO, V_FUERZA, NV };
enum { T_NOMBRES, T_MUSICA, T_BARRITAS, T_BRILLO, T_DISCO, T_VINILO, T_PANTALLA, T_WINDOWS, T_TIEMPO, T_CIELO, T_CLIMA, NT };      // T_DISCO: efectos del color de la caratula (si no, a juego con el dock)
struct Estilo { int color = 0xFF5A4D, v[NV] = {100, 100, 100, 23, 21, 100, 100, 52}, t[NT] = {1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1}; };
static Estilo est; static const int ROJO = 0xFF5A4D;
static const int VMIN[NV] = {0, 40, 20, 0, 0, 70, 0, 0}, VMAX[NV] = {100, 100, 100, 100, 30, 145, 150, 100};
static std::vector<int> numeros(const std::wstring& s) { std::vector<int> v; for (auto& t : trozos(s)) v.push_back(_wtoi(t.c_str())); return v; }
static void ponAcento() { int c = est.color; ACENTO = Color(255, (BYTE)(c >> 16), (BYTE)(c >> 8), (BYTE)c); }
static void transparencia(int t) { est.v[V_BARRA] = 100 - t; est.v[V_VENTANAS] = 100 - t * 6 / 10; }      // las ventanas, un poco menos: hay que leerlas
static void cargaEstilo() {
  Estilo d; est = d; auto c = numeros(lee(APA, L"colores", L"")), v = numeros(lee(APA, L"valores", L"")), t = numeros(lee(APA, L"efectos", L""));
  if (!c.empty()) est.color = c[0] & 0xFFFFFF; for (int i = 0; i < NV && i < (int)v.size(); i++) est.v[i] = std::max(VMIN[i], std::min(VMAX[i], v[i])); for (int i = 0; i < NT && i < (int)t.size(); i++) est.t[i] = t[i] != 0; est.t[T_DISCO] = lee(APA, L"color_efectos", L"disco") != L"dock"; transparencia(100 - est.v[V_BARRA]);
  est.v[V_TAMANO] = std::max(VMIN[V_TAMANO], std::min(VMAX[V_TAMANO], _wtoi(lee(L"dock", L"tamano", L"100").c_str()))); ponAcento();
}
static std::wstring lista(const int* p, int n) { std::wstring s; for (int i = 0; i < n; i++) s += (i ? L"," : L"") + std::to_wstring(p[i]); return s; }
static void guardaEstilo() { pon(APA, L"colores", std::to_wstring(est.color)); pon(APA, L"color_efectos", est.t[T_DISCO] ? L"disco" : L"dock"); pon(APA, L"valores", lista(est.v, NV)); pon(APA, L"efectos", lista(est.t, NT)); pon(L"dock", L"tamano", std::to_wstring(est.v[V_TAMANO])); }
static int mezclaC(int a, int b, float t) { int r = 0; for (int s = 16; s >= 0; s -= 8) { float x = (float)(a >> s & 255), y = (float)(b >> s & 255); r |= std::max(0, std::min(255, (int)(x + (y - x) * t + .5f))) << s; } return r; }
static int colorDe(int i) { return i == C_BARRA || i == C_VENTANAS ? mezclaC(0x100E10, est.color, .045f) : est.color; }
static Color co(int rgb, float a) { return Color((BYTE)(255 * std::max(0.f, std::min(1.f, a)) + .5f), (BYTE)(rgb >> 16), (BYTE)(rgb >> 8), (BYTE)rgb); }
static float radio(float tope) { return std::max(1.f, std::min(tope, est.v[V_RADIO] * 1.167f)); }
static void aHsv(int c, float& h, float& s, float& v) {
  float r = (c >> 16 & 255) / 255.f, g = (c >> 8 & 255) / 255.f, b = (c & 255) / 255.f, x = std::max(r, std::max(g, b)), n = std::min(r, std::min(g, b)), d = x - n; v = x; s = x > 0 ? d / x : 0; if (d <= 0) { h = 0; return; }
  h = x == r ? (g - b) / d : x == g ? 2 + (b - r) / d : 4 + (r - g) / d; h /= 6; if (h < 0) h += 1;
}
static int deHsv(float h, float s, float v) { h = (h - std::floor(h)) * 6; int r = 0; for (int k : {5, 3, 1}) { float q = std::fmod(k + h, 6.f), f = v - v * s * std::max(0.f, std::min(1.f, std::min(q, 4 - q))); r = r << 8 | (int)(std::max(0.f, std::min(1.f, f)) * 255 + .5f); } return r; }

// Los iconos del kit son un dibujo rojo sobre un cuadro oscuro: aqui se separa el dibujo, para pintarlo del color que sea.
static std::vector<BYTE> dibujo(Bitmap* b) {
  int w = b->GetWidth(), h = b->GetHeight(); std::vector<BYTE> m((size_t)w * h); BitmapData d; Rect q(0, 0, w, h); if (b->LockBits(&q, ImageLockModeRead, PixelFormat32bppARGB, &d) != Ok) return m; float r = w * .25f, in = w * .035f;
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { UINT32 p = ((UINT32*)((BYTE*)d.Scan0 + y * d.Stride))[x]; float qx = std::fabs(x + .5f - w / 2.f) - w / 2.f + r, qy = std::fabs(y + .5f - h / 2.f) - h / 2.f + r, sd = std::hypot(std::max(qx, 0.f), std::max(qy, 0.f)) + std::min(std::max(qx, qy), 0.f) - r; if (sd > -in) continue; float v = ((int)(p >> 16 & 255) - 46) / 206.f; m[(size_t)y * w + x] = (BYTE)(255 * std::max(0.f, std::min(1.f, v)) * (p >> 24) / 255 + .5f); }
  b->UnlockBits(&d); return m;
}
static Bitmap* tinta(const std::vector<BYTE>& m, int w, int h, int rgb, bool cuadro) {      // cuadro: con su fondo oscuro detras
  Bitmap* o = new Bitmap(w, h, PixelFormat32bppPARGB); BitmapData d; Rect q(0, 0, w, h); if (o->LockBits(&q, ImageLockModeWrite, PixelFormat32bppPARGB, &d) != Ok) return o; float r = w * .25f;
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { UINT32 a = m[(size_t)y * w + x], v = a << 24; int f = 0; if (cuadro) { float qx = std::fabs(x + .5f - w / 2.f) - w / 2.f + r, qy = std::fabs(y + .5f - h / 2.f) - h / 2.f + r, sd = std::hypot(std::max(qx, 0.f), std::max(qy, 0.f)) + std::min(std::max(qx, qy), 0.f) - r; f = (int)(255 * std::max(0.f, std::min(1.f, .5f - sd))); v = (UINT32)f << 24; }
    for (int s = 16; s >= 0; s -= 8) { UINT32 c = (rgb >> s & 255) * a / 255; if (cuadro) c = c * f / 255 + (UINT32)(34 * (255 - a) / 255 * f / 255); v |= c << s; } ((UINT32*)((BYTE*)d.Scan0 + y * d.Stride))[x] = v; }
  o->UnlockBits(&d); return o;
}
static Bitmap* pintaIcono(Bitmap* b) { if (!b) return b; int w = b->GetWidth(), h = b->GetHeight(); auto m = dibujo(b); delete b; return tinta(m, w, h, colorDe(C_ICONOS), true); }
