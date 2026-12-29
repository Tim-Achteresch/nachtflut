// Fenster, OpenGL-Kontext, Eingabe (Raw Input) und Zeit unter Windows.
#pragma once
#include "gl.h"
#include <string>
#include <vector>

struct Input {
    bool down[256]{}, pressed[256]{};
    float mdx = 0, mdy = 0;    // rohe Mausbewegung dieses Bildes
    float mx = 0, my = 0;      // Cursor in Fensterkoordinaten
    int wheel = 0;
    std::wstring text;          // getippte Zeichen, 8 = Ruecktaste
};

class Platform {
public:
    bool create(const wchar_t* title, int w, int h, bool hidden);
    bool pump();                       // false = Fenster wurde geschlossen
    void swap(); void hide() { ShowWindow(hwnd_, SW_HIDE); }
    void captureMouse(bool on);
    void setFullscreen(bool on);
    void setVsync(bool on);
    double time() const;
    int width = 1280, height = 720;
    bool focused = true, lostFocus = false, fullscreen = false;
    Input in;
private:
    static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);
    HWND hwnd_ = nullptr; HDC dc_ = nullptr; HGLRC rc_ = nullptr;
    WINDOWPLACEMENT place_{sizeof(WINDOWPLACEMENT)};
    bool quit_ = false, captured_ = false;
    LARGE_INTEGER f_{}, t0_{};
    std::vector<unsigned char> raw_;
};

void fatal(const std::string& msg);     // Meldung anzeigen und beenden
void logLine(const std::string& msg);   // nach stdout und in die Logdatei
std::wstring dataDir();                 // %LOCALAPPDATA%\Nachtflut
bool writePng(const std::wstring& path, int w, int h, const unsigned char* rgbBottomUp);
extern bool gQuiet;                     // Testmodus: keine Dialoge
