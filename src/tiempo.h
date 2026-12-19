// ==== El tiempo: datos de Open-Meteo (gratis y sin clave; solo se le mandan las coordenadas del pueblo) y el dibujo del cielo. ====
#include <ctime>
enum { SOL, CLAROS, NUBES, NIEBLA, LLUVIA, NIEVE, TORMENTA };
struct Hora { int h = 0; float t = 0; int cod = 0; bool dia = true; };
struct Tiempo { bool hay = false; float t = 0, max = 0, min = 0; int cod = 0; bool dia = true; double sale = 0, pone = 0, leido = 0; Hora h[6]; };
struct Cielo { int tipo = SOL; float fuerza = .6f; bool noche = false, alba = false; float crep = 0, sol = 1; };      // crep: 0..1 cuanto hay de amanecer o atardecer; sol: -1 bajo el horizonte .. 1 alto
static Tiempo tie, tieNuevo; static CRITICAL_SECTION csTie; static HANDLE evTie; static std::wstring lugar, buscaLugar; static volatile bool tieOculto = false;
static double ahoraU() { return (double)time(nullptr); }
static double numero(const std::string& j, const char* bloque, const char* k, double def = 0) { size_t p = j.find(std::string("\"") + bloque + "\":{"); if (p == std::string::npos) return def; p = j.find(std::string("\"") + k + "\":", p); if (p == std::string::npos) return def; return strtod(j.c_str() + p + strlen(k) + 3, nullptr); }
static std::vector<double> serie(const std::string& j, const char* bloque, const char* k) { std::vector<double> v; size_t p = j.find(std::string("\"") + bloque + "\":{"); if (p == std::string::npos) return v; p = j.find(std::string("\"") + k + "\":[", p); if (p == std::string::npos) return v; const char* c = j.c_str() + p + strlen(k) + 4; while (*c && *c != ']') { char* f; double d = strtod(c, &f); if (f == c) { if (!strncmp(c, "null", 4)) f = (char*)c + 4; else break; d = 0; } v.push_back(d); c = f; while (*c == ',' || *c == ' ') c++; } return v; }
static bool entiende(const std::string& j, Tiempo& r) {
  auto ht = serie(j, "hourly", "time"), hg = serie(j, "hourly", "temperature_2m"), hc = serie(j, "hourly", "weather_code"), hd = serie(j, "hourly", "is_day"), dt = serie(j, "daily", "time"), mx = serie(j, "daily", "temperature_2m_max"), mn = serie(j, "daily", "temperature_2m_min"), sa = serie(j, "daily", "sunrise"), po = serie(j, "daily", "sunset"); size_t n = ht.size();
  if (!n || hg.size() != n || hc.size() != n || hd.size() != n || dt.empty() || mx.size() != dt.size() || mn.size() != dt.size() || sa.size() != dt.size() || po.size() != dt.size()) return false; double a = ahoraU(); r = Tiempo(); r.leido = numero(j, "current", "time"); if (a - r.leido > 4 * 3600 || r.leido < 1e9) return false;
  r.t = (float)numero(j, "current", "temperature_2m"); r.cod = (int)numero(j, "current", "weather_code"); r.dia = numero(j, "current", "is_day") > 0; size_t d = 0; while (d + 1 < dt.size() && dt[d + 1] <= a) d++; r.max = (float)mx[d]; r.min = (float)mn[d]; r.sale = sa[d]; r.pone = po[d];
  size_t i = 0; while (i + 1 < n && ht[i + 1] <= a) i++; for (int k = 0; k < 6; k++) { size_t q = std::min(n - 1, i + k); time_t z = (time_t)ht[q]; struct tm* l = localtime(&z); r.h[k] = {l ? l->tm_hour : 0, (float)hg[q], (int)hc[q], hd[q] > 0}; } r.h[0].t = r.t; r.h[0].cod = r.cod; return r.hay = true;
}
static std::string pideWeb(const wchar_t* host, const std::wstring& ruta) {            // solo se usa con open-meteo.com
  std::string d; HINTERNET s = WinHttpOpen(L"Dock/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0); if (!s) return d; WinHttpSetTimeouts(s, 6000, 6000, 6000, 10000); HINTERNET c = WinHttpConnect(s, host, INTERNET_DEFAULT_HTTPS_PORT, 0), r = c ? WinHttpOpenRequest(c, L"GET", ruta.c_str(), nullptr, nullptr, nullptr, WINHTTP_FLAG_SECURE) : nullptr; DWORD cod = 0, n = sizeof cod;
  if (r && WinHttpSendRequest(r, nullptr, 0, nullptr, 0, 0, 0) && WinHttpReceiveResponse(r, nullptr) && WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &cod, &n, nullptr) && cod == 200) { char b[8192]; while (WinHttpReadData(r, b, sizeof b, &n) && n && d.size() < 1u << 20) d.append(b, n); } if (r) WinHttpCloseHandle(r); if (c) WinHttpCloseHandle(c); WinHttpCloseHandle(s); return d;
}
static std::wstring enUrl(const std::wstring& s) { int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, nullptr, 0, nullptr, nullptr); std::string u(n, 0); WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, &u[0], n, nullptr, nullptr); std::wstring r; for (char c : u) { if (!c) break; if (isalnum((BYTE)c) || c == '-' || c == '.') r += (wchar_t)c; else { wchar_t t[4]; swprintf(t, 4, L"%%%02X", (BYTE)c); r += t; } } return r; }
static std::wstring grado(double v) { wchar_t b[24]; swprintf(b, 24, L"%.2f", v); for (wchar_t& c : b) if (c == L',') c = L'.'; return b; }      // dos decimales: cerca de un kilometro, no tu casa
static std::wstring fichaTiempo() { return root() + L"\\Iconos\\tiempo.json"; }
static void publica(const Tiempo& t) { EnterCriticalSection(&csTie); tieNuevo = t; LeaveCriticalSection(&csTie); PostMessageW(wnd, WM_APP + 21, 0, 0); }
static DWORD WINAPI meteo(void*) {
  Tiempo t; if (entiende(slurp(fichaTiempo()), t)) publica(t); double ult = t.hay ? t.leido : 0; DWORD ms = 400;
  for (;;) { WaitForSingleObject(evTie, ms); if (!est.t[T_TIEMPO] || tieOculto) { ms = INFINITE; continue; } std::wstring b; EnterCriticalSection(&csTie); b.swap(buscaLugar); LeaveCriticalSection(&csTie);
    if (!b.empty()) { std::string j = pideWeb(L"geocoding-api.open-meteo.com", L"/v1/search?count=1&language=es&format=json&name=" + enUrl(b)); size_t p = j.find("\"latitude\":"), q = j.find("\"longitude\":"); std::wstring n = val(j, "name"); if (p == std::string::npos || q == std::string::npos || n.empty()) { if (!j.empty()) WritePrivateProfileStringW(L"tiempo", L"buscar", nullptr, ajustes().c_str()); if (lee(L"tiempo", L"buscar", L"").empty()) PostMessageW(wnd, WM_APP + 22, j.empty(), 0); else { std::wstring x; EnterCriticalSection(&csTie); if (buscaLugar.empty()) buscaLugar = b; LeaveCriticalSection(&csTie); ms = 3 * 60 * 1000; continue; } } else { pon(L"tiempo", L"lat", grado(strtod(j.c_str() + p + 11, nullptr))); pon(L"tiempo", L"lon", grado(strtod(j.c_str() + q + 12, nullptr))); pon(L"tiempo", L"lugar", n); WritePrivateProfileStringW(L"tiempo", L"buscar", nullptr, ajustes().c_str()); ult = 0; } }
    if (ahoraU() - ult < 29 * 60) { ms = (DWORD)((30 * 60 - (ahoraU() - ult)) * 1000); continue; }
    std::string j = pideWeb(L"api.open-meteo.com", L"/v1/forecast?latitude=" + lee(L"tiempo", L"lat", L"40.42") + L"&longitude=" + lee(L"tiempo", L"lon", L"-3.70") + L"&current=temperature_2m,weather_code,is_day&hourly=temperature_2m,weather_code,is_day&daily=temperature_2m_max,temperature_2m_min,sunrise,sunset&timeformat=unixtime&timezone=auto&forecast_days=2");
    Tiempo n; if (entiende(j, n)) { HANDLE h = CreateFileW(fichaTiempo().c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); if (h != INVALID_HANDLE_VALUE) { DWORD w; WriteFile(h, j.data(), (DWORD)j.size(), &w, nullptr); CloseHandle(h); } ult = ahoraU(); publica(n); ms = 30 * 60 * 1000; } else ms = 3 * 60 * 1000; }      // sin conexion: se vuelve a intentar a los 3 minutos
}
static int tipoDe(int c, float* f = nullptr) {
  float q = .6f; int t = SOL; if (c == 2) t = CLAROS; else if (c == 3) t = NUBES; else if (c == 45 || c == 48) t = NIEBLA; else if ((c >= 51 && c <= 67) || (c >= 80 && c <= 82)) { t = LLUVIA; q = c <= 53 ? .3f : c <= 57 || c == 61 ? .45f : c == 63 || c == 66 || c == 80 ? .65f : c == 81 ? .8f : 1; } else if ((c >= 71 && c <= 77) || c == 85 || c == 86) { t = NIEVE; q = c == 71 || c == 77 || c == 85 ? .45f : c == 73 ? .7f : 1; } else if (c >= 95) { t = TORMENTA; q = 1; } if (f) *f = q; return t;
}
#ifdef PRUEBA
static int demo = -1; static const int DEMO[10][4] = {{0, 1, 0, 0}, {2, 1, 0, 0}, {3, 1, 0, 0}, {45, 1, 0, 0}, {63, 1, 0, 0}, {73, 1, 0, 0}, {95, 1, 0, 0}, {0, 1, 1, 0}, {0, 1, 0, 1}, {0, 0, 0, 0}};
#endif
static int codAhora() {
#ifdef PRUEBA
  if (demo >= 0) return DEMO[demo][0];
#endif
  return tie.cod;
}
static Cielo cieloAhora() {
  Cielo c; c.tipo = tipoDe(codAhora(), &c.fuerza); double a = ahoraU(); const double V = 45 * 60; double s = (a - tie.sale) / V, p = (tie.pone - a) / V; c.noche = tie.sale > 0 ? a < tie.sale || a > tie.pone : !tie.dia; c.sol = c.noche ? -1.f : 1.f;
#ifdef PRUEBA
  if (demo >= 0) { c.noche = !DEMO[demo][1]; c.sol = c.noche ? -1.f : 1.f; c.alba = DEMO[demo][2]; if (DEMO[demo][2] || DEMO[demo][3]) { c.sol = c.alba ? -.1f : .1f; c.crep = .99f; } return c; }
#endif
  if (std::fabs(s) < 1) { c.alba = true; c.sol = (float)s; } else if (std::fabs(p) < 1) c.sol = (float)p; else return c; c.crep = 1 - c.sol * c.sol; return c;
}
static std::wstring nombreTiempo(int cod, const Cielo& c) {
  if (c.crep > .35f && c.tipo <= CLAROS) return c.alba ? L"Amaneciendo" : L"Atardeciendo"; static const std::map<int, const wchar_t*> m = {{0, L"Despejado"}, {1, L"Casi despejado"}, {2, L"Nubes y claros"}, {3, L"Nublado"}, {45, L"Niebla"}, {48, L"Niebla helada"}, {51, L"Llovizna"}, {53, L"Llovizna"}, {55, L"Llovizna"}, {56, L"Llovizna helada"}, {57, L"Llovizna helada"}, {61, L"Lluvia d\u00e9bil"}, {63, L"Lluvia"}, {65, L"Lluvia fuerte"}, {66, L"Lluvia helada"}, {67, L"Lluvia helada"}, {71, L"Nieve d\u00e9bil"}, {73, L"Nieve"}, {75, L"Nevada fuerte"}, {77, L"Nieve"}, {80, L"Chubascos"}, {81, L"Chubascos"}, {82, L"Chubascos fuertes"}, {85, L"Nieve d\u00e9bil"}, {86, L"Nevada fuerte"}}; auto i = m.find(cod); return i != m.end() ? i->second : cod >= 95 ? L"Tormenta" : L"";
}
static std::wstring grados(float t) { int n = (int)std::floor(t + .5f); return (n < 0 ? L"\u2212" + std::to_wstring(-n) : std::to_wstring(n)) + L"\u00b0"; }
static std::wstring horaDe(double u) { time_t z = (time_t)u; struct tm* l = localtime(&z); wchar_t b[8] = L""; if (l) swprintf(b, 8, L"%d:%02d", l->tm_hour, l->tm_min); return b; }

// ---- Simbolo en linea, del color del dock
static void nubeL(GraphicsPath& p, float x, float y, float s) { p.StartFigure(); p.AddArc(x - 9.5f * s, y - 2.5f * s, 9 * s, 9 * s, 90, 171); p.AddArc(x - 6.1f * s, y - 7.8f * s, 11.2f * s, 11.2f * s, 198, 135); p.AddArc(x + 1.1f * s, y - 2.1f * s, 8.6f * s, 8.6f * s, 261, 189); p.CloseFigure(); }
static void simbolo(Graphics& g, int tipo, bool noche, float x, float y, float l, Color c) {            // x, y: centro
  float s = l / 24; Pen p(c, 1.7f * s); p.SetLineCap(LineCapRound, LineCapRound, DashCapRound); p.SetLineJoin(LineJoinRound); SolidBrush b(c);
  auto sol = [&](float cx, float cy, float r, float k, int a0, int a1) { g.DrawEllipse(&p, cx - r, cy - r, 2 * r, 2 * r); for (int i = a0; i < a1; i++) { float a = i * 3.14159f / 4; g.DrawLine(&p, cx + std::cos(a) * r * 1.7f * k, cy + std::sin(a) * r * 1.7f * k, cx + std::cos(a) * r * 2.2f * k, cy + std::sin(a) * r * 2.2f * k); } };
  auto luna = [&](float cx, float cy, float r) { GraphicsPath q; q.AddArc(cx - r, cy - r, 2 * r, 2 * r, -62, -236); float ax = cx + r * std::cos(1.082f), ay = cy + r * std::sin(1.082f), bx = cx + r * std::cos(-1.082f), by = cy + r * std::sin(-1.082f); (void)ax; (void)ay; q.AddBezier(cx + r * .9f, cy + r * .42f, cx - r * .25f, cy + r * .62f, cx - r * .45f, cy - r * .45f, bx, by); q.CloseFigure(); g.DrawPath(&p, &q); };
  if (tipo == SOL) { if (noche) luna(x, y, 8 * s); else sol(x, y, 4.6f * s, 1, 0, 8); return; } GraphicsPath n;
  if (tipo == CLAROS) { if (noche) luna(x + 5 * s, y - 4.5f * s, 5 * s); else sol(x + 4.5f * s, y - 4 * s, 3.4f * s, 1, 5, 9); nubeL(n, x - 1.5f * s, y + 4 * s, s * .86f); g.SetClip(&n, CombineModeReplace); g.ResetClip(); SolidBrush f(co(colorDe(C_BARRA), 1)); g.FillPath(&f, &n); g.DrawPath(&p, &n); return; }
  if (tipo == NUBES) { nubeL(n, x, y + s, s); g.DrawPath(&p, &n); return; } nubeL(n, x, y - 3 * s, s * .95f); g.DrawPath(&p, &n);
  if (tipo == NIEBLA) { g.DrawLine(&p, x - 8 * s, y + 5.5f * s, x + 5 * s, y + 5.5f * s); g.DrawLine(&p, x - 4 * s, y + 9 * s, x + 8 * s, y + 9 * s); } else if (tipo == NIEVE) for (int i = -1; i < 2; i++) g.FillEllipse(&b, x + i * 5 * s - 1.2f * s, y + (i ? 5 : 8) * s - 1.2f * s, 2.4f * s, 2.4f * s); else if (tipo == TORMENTA) { PointF q[4] = {{x + 1.5f * s, y + 3 * s}, {x - 2 * s, y + 7 * s}, {x + 1.6f * s, y + 7 * s}, {x - 1.5f * s, y + 11 * s}}; g.DrawLines(&p, q, 4); } else for (int i = -1; i < 2; i++) g.DrawLine(&p, x + i * 5 * s + .6f * s, y + 5 * s, x + i * 5 * s - .8f * s, y + 9 * s);
}

// ---- El cielo pintado
static float azar(int i, int k) { float f = std::sin(i * 12.9898f + k * 78.233f) * 43758.547f; return f - std::floor(f); }
static float resto(float v) { return v - std::floor(v); }
static void punto(GraphicsPath& p, float x, float y, float e) { PointF q[6]; for (int i = 0; i < 6; i++) q[i] = PointF(x + e * std::cos(i * 1.0472f), y + e * std::sin(i * 1.0472f)); p.AddPolygon(q, 6); }
static void bruma(Graphics& g, RectF r, float t, float u, float al) { for (int i = 0; i < 6; i++) { float rx = r.Width * (.26f + .05f * i), ry = r.Height * (.2f + .045f * (i % 3)), x = r.X + r.Width * (.5f + .46f * std::sin(t * (.05f + .018f * i) + i * 2.1f)), y = r.Y + r.Height * (.16f + .15f * i); GraphicsPath p; p.AddEllipse(x - rx, y - ry, 2 * rx, 2 * ry); PathGradientBrush b(&p); b.SetCenterPoint(PointF(x, y)); b.SetCenterColor(Color((BYTE)(255 * al), 220, 228, 236)); Color f[1] = {Color(0, 220, 228, 236)}; int n = 1; b.SetSurroundColors(f, &n); g.FillPath(&b, &p); } }
static void estrellas(Graphics& g, RectF r, float t, float u, float al, int n, bool mov) {            // cinco brillos, y cada uno de un solo trazo
  GraphicsPath p[5]; for (int i = 0; i < n; i++) { float a = mov ? std::fabs(std::sin(t * (.35f + .5f * azar(i, 5)) + i * 2.1f)) : azar(i, 6); punto(p[std::min(4, (int)(a * 5))], r.X + azar(i, 3) * r.Width, r.Y + azar(i, 4) * r.Height * .9f, (.6f + .6f * azar(i, 7)) * u); }
  for (int i = 0; i < 5; i++) { SolidBrush b(Color((BYTE)(255 * al * (.3f + .7f * (i + .5f) / 5)), 235, 240, 255)); g.FillPath(&b, &p[i]); }
}
static float rayo(float t) { float k = std::fmod(t, 9.f); if (k < .12f) return 1 - k / .12f * .6f; if (k > .2f && k < .6f) return .8f * (1 - (k - .2f) / .4f); return 0; }      // un destello doble cada 9 segundos
static void halo(Graphics& g, float x, float y, float r, int rgb, float al) { GraphicsPath p; p.AddEllipse(x - r, y - r, 2 * r, 2 * r); PathGradientBrush b(&p); b.SetCenterPoint(PointF(x, y)); b.SetCenterColor(co(rgb, al)); Color f[1] = {co(rgb, 0)}; int n = 1; b.SetSurroundColors(f, &n); g.FillPath(&b, &p); }
static void nubes(Graphics& g, RectF r, float t, float u, float al, int n, int tono) {            // cada nube son cinco manchas blandas juntas
  static const float B[5][3] = {{-1.15f, .25f, .75f}, {-.35f, -.2f, 1}, {.5f, -.05f, .9f}, {1.25f, .3f, .7f}, {.05f, .35f, 1.05f}}; for (int i = 0; i < n; i++) { float e = r.Height * (.2f + .1f * azar(i, 3)), w = r.Width + 5 * e, x = r.X - 2.5f * e + resto(t * .006f * (1 + .5f * azar(i, 1)) + azar(i, 2) * .25f + (float)i / n) * w, y = r.Y + r.Height * (.16f + .34f * azar(i, 4)); for (auto& b : B) halo(g, x + b[0] * e, y + b[1] * e, b[2] * e * 1.15f, tono, al); }
}
static int cieloColor(const Cielo& c, bool abajo) {
  static const int D[7][2] = {{0x2566AE, 0x7DB4E2}, {0x386A9E, 0x91B3D0}, {0x46525F, 0x6B7783}, {0x5C676F, 0x8F999F}, {0x223244, 0x3D5268}, {0x52637A, 0x93A5B9}, {0x171D2C, 0x333D52}}, N[7][2] = {{0x070C1E, 0x1E2850}, {0x0A1022, 0x232C4A}, {0x10141C, 0x262C38}, {0x171B21, 0x32383F}, {0x0B111B, 0x1D2836}, {0x1A2230, 0x3C4759}, {0x080A12, 0x1B2030}}; float d = c.crep > 0 ? lim(.5f + c.sol * .5f) : c.noche ? 0.f : 1.f; int v = mezclaC(N[c.tipo][abajo], D[c.tipo][abajo], d); if (c.crep <= 0) return v; float k = c.crep * (c.tipo <= CLAROS ? 1.f : .5f); return mezclaC(v, abajo ? (c.alba ? 0xFFAE78 : 0xFF7A3C) : (c.alba ? 0x5B5590 : 0x56306E), k * (abajo ? .88f : .6f));
}
static void escena(Graphics& g, RectF r, const Cielo& c, float t, float u, bool mov) {            // cielo, sol y nubes; lo que cae va aparte
  LinearGradientBrush f(PointF(0, r.Y - 1), PointF(0, r.Y + r.Height + 1), co(cieloColor(c, false), 1), co(cieloColor(c, true), 1)); if (c.crep > 0) { Color q[3] = {co(cieloColor(c, false), 1), co(mezclaC(cieloColor(c, false), cieloColor(c, true), .42f), 1), co(cieloColor(c, true), 1)}; REAL z[3] = {0, .55f, 1}; f.SetInterpolationColors(q, z, 3); } g.FillRectangle(&f, r);
  float luz = c.crep > 0 ? lim(.5f + c.sol * .5f) : c.noche ? 0.f : 1.f; if (luz < .7f && c.tipo <= CLAROS) estrellas(g, r, t, u, (1 - luz / .7f) * .9f, 20, mov);
  if (c.tipo <= CLAROS || c.crep > 0) { float x = r.X + r.Width - 34 * u, res = mov ? 1 + .05f * std::sin(t * .9f) : 1; if (!c.noche || c.crep > 0) { float y = r.Y + r.Height * (c.crep > 0 ? .36f + .58f * (1 - lim((c.sol + 1) / 2)) : .36f), a = c.tipo <= CLAROS ? 1.f : .4f; int col = mezclaC(0xFFE08C, c.alba ? 0xFFB066 : 0xFF8242, c.crep * .9f); halo(g, x, y, (34 + 26 * c.crep) * u * res, col, .55f * a); SolidBrush b(co(mezclaC(0xFFF1C4, col, c.crep * .75f), a)); float q = (10.5f + 3 * c.crep) * u; g.FillEllipse(&b, x - q, y - q, 2 * q, 2 * q); }
    else { float y = r.Y + r.Height * .34f, q = 9 * u; halo(g, x, y, 25 * u * res, 0xC8D4FF, .28f); SolidBrush b(Color(255, 232, 236, 248)), s(Color(60, 120, 130, 160)); g.FillEllipse(&b, x - q, y - q, 2 * q, 2 * q); g.FillEllipse(&s, x - 4.5f * u, y - 4 * u, 4 * u, 4 * u); g.FillEllipse(&s, x + 1.5f * u, y + 1 * u, 3 * u, 3 * u); } }
  float tt = mov ? t : 0; int blanco = mezclaC(0x8A93A8, 0xFFFFFF, luz); if (c.crep > 0) blanco = mezclaC(blanco, 0xFFC9A8, c.crep * .6f);
  if (c.tipo == CLAROS) nubes(g, r, tt, u, .55f, 3, blanco); else if (c.tipo == NUBES) nubes(g, r, tt, u, .36f, 6, blanco); else if (c.tipo == NIEBLA) bruma(g, r, tt, u, .42f);
  else if (c.tipo >= LLUVIA) for (int i = 0; i < 5; i++) { float rx = r.Height * (.5f + .1f * (i % 2)), x = r.X + (resto(i * .27f + tt * .008f * (1 + i * .2f)) * 1.3f - .15f) * r.Width; halo(g, x, r.Y + r.Height * (.12f + .1f * (i % 3)), rx, c.noche ? 0x62708A : 0xAABCD0, .3f); }      // nubes de lluvia: manchas blandas
  if (c.tipo >= LLUVIA && !mov) nubes(g, RectF(r.X, r.Y - r.Height * .16f, r.Width, r.Height), 0, u, .3f, 4, c.noche ? 0x6B7890 : 0xB9C6D4);
  if (c.tipo == TORMENTA && !mov) { float x = r.X + r.Width - 46 * u, y = r.Y + r.Height * .3f, k = r.Height / 84; halo(g, x, y + 16 * k, 34 * k, 0xFFE9A8, .5f); PointF q[6] = {{x + 5 * k, y}, {x - 7 * k, y + 19 * k}, {x, y + 19 * k}, {x - 5 * k, y + 37 * k}, {x + 10 * k, y + 14 * k}, {x + 2 * k, y + 14 * k}}; SolidBrush b(Color(255, 255, 240, 196)); g.FillPolygon(&b, q, 6); }
}

// ---- Lo que cae, pintado pixel a pixel: suave y mucho mas ligero que con trazos
struct Lamina { UINT32* p; int paso, x0, y0, w, h; };            // trozo de imagen donde se pinta
static inline void echa(const Lamina& l, int x, int y, int r, int g, int b, float a) { if (x < 0 || y < 0 || x >= l.w || y >= l.h || a <= .004f) return; UINT32& d = l.p[(size_t)(y + l.y0) * l.paso + x + l.x0]; int k = (int)(std::min(1.f, a) * 256), q = 256 - k; d = 0xFF000000 | (((d >> 16 & 255) * q + r * k) >> 8) << 16 | (((d >> 8 & 255) * q + g * k) >> 8) << 8 | (((d & 255) * q + b * k) >> 8); }
static void trazo(const Lamina& l, float x, float y, float lar, float incl, float gr, float a, int r, int g, int b) {            // raya que nace transparente y termina nitida
  int y0 = std::max(0, (int)y), y1 = std::min(l.h - 1, (int)(y + lar)); for (int j = y0; j <= y1; j++) { float k = (j + .5f - y) / lar; if (k <= 0 || k > 1) continue; float cx = x - incl * k * lar, m = gr / 2; for (int i = (int)std::floor(cx - m - .5f); i <= (int)std::floor(cx + m + .5f); i++) echa(l, i, j, r, g, b, a * k * lim(m + .5f - std::fabs(i + .5f - cx))); }
}
static void lluviaFina(const Lamina& l, float fz, float t, float u, float al) {
  for (int k = 0; k < 3; k++) { int n = (int)((18 + k * 10) * (.4f + fz * .8f)); float v = (2.6f - k * .55f) * (.8f + .35f * fz), lar = (30 - k * 8) * (.75f + .4f * fz) * u; for (int i = 0; i < n; i++) { float s = resto(i * .618f + k * .31f), q = resto(t * v * (.9f + .2f * resto(i * .377f)) + i * .7548f); trazo(l, s * (l.w + 30 * u) - q * 14 * u, -lar + q * (l.h + lar), lar, .12f, std::max(1.f, (1.5f - k * .35f) * u), al * (.62f - k * .17f), 205, 225, 245); } }
}
struct Gota { float x, y, r, v, c, q, l; bool m; }; struct Cristal { std::vector<Gota> g; double ult = 0; int w = 0, h = 0; };      // v: velocidad; c: cuenta atras; m: resto que deja otra al resbalar
static float alea(float a, float b) { static UINT32 s = 2463534242u; s ^= s << 13; s ^= s >> 17; s ^= s << 5; return a + (b - a) * (s / 4294967296.f); }
static void pintaGota(const Lamina& l, float x, float y, float r, float e) {            // como una lente: oscura arriba, clara abajo y con un brillo
  float bx = x - r * .32f, by = y - r * .38f * e, br = std::max(.55f, r * .22f); for (int j = (int)(y - r * e - 1); j <= (int)(y + r * e + 1); j++) for (int i = (int)std::floor(x - r - 1); i <= (int)(x + r + 1); i++) { float dx = i + .5f - x, dy = (j + .5f - y) / e, c = lim(r + .5f - std::hypot(dx, dy)); if (c <= 0) continue; float k = lim(dy / r * .5f + .5f); if (k < .55f) { k /= .55f; echa(l, i, j, (int)(12 + 98 * k), (int)(22 + 118 * k), (int)(34 + 136 * k), c * (.62f - .27f * k)); } else { k = (k - .55f) / .45f; echa(l, i, j, (int)(110 + 115 * k), (int)(140 + 98 * k), (int)(170 + 80 * k), c * (.35f + .45f * k)); } float b = lim(br + .5f - std::hypot(i + .5f - bx, j + .5f - by)); if (b > 0) echa(l, i, j, 255, 255, 255, b * .85f); }
}
static void cristal(const Lamina& l, Cristal& s, float fz, double ms, float u) {
  float dt = s.ult ? (float)std::min(.06, (ms - s.ult) / 1000) : 0, w = l.w / u, h = l.h / u; bool de0 = !s.ult || ms - s.ult > 4000 || std::abs(s.w - l.w) > 30 * u; s.ult = ms; s.w = l.w; if (de0) s.g.clear(); float m = .6f * w / 150; size_t tope = (size_t)(95 * m * (.45f + fz * .75f)); auto& g = s.g;
  while (g.size() < tope * 4 / 5) g.push_back({alea(0, w), alea(0, h), alea(.6f, 2.3f), 0, alea(1, 9), 0, 0, false}); if (alea(0, 1) < dt * 14 * fz * m && g.size() < tope + 25) g.push_back({alea(0, w), alea(-2, h * .85f), alea(.7f, 2.6f), 0, 1, 0, 0, false}); if (alea(0, 1) < dt * 1.5f * (.4f + fz) * m) g.push_back({alea(.05f, .98f) * w, alea(-4, h * .4f), alea(2.8f, 4.2f), alea(8, 20), 0, 12, 0, false});
  size_t n = g.size(); for (size_t i = 0; i < n; i++) { Gota d = g[i]; if (d.r <= 0) continue;
    if (d.v > 0) { d.c -= dt; if (d.c < 0) { d.c = alea(.1f, .7f); d.q = alea(0, 1) < .3f ? alea(0, 6) : alea(20, 70) * (.7f + .5f * fz); } d.v = std::max(.01f, d.v + (d.q - d.v) * dt * 5); d.y += d.v * dt; d.x += std::sin(d.y * .16f + d.r * 9) * dt * 3; d.l += d.v * dt; if (d.l > 7) { d.l = alea(-3, 2); g.push_back({d.x + alea(-.5f, .5f), d.y - d.r * 2, alea(.5f, 1.2f), 0, alea(1, 3), 0, 0, true}); d.r -= .05f; } for (size_t j = 0; j < n; j++) if (j != i && g[j].v == 0 && g[j].r > 0 && std::fabs(g[j].x - d.x) < d.r + g[j].r && std::fabs(g[j].y - d.y) < d.r + g[j].r) { g[j].r = 0; d.r = std::min(4.8f, d.r + .1f); } }
    else if (d.m) { d.c -= dt; if (d.c < 0) d.r -= dt * .8f; } else { d.r += dt * .035f * fz; if (d.r > 3) { d.v = 4; d.c = 0; } } g[i] = d; }
  g.erase(std::remove_if(g.begin(), g.end(), [&](const Gota& d) { return d.r < .35f || d.y > h + 8; }), g.end());
  for (auto& d : g) if (d.v <= 0) pintaGota(l, d.x * u, d.y * u, d.r * u, 1); for (auto& d : g) if (d.v > 0) { if (d.v > 6) trazo(l, d.x * u, (d.y - 34) * u, 34 * u, 0, d.r * 1.3f * u, .2f, 200, 220, 240); pintaGota(l, d.x * u, d.y * u, d.r * u, 1 + .25f * lim(d.v / 30)); }
}
static void nevada(const Lamina& l, float fz, float t, float u) {
  for (int k = 0; k < 3; k++) { int n = (int)((9 + k * 7) * (.45f + fz * .75f)); float v = (.15f - k * .035f) * (.85f + .3f * fz), r0 = (2.1f - k * .55f) * u, a = .95f - k * .24f; for (int i = 0; i < n; i++) { float q = resto(t * v * (.85f + .3f * azar(i, k + 11)) + azar(i, k + 21)), r = r0 * (.75f + .4f * azar(i, k + 31)), x = azar(i, k + 41) * (l.w + 10 * u) + std::sin(t * (.5f + .4f * azar(i, k)) + i * 1.9f) * 6 * u, y = q * (l.h + 8 * u) - 4 * u; for (int j = (int)(y - r - 1); j <= (int)(y + r + 1); j++) for (int z = (int)std::floor(x - r - 1); z <= (int)(x + r + 1); z++) { float d = std::hypot(z + .5f - x, j + .5f - y) / r; if (d < 1) echa(l, z, j, 255, 255, 255, a * ese((1 - d) * 1.5f)); } } }
}
static void cae(const Lamina& l, const Cielo& c, Cristal& s, double ms, float u) {
  float t = (float)std::fmod(ms / 1000, 3600.); if (c.tipo == LLUVIA || c.tipo == TORMENTA) { float fz = c.tipo == TORMENTA ? 1 : c.fuerza; lluviaFina(l, fz, t, u, .5f); if (c.tipo == TORMENTA) { float k = rayo(t); if (k > 0) for (int y = 0; y < l.h; y++) for (int x = 0; x < l.w; x++) echa(l, x, y, 225, 232, 255, .55f * k); } cristal(l, s, fz, ms, u); } else if (c.tipo == NIEVE) nevada(l, c.fuerza, t, u);
}
// Sin efectos: una estampa quieta que se entiende de un vistazo. Cristal mojado con lluvia, suelo blanco con nieve.
static void quieto(const Lamina& l, const Cielo& c, float u, bool suelo = true) {
  if (c.tipo == LLUVIA || c.tipo == TORMENTA) { float fz = c.tipo == TORMENTA ? 1 : c.fuerza, w = l.w / u, h = l.h / u; int n = (int)((44 + 46 * fz) * w / 150), gr = (int)((4 + 4 * fz) * w / 150); for (int i = 0; i < n; i++) { float k = azar(i, 51); pintaGota(l, azar(i, 52) * l.w, azar(i, 53) * l.h, (.6f + 1.9f * k * k) * u, 1); }
    for (int i = 0; i < gr; i++) { float x = (i + .25f + .5f * azar(i, 61)) / gr * w, y = h * (.34f + .56f * azar(i, 62)), r = 2.9f + 1.5f * azar(i, 63), lar = 22 + 26 * azar(i, 64); trazo(l, x * u, (y - lar) * u, lar * u, 0, r * 1.5f * u, .24f, 205, 224, 243); for (int k = 1; k < 5; k++) pintaGota(l, (x + (azar(i, 70 + k) - .5f) * 1.2f) * u, (y - r - k * lar / 5.2f) * u, (1.5f - k * .2f) * u, 1.1f); pintaGota(l, x * u, y * u, r * u, 1.22f); } }
  else if (c.tipo == NIEVE) { if (suelo) for (int x = 0; x < l.w; x++) { float q = x / u, y = l.h - (8 + 5 * c.fuerza + 2.6f * std::sin(q * .055f) + 1.6f * std::sin(q * .13f + 1.4f)) * u; for (int j = std::max(0, (int)y - 1); j < l.h; j++) { float k = lim((j - y) / (l.h - y)); echa(l, x, j, (int)(250 - 26 * k), (int)(252 - 20 * k), (int)(255 - 8 * k), lim(j + .5f - y) * .95f); } } for (int i = 0; i < (int)(16 * l.w / (150 * u)); i++) { float r = (.9f + 1.3f * azar(i, 81)) * u, x = azar(i, 82) * l.w, y = azar(i, 83) * l.h * .8f; for (int j = (int)(y - r - 1); j <= (int)(y + r + 1); j++) for (int z = (int)(x - r - 1); z <= (int)(x + r + 1); z++) { float d = std::hypot(z + .5f - x, j + .5f - y) / r; if (d < 1) echa(l, z, j, 255, 255, 255, .85f * ese((1 - d) * 1.5f)); } } }
}
static UINT pasoClima(const Cielo& c) { return c.tipo >= LLUVIA ? 33 : c.tipo == SOL && !c.noche ? 120 : 66; }      // lo que se mueve despacio se repinta menos
