// ==== Carpetas a juego con el color de Windows. El dock las dibuja el mismo; para el Explorador prepara un .ico y lo apunta en "Shell Icons". ====
static std::wstring destinoDe(const std::wstring& lnk);
static int colorCarpetas = 0xD13438;      // color de enfasis de Windows
static int leeColorCarpetas() { DWORD v = 0, n = sizeof v; if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\DWM", L"AccentColor", RRF_RT_REG_DWORD, nullptr, &v, &n) == ERROR_SUCCESS) colorCarpetas = (int)((v & 255) << 16 | (v & 0xFF00) | (v >> 16 & 255)); return colorCarpetas; }
static Color tonoCarpeta(int c, float t) { int r[3]; for (int i = 0; i < 3; i++) { float x = (float)(c >> (16 - 8 * i) & 255), y = t > 0 ? 255.f : 0.f; r[i] = (int)(x + (y - x) * std::fabs(t) + .5f); } return Color(255, (BYTE)r[0], (BYTE)r[1], (BYTE)r[2]); }
static void redondo(GraphicsPath& p, float x, float y, float w, float h, float r) { float d = 2 * r; p.StartFigure(); p.AddArc(x, y, d, d, 180, 90); p.AddArc(x + w - d, y, d, d, 270, 90); p.AddArc(x + w - d, y + h - d, d, d, 0, 90); p.AddArc(x, y + h - d, d, d, 90, 90); p.CloseFigure(); }
static Bitmap* dibujaCarpeta(int n, int c) {
  Bitmap* b = new Bitmap(n, n, PixelFormat32bppARGB); Graphics g(b); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetPixelOffsetMode(PixelOffsetModeHighQuality); g.ScaleTransform(n / 256.f, n / 256.f);
  { GraphicsPath p(FillModeWinding); redondo(p, 14, 40, 108, 80, 16); p.StartFigure(); p.AddLine(90.f, 40.f, 108.f, 40.f); p.AddBezier(108.f, 40.f, 120.f, 40.f, 124.f, 64.f, 140.f, 64.f); p.AddLine(140.f, 100.f, 90.f, 100.f); p.CloseFigure(); redondo(p, 14, 62, 228, 120, 16); LinearGradientBrush q(PointF(0, 38), PointF(0, 184), tonoCarpeta(c, -.28f), tonoCarpeta(c, -.48f)); g.FillPath(&q, &p); }
  GraphicsPath f; redondo(f, 14, 84, 228, 136, 16); LinearGradientBrush q(PointF(0, 83), PointF(0, 221), tonoCarpeta(c, .07f), tonoCarpeta(c, -.15f)); g.FillPath(&q, &f);
  if (n >= 48) { g.SetClip(&f); SolidBrush s(Color(110, 255, 255, 255)); g.FillRectangle(&s, 14.f, 84.f, 228.f, 4.f); }
  return b;
}
static bool guardaIcoCarpeta(const std::wstring& f, int c) {
  static const CLSID png = {0x557CF406, 0x1A04, 0x11D3, {0x9A, 0x73, 0x00, 0x00, 0xF8, 0x1E, 0xF3, 0x2E}}; const int T[] = {256, 128, 96, 64, 48, 40, 32, 24, 20, 16}, N = 10; std::vector<std::vector<BYTE>> v;
  for (int n : T) { IStream* s = nullptr; if (FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &s))) return false; Bitmap* b = dibujaCarpeta(n, c); bool ok = b->Save(s, &png, nullptr) == Ok; delete b; STATSTG e{}; s->Stat(&e, STATFLAG_NONAME); std::vector<BYTE> d((size_t)e.cbSize.QuadPart); LARGE_INTEGER z{}; s->Seek(z, STREAM_SEEK_SET, nullptr); ULONG r = 0; s->Read(d.data(), (ULONG)d.size(), &r); s->Release(); if (!ok || d.empty() || r != d.size()) return false; v.push_back(d); }
  std::vector<BYTE> o = {0, 0, 1, 0, (BYTE)N, 0}; DWORD pos = 6 + 16 * N; auto d4 = [&](DWORD x) { for (int i = 0; i < 4; i++) o.push_back((BYTE)(x >> (8 * i))); };
  for (int i = 0; i < N; i++) { BYTE t = (BYTE)(T[i] & 255); for (BYTE x : {t, t, (BYTE)0, (BYTE)0, (BYTE)1, (BYTE)0, (BYTE)32, (BYTE)0}) o.push_back(x); d4((DWORD)v[i].size()); d4(pos); pos += (DWORD)v[i].size(); } for (auto& d : v) o.insert(o.end(), d.begin(), d.end());
  HANDLE h = CreateFileW(f.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); if (h == INVALID_HANDLE_VALUE) return false; DWORD w = 0; bool ok = WriteFile(h, o.data(), (DWORD)o.size(), &w, nullptr) && w == o.size(); CloseHandle(h); if (!ok) DeleteFileW(f.c_str()); return ok;
}
// El Explorador solo relee el icono al arrancar: se reinicia una vez, y solo si el color ha cambiado de verdad.
static void reiniciaExplorador() {
  HWND t = FindWindowW(L"Shell_TrayWnd", nullptr); DWORD p = 0; if (!t) return; GetWindowThreadProcessId(t, &p); HANDLE h = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, p); if (!h) return;
  wchar_t n[MAX_PATH] = L""; DWORD k = MAX_PATH; QueryFullProcessImageNameW(h, 0, n, &k); const wchar_t* b = wcsrchr(n, L'\\'); if (!b || _wcsicmp(b + 1, L"explorer.exe")) { CloseHandle(h); return; }
  TerminateProcess(h, 1); WaitForSingleObject(h, 5000); CloseHandle(h); for (int i = 0; i < 24; i++) { Sleep(250); if (FindWindowW(L"Shell_TrayWnd", nullptr)) return; } ShellExecuteW(nullptr, nullptr, L"explorer.exe", nullptr, nullptr, SW_SHOWNORMAL);      // Windows lo levanta solo; esto es por si acaso
}
static const wchar_t* CLAVE_ICONOS = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Shell Icons";
static DWORD WINAPI hiloCarpetas(void*) {
  wchar_t pd[MAX_PATH] = L""; if (!GetEnvironmentVariableW(L"ProgramData", pd, MAX_PATH)) return 0; int c = colorCarpetas; wchar_t n[40]; swprintf(n, 40, L"carpeta-%06x.ico", c); std::wstring d = std::wstring(pd) + L"\\CarpetasRojas", f = d + L"\\" + n, v = f + L",0";
  HKEY k; if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, CLAVE_ICONOS, 0, KEY_QUERY_VALUE | KEY_SET_VALUE | KEY_WOW64_64KEY, &k)) return 0;      // sin "Carpetas a juego - Activar.bat" no hay permiso: no se toca nada
  wchar_t a[2][MAX_PATH * 2] = {}; for (int i = 0; i < 2; i++) { DWORD t = sizeof a[i]; RegGetValueW(k, nullptr, i ? L"4" : L"3", RRF_RT_REG_SZ, nullptr, a[i], &t); }
  if (!_wcsicmp(a[0], v.c_str()) && !_wcsicmp(a[1], v.c_str()) && GetFileAttributesW(f.c_str()) != INVALID_FILE_ATTRIBUTES) { RegCloseKey(k); return 0; }
  CreateDirectoryW(d.c_str(), nullptr); bool ok = guardaIcoCarpeta(f, c); for (const wchar_t* x : {L"3", L"4"}) ok = ok && RegSetValueExW(k, x, 0, REG_SZ, (const BYTE*)v.c_str(), (DWORD)((v.size() + 1) * 2)) == ERROR_SUCCESS; RegCloseKey(k); if (!ok) return 0;
  WIN32_FIND_DATAW q; HANDLE h = FindFirstFileW((d + L"\\carpeta-??????.ico").c_str(), &q); if (h != INVALID_HANDLE_VALUE) { do if (_wcsicmp(q.cFileName, n)) DeleteFileW((d + L"\\" + q.cFileName).c_str()); while (FindNextFileW(h, &q)); FindClose(h); }
  reiniciaExplorador(); return 0;
}
static HANDLE hCarpetas = nullptr;
static bool revisaCarpetas() {            // false: ahora no es momento (juego a pantalla completa o aun trabajando), hay que volver a mirar
  if (hCarpetas) { if (WaitForSingleObject(hCarpetas, 0) == WAIT_TIMEOUT) return false; CloseHandle(hCarpetas); hCarpetas = nullptr; }
  QUERY_USER_NOTIFICATION_STATE e; if (SUCCEEDED(SHQueryUserNotificationState(&e)) && (e == QUNS_BUSY || e == QUNS_RUNNING_D3D_FULL_SCREEN || e == QUNS_PRESENTATION_MODE)) return false;
  leeColorCarpetas(); hCarpetas = CreateThread(nullptr, 0, hiloCarpetas, nullptr, 0, nullptr); return true;
}
static Bitmap* iconoCarpeta(const std::wstring& p) {            // carpeta, o acceso directo a una; nullptr si es otra cosa
  DWORD a = GetFileAttributesW(p.c_str()); if (a == INVALID_FILE_ATTRIBUTES) return nullptr;
  if (!(a & FILE_ATTRIBUTE_DIRECTORY)) { if (p.size() < 4 || _wcsicmp(p.c_str() + p.size() - 4, L".lnk")) return nullptr; std::wstring d = destinoDe(p); if (d.size() < 4) return nullptr; a = GetFileAttributesW(d.c_str()); if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY)) return nullptr; }
  return dibujaCarpeta(256, colorCarpetas);
}
