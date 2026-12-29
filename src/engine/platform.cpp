#include "platform.h"
#include <GL/wglext.h>
#include <cstdio>
#include <cstdlib>

#define X(T, N) T N = nullptr;
GL_FUNCS(X)
#undef X
bool gQuiet = false;

static void* glProc(const char* n) {
    void* p = (void*)wglGetProcAddress(n);
    if ((intptr_t)p >= -1 && (intptr_t)p <= 3) p = nullptr;
    if (!p) p = (void*)GetProcAddress(GetModuleHandleW(L"opengl32.dll"), n);
    return p;
}
bool loadGL() {
    bool ok = true;
#define X(T, N) N = (T)glProc(#N); if (!N) { logLine(std::string("Fehlt: ") + #N); ok = false; }
    GL_FUNCS(X)
#undef X
    return ok;
}

std::wstring dataDir() {
    static std::wstring d;
    if (d.empty()) {
        PWSTR p = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &p))) d = std::wstring(p) + L"\\Nachtflut";
        else d = L".";
        CoTaskMemFree(p);
        CreateDirectoryW(d.c_str(), nullptr);
    }
    return d;
}
void logLine(const std::string& m) {
    static FILE* f = _wfopen((dataDir() + L"\\log.txt").c_str(), L"w");
    if (f) { fprintf(f, "%s\n", m.c_str()); fflush(f); }
    printf("%s\n", m.c_str()); fflush(stdout);
}
void fatal(const std::string& m) {
    logLine("FEHLER: " + m);
    if (!gQuiet) MessageBoxA(nullptr, m.c_str(), "Nachtflut", MB_ICONERROR);
    ExitProcess(1);
}

LRESULT CALLBACK Platform::proc(HWND h, UINT msg, WPARAM w, LPARAM l) {
    auto* p = (Platform*)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (!p) return DefWindowProcW(h, msg, w, l);
    auto key = [&](int k, bool d) { if (d && !p->in.down[k]) p->in.pressed[k] = true; p->in.down[k] = d; };
    switch (msg) {
    case WM_CLOSE: p->quit_ = true; return 0;
    case WM_SIZE: if (LOWORD(l) && HIWORD(l)) { p->width = LOWORD(l); p->height = HIWORD(l); } return 0;
    case WM_SETFOCUS: p->focused = true; return 0;
    case WM_KILLFOCUS:
        p->focused = false; p->lostFocus = true; memset(p->in.down, 0, sizeof p->in.down); p->captureMouse(false); return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN:
        if (w == VK_F4 && msg == WM_SYSKEYDOWN) { p->quit_ = true; return 0; }
        if (w < 256) key((int)w, true);
        return 0;
    case WM_CHAR: if ((w >= 32 && w < 256 && w != 127) || w == 8) p->in.text += (wchar_t)w; return 0;
    case WM_KEYUP: case WM_SYSKEYUP: if (w < 256) key((int)w, false); return 0;
    case WM_LBUTTONDOWN: key(VK_LBUTTON, true); SetCapture(h); return 0;
    case WM_LBUTTONUP: key(VK_LBUTTON, false); ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: key(VK_RBUTTON, true); return 0;
    case WM_RBUTTONUP: key(VK_RBUTTON, false); return 0;
    case WM_MOUSEMOVE: p->in.mx = (float)GET_X_LPARAM(l); p->in.my = (float)GET_Y_LPARAM(l); return 0;
    case WM_MOUSEWHEEL: p->in.wheel += GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1 : -1; return 0;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(p->captured_ ? nullptr : LoadCursor(nullptr, IDC_ARROW)); return TRUE; } break;
    case WM_INPUT: {
        UINT n = 0; GetRawInputData((HRAWINPUT)l, RID_INPUT, nullptr, &n, sizeof(RAWINPUTHEADER));
        p->raw_.resize(n);
        if (n && GetRawInputData((HRAWINPUT)l, RID_INPUT, p->raw_.data(), &n, sizeof(RAWINPUTHEADER)) == n) {
            auto* r = (RAWINPUT*)p->raw_.data();
            if (r->header.dwType == RIM_TYPEMOUSE && p->captured_ && !(r->data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) {
                p->in.mdx += r->data.mouse.lLastX; p->in.mdy += r->data.mouse.lLastY;
            }
        }
        break;
    }
    }
    return DefWindowProcW(h, msg, w, l);
}

bool Platform::create(const wchar_t* title, int w, int h, bool hidden) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    QueryPerformanceFrequency(&f_); QueryPerformanceCounter(&t0_);
    HINSTANCE inst = GetModuleHandleW(nullptr);
    WNDCLASSW wc{}; wc.style = CS_OWNDC; wc.lpfnWndProc = proc; wc.hInstance = inst; wc.lpszClassName = L"NachtflutWnd";
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    RegisterClassW(&wc);
    PIXELFORMATDESCRIPTOR pfd{sizeof pfd, 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 32};
    // Hilfsfenster, um die modernen WGL-Funktionen zu bekommen
    HWND tmp = CreateWindowW(wc.lpszClassName, L"", WS_OVERLAPPED, 0, 0, 8, 8, nullptr, nullptr, inst, nullptr);
    HDC tdc = GetDC(tmp); SetPixelFormat(tdc, ChoosePixelFormat(tdc, &pfd), &pfd);
    HGLRC trc = wglCreateContext(tdc); wglMakeCurrent(tdc, trc);
    auto createCtx = (PFNWGLCREATECONTEXTATTRIBSARBPROC)wglGetProcAddress("wglCreateContextAttribsARB");
    wglMakeCurrent(nullptr, nullptr); wglDeleteContext(trc); ReleaseDC(tmp, tdc); DestroyWindow(tmp);
    if (!createCtx) return false;

    RECT r{0, 0, w, h}; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    int ww = r.right - r.left, wh = r.bottom - r.top;
    hwnd_ = CreateWindowW(wc.lpszClassName, title, WS_OVERLAPPEDWINDOW, (GetSystemMetrics(SM_CXSCREEN) - ww) / 2,
                          std::max(0, (GetSystemMetrics(SM_CYSCREEN) - wh) / 2), ww, wh, nullptr, nullptr, inst, nullptr);
    width = w; height = h;
    SetWindowLongPtrW(hwnd_, GWLP_USERDATA, (LONG_PTR)this);
    dc_ = GetDC(hwnd_);
    SetPixelFormat(dc_, ChoosePixelFormat(dc_, &pfd), &pfd);
    int attr[] = {WGL_CONTEXT_MAJOR_VERSION_ARB, 4, WGL_CONTEXT_MINOR_VERSION_ARB, 5, WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB, 0};
    rc_ = createCtx(dc_, nullptr, attr);
    if (!rc_ || !wglMakeCurrent(dc_, rc_) || !loadGL()) return false;
    RAWINPUTDEVICE rid{1, 2, 0, hwnd_}; RegisterRawInputDevices(&rid, 1, sizeof rid);
    if (!hidden) { ShowWindow(hwnd_, SW_SHOW); SetForegroundWindow(hwnd_); }
    return true;
}
bool Platform::pump() {
    memset(in.pressed, 0, sizeof in.pressed); in.mdx = in.mdy = 0; in.wheel = 0; in.text.clear(); lostFocus = false;
    MSG m;
    while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
    if (captured_) { RECT r; GetWindowRect(hwnd_, &r); SetCursorPos((r.left + r.right) / 2, (r.top + r.bottom) / 2); }
    return !quit_;
}
void Platform::swap() { SwapBuffers(dc_); }
void Platform::captureMouse(bool on) {
    if (on == captured_ || (on && !focused)) return;
    captured_ = on;
    if (on) { RECT r; GetClientRect(hwnd_, &r); MapWindowPoints(hwnd_, nullptr, (POINT*)&r, 2); ClipCursor(&r); SetCursor(nullptr); }
    else { ClipCursor(nullptr); SetCursor(LoadCursor(nullptr, IDC_ARROW)); }
}
void Platform::setFullscreen(bool on) {
    if (on == fullscreen) return;
    fullscreen = on;
    if (on) {
        GetWindowPlacement(hwnd_, &place_);
        MONITORINFO mi{sizeof mi}; GetMonitorInfoW(MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST), &mi);
        SetWindowLongPtrW(hwnd_, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowPos(hwnd_, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left,
                     mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED);
    } else {
        SetWindowLongPtrW(hwnd_, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
        SetWindowPlacement(hwnd_, &place_);
        SetWindowPos(hwnd_, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    }
}
void Platform::setVsync(bool on) {
    auto f = (PFNWGLSWAPINTERVALEXTPROC)wglGetProcAddress("wglSwapIntervalEXT");
    if (f) f(on ? 1 : 0);
}
double Platform::time() const { LARGE_INTEGER t; QueryPerformanceCounter(&t); return double(t.QuadPart - t0_.QuadPart) / f_.QuadPart; }

// Minimaler PNG-Schreiber (unkomprimierte Deflate-Bloecke) fuer Screenshots
bool writePng(const std::wstring& path, int w, int h, const unsigned char* px) {
    static unsigned tab[256]; if (!tab[1]) for (unsigned i = 0; i < 256; i++) { unsigned c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; tab[i] = c; }
    std::vector<unsigned char> rawd; rawd.reserve((size_t)(w * 3 + 1) * h);
    for (int y = h - 1; y >= 0; y--) { rawd.push_back(0); rawd.insert(rawd.end(), px + (size_t)y * w * 3, px + (size_t)(y + 1) * w * 3); }
    FILE* f = _wfopen(path.c_str(), L"wb"); if (!f) return false;
    auto be = [](std::vector<unsigned char>& v, unsigned x) { for (int s = 24; s >= 0; s -= 8) v.push_back((x >> s) & 255); };
    auto chunk = [&](const char* id, const std::vector<unsigned char>& d) {
        std::vector<unsigned char> o; be(o, (unsigned)d.size()); o.insert(o.end(), id, id + 4); o.insert(o.end(), d.begin(), d.end());
        unsigned c = ~0u; for (size_t i = 4; i < o.size(); i++) c = tab[(c ^ o[i]) & 255] ^ (c >> 8);
        be(o, ~c); fwrite(o.data(), 1, o.size(), f);
    };
    fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
    std::vector<unsigned char> hd; be(hd, w); be(hd, h); hd.insert(hd.end(), {8, 2, 0, 0, 0}); chunk("IHDR", hd);
    std::vector<unsigned char> z{0x78, 1}; unsigned a = 1, b = 0;
    for (unsigned char c : rawd) { a = (a + c) % 65521; b = (b + a) % 65521; }
    for (size_t i = 0; i < rawd.size(); i += 65535) {
        size_t n = std::min<size_t>(65535, rawd.size() - i);
        z.push_back(i + n >= rawd.size()); z.push_back(n & 255); z.push_back((unsigned char)(n >> 8)); z.push_back(~n & 255); z.push_back((unsigned char)((~n >> 8) & 255));
        z.insert(z.end(), rawd.begin() + i, rawd.begin() + i + n);
    }
    be(z, (b << 16) | a); chunk("IDAT", z); chunk("IEND", {}); fclose(f);
    return true;
}
