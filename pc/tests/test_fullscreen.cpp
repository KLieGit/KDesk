// The bar's full screen button and the keyboard shortcuts, on a real SDL window made like
// Session::exec() makes it. On an invisible desktop, as in test_screenbar.cpp.
// Not covered: the video decoder, and whether Windows keeps Alt+Tab & co. for itself.
#include <cstdio>
#include <windows.h>

static POINT pointer = { -1, -1 };
static BOOL pretendGetCursorPos(POINT* p) { *p = pointer; return TRUE; }
#define GetCursorPos pretendGetCursorPos
#include "../app/kdesk/screenbar.cpp"

#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <SDL_syswm.h>

static int failures = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

static SDL_Window* window;
static HWND hwnd;
static const Uint32 kFull = SDL_WINDOW_FULLSCREEN_DESKTOP;
static bool pressed[SDL_NUM_SCANCODES];
static Uint16 modsAtKey[SDL_NUM_SCANCODES];

static void run(int ms)
{
    for (Uint32 end = SDL_GetTicks() + ms; SDL_GetTicks() < end;) {
        SDL_Event e;
        if (!SDL_WaitEventTimeout(&e, 20)) continue;
        if (e.type == SDL_USEREVENT && e.user.code == KDesk::ScreenBar::FullScreen) {
            SDL_SetWindowFullscreen(window, SDL_GetWindowFlags(window) & kFull ? 0 : kFull);  // toggleFullscreen()
        }
        if (e.type == SDL_KEYDOWN) {
            pressed[e.key.keysym.scancode] = true;
            modsAtKey[e.key.keysym.scancode] = e.key.keysym.mod;
        }
    }
}

static RECT clientOf(HWND w)
{
    RECT r; GetClientRect(w, &r);
    MapWindowPoints(w, nullptr, (POINT*)&r, 2);
    return r;
}

static void clickFullScreen()
{
    HWND bar = FindWindowW(L"KDeskScreenBar", nullptr);
    if (clientOf(bar).bottom - clientOf(bar).top < 20) {   // at rest: open it first
        SendMessageW(bar, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(5, 2));
        SendMessageW(bar, WM_LBUTTONUP, 0, MAKELPARAM(5, 2));
    }
    int dpi = GetDpiForWindow(hwnd);
    LPARAM at = MAKELPARAM(MulDiv(KDesk::kLeft[KDesk::ScreenBar::FullScreen] + 14, dpi, 96), 5);
    PostMessageW(bar, WM_LBUTTONDOWN, MK_LBUTTON, at);
    PostMessageW(bar, WM_LBUTTONUP, 0, at);
    run(800);
}

int main()
{
    HDESK desktop = CreateDesktopW(L"KDeskTestSdl", nullptr, nullptr, 0, GENERIC_ALL, nullptr);
    if (!desktop || !SetThreadDesktop(desktop)) { printf("RED: no test desktop (%lu)\n", GetLastError()); return 1; }
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO)) { printf("RED: %s\n", SDL_GetError()); return 1; }

    SDL_Rect screen;
    SDL_GetDisplayBounds(0, &screen);
    window = SDL_CreateWindow("test", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, screen.w * 8 / 10, screen.h * 8 / 10,
                              SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_RESIZABLE);
    SDL_SetWindowFullscreen(window, kFull);
    SDL_SysWMinfo info; SDL_VERSION(&info.version);
    SDL_GetWindowWMInfo(window, &info);
    hwnd = info.info.win.window;
    {
        KDesk::ScreenBar bar(hwnd, [](KDesk::ScreenBar::Action a) {
            SDL_Event e = {}; e.type = SDL_USEREVENT; e.user.code = a; SDL_PushEvent(&e);
        });
        auto isFull = [&] {
            RECT c = clientOf(hwnd);
            return c.left == screen.x && c.top == screen.y && c.right - c.left == screen.w && c.bottom - c.top == screen.h;
        };
        auto barOnTop = [&] {
            HWND b = FindWindowW(L"KDeskScreenBar", nullptr);
            return b && IsWindowVisible(b) && clientOf(b).top == clientOf(hwnd).top;
        };
        run(800);
        CHECK(isFull());
        CHECK(barOnTop());
        CHECK(wcscmp(bar.tooltip(KDesk::ScreenBar::FullScreen), L"Quitter le plein \u00e9cran") == 0);

        for (int turn = 0; turn < 3; turn++) {
            clickFullScreen();
            CHECK(!isFull());
            CHECK((GetWindowLongW(hwnd, GWL_STYLE) & WS_CAPTION) == WS_CAPTION);  // a title bar to grab
            RECT w; GetWindowRect(hwnd, &w);
            CHECK(w.top >= screen.y && w.right - w.left < screen.w);
            CHECK(barOnTop());
            CHECK(wcscmp(bar.tooltip(KDesk::ScreenBar::FullScreen), L"Plein \u00e9cran") == 0);
            clickFullScreen();
            CHECK(isFull());
            CHECK(barOnTop());
        }

        // Shortcuts reach KDesk with Ctrl, Alt and Shift seen as held
        auto key = [&](int vk, bool down) {
            UINT scan = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
            PostMessageW(hwnd, down ? WM_KEYDOWN : WM_KEYUP, vk, 1 | (scan << 16) | (down ? 0 : 0xC0000000));
        };
        const int held[] = { VK_CONTROL, VK_MENU, VK_SHIFT };
        const int keys[] = { VK_F1, VK_F2, VK_F3, VK_F4, VK_TAB, VK_ESCAPE };
        const SDL_Scancode codes[] = { SDL_SCANCODE_F1, SDL_SCANCODE_F2, SDL_SCANCODE_F3, SDL_SCANCODE_F4,
                                       SDL_SCANCODE_TAB, SDL_SCANCODE_ESCAPE };
        for (int k : held) key(k, true);
        for (int k : keys) { key(k, true); key(k, false); }
        for (int k : held) key(k, false);
        run(300);
        for (SDL_Scancode c : codes) {
            CHECK(pressed[c]);
            CHECK((modsAtKey[c] & KMOD_CTRL) && (modsAtKey[c] & KMOD_ALT) && (modsAtKey[c] & KMOD_SHIFT));
        }
        CHECK(SDL_GetModState() == 0 || (SDL_GetModState() & (KMOD_CTRL | KMOD_ALT | KMOD_SHIFT)) == 0);
    }
    SDL_DestroyWindow(window);
    SDL_Quit();
    printf("%s (%d failures)\n", failures ? "RED" : "GREEN", failures);
    return failures != 0;
}
