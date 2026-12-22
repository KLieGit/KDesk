// Drives the real bar window over a dummy "stream" window. Everything happens on a
// separate, invisible Windows desktop with a pretend pointer: whoever is using the PC
// sees nothing and keeps their mouse.
#include <cstdio>
#include <map>
#include <vector>
#include <windows.h>

static POINT pointer;
static BOOL pretendGetCursorPos(POINT* p) { *p = pointer; return TRUE; }
#define GetCursorPos pretendGetCursorPos
#include "../app/kdesk/screenbar.cpp"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)
static void put(int x, int y) { pointer = {x, y}; }

static void wait(int ms)
{
    DWORD end = GetTickCount() + ms;
    do {
        MSG m;
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        Sleep(5);
    } while (GetTickCount() < end);
}

static void snapshot(HWND w, const char* path)
{
    RECT r; GetClientRect(w, &r);
    int width = r.right, height = r.bottom;
    HDC screen = GetDC(nullptr), dc = CreateCompatibleDC(screen);
    BITMAPINFO bi = {};
    bi.bmiHeader = { sizeof(BITMAPINFOHEADER), width, height, 1, 32, BI_RGB };
    void* bits;
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    SelectObject(dc, bmp);
    PrintWindow(w, dc, PW_CLIENTONLY);
    BITMAPFILEHEADER fh = { 0x4D42, DWORD(54 + width * height * 4), 0, 0, 54 };
    FILE* f = fopen(path, "wb");
    fwrite(&fh, sizeof(fh), 1, f); fwrite(&bi.bmiHeader, sizeof(bi.bmiHeader), 1, f);
    fwrite(bits, 4, width * height, f); fclose(f);
    DeleteObject(bmp); DeleteDC(dc); ReleaseDC(nullptr, screen);
}

static HWND bar() { return FindWindowW(L"KDeskScreenBar", nullptr); }
static RECT rectOf(HWND w) { RECT r = {}; GetWindowRect(w, &r); return r; }
static int height(HWND w) { RECT r = rectOf(w); return r.bottom - r.top; }
static int middle(HWND w) { RECT r = rectOf(w); return (r.left + r.right) / 2; }
static bool isOpen() { return bar() && IsWindowVisible(bar()) && height(bar()) > 20; }
// At rest: a thin line, small, but there
static bool isLine() { return bar() && IsWindowVisible(bar()) && height(bar()) >= 4 && height(bar()) <= 14; }
static bool loading() { HWND l = FindWindowW(L"KDeskLoading", nullptr); return l && IsWindowVisible(l); }

static void click(int x)
{
    RECT r; GetClientRect(bar(), &r);
    LPARAM at = MAKELPARAM(x, r.bottom / 2);
    SendMessageW(bar(), WM_LBUTTONDOWN, MK_LBUTTON, at);
    SendMessageW(bar(), WM_LBUTTONUP, 0, at);
}

int main()
{
    HDESK desktop = CreateDesktopW(L"KDeskTest", nullptr, nullptr, 0, GENERIC_ALL, nullptr);
    if (!desktop || !SetThreadDesktop(desktop)) { printf("RED: no test desktop (%lu)\n", GetLastError()); return 1; }
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSW wc = {};
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = L"KDeskTestOwner";
    wc.hbrBackground = (HBRUSH)GetStockObject(GRAY_BRUSH);
    RegisterClassW(&wc);
    HWND owner = CreateWindowExW(WS_EX_TOPMOST, wc.lpszClassName, L"owner", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                 100, 100, 900, 500, nullptr, nullptr, wc.hInstance, nullptr);
    auto origin = [&] { POINT p = {0, 0}; ClientToScreen(owner, &p); return p; };
    auto away = [&] { put(origin().x + 60, origin().y + 300); };
    std::vector<int> got;
    away();
    {
        KDesk::ScreenBar screenBar(owner, [&](KDesk::ScreenBar::Action a) { got.push_back(a); });
        wait(50);
        CHECK(bar());
        if (!bar()) return 1;
        CHECK(GetWindow(bar(), GW_OWNER) == owner);
        CHECK(SendMessageW(bar(), WM_MOUSEACTIVATE, 0, 0) == MA_NOACTIVATE);

        // Starts open, so one sees it, then shrinks to a line that never goes away
        CHECK(isOpen());
        wait(4500);
        CHECK(isLine());
        RECT client; GetClientRect(owner, &client);
        CHECK(rectOf(bar()).top == origin().y);      // flush with the top of the picture
        CHECK(abs(middle(bar()) - (origin().x + client.right / 2)) <= 1);
        snapshot(bar(), "out\\line.bmp");

        // Crossing it quickly does nothing; staying on it opens the bar
        put(middle(bar()), origin().y + 3);
        wait(80);
        away();
        wait(400);
        CHECK(isLine());
        put(middle(bar()) + 30, origin().y + 10);   // near the line is enough
        wait(500);
        CHECK(isOpen());

        away();
        wait(1200);
        SetCapture(owner);                       // as SDL does while a button is held
        put(middle(bar()), origin().y + 3);
        wait(600);
        CHECK(isLine());
        ReleaseCapture();
        wait(500);
        CHECK(isOpen());

        // Leaving for a moment keeps it; leaving for good closes it
        away();
        wait(300);
        CHECK(isOpen());
        put(middle(bar()), origin().y + 15);
        wait(1200);
        CHECK(isOpen());
        away();
        wait(1200);
        CHECK(isLine());

        // A click on the line opens it at once
        click(5);
        CHECK(isOpen());
        CHECK(got.empty());
        put(middle(bar()), origin().y + 15);
        wait(100);

        // Sweep: every button reachable, left to right
        RECT r; GetClientRect(bar(), &r);
        std::map<int, std::pair<int, int>> span;
        std::vector<int> order;
        for (int x = 0; x < r.right; x++) {
            size_t before = got.size();
            click(x);
            if (got.size() == before) continue;
            int a = got.back();
            if (order.empty() || order.back() != a) order.push_back(a);
            if (!span.count(a)) span[a] = {x, x};
            span[a].second = x;
        }
        CHECK((order == std::vector<int>{0, 1, 2, 3, 4, 5}));
        if (order.size() != 6) { printf("RED (%d failures)\n", failures); return 1; }
        auto centre = [&](int a) { return (span[a].first + span[a].second) / 2; };
        int pin = (span[4].second + span[5].first) / 2;     // between full screen and close
        int grip = span[0].first / 2;

        // The very top row of pixels works too: that's where a pointer thrown upwards ends
        got.clear();
        SendMessageW(bar(), WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(centre(4), 0));
        SendMessageW(bar(), WM_LBUTTONUP, 0, MAKELPARAM(centre(4), 0));
        CHECK((got == std::vector<int>{4}));
        // Pressing one button and releasing on another does nothing
        got.clear();
        SendMessageW(bar(), WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(centre(3), 10));
        SendMessageW(bar(), WM_LBUTTONUP, 0, MAKELPARAM(centre(5), 10));
        CHECK(got.empty());

        // Pinned, it stays; unpinned, it goes. The sweep clicked the pin many times: find its state
        away();
        wait(1200);
        bool wasPinned = isOpen();
        if (!wasPinned) { click(5); wait(50); click(pin); wait(1200); }
        CHECK(isOpen());
        CHECK(got.empty());
        snapshot(bar(), "out\\screenbar.bmp");
        click(pin);
        wait(1200);
        CHECK(isLine());

        // Dragging the grip slides it along the top and the line stays there too
        click(5);
        put(middle(bar()), origin().y + 15);
        wait(100);
        int before = middle(bar());
        SendMessageW(bar(), WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(grip, 10));
        put(rectOf(bar()).left + grip + 120, origin().y + 200);
        SendMessageW(bar(), WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(grip + 120, 190));
        SendMessageW(bar(), WM_LBUTTONUP, 0, MAKELPARAM(grip, 190));
        CHECK(abs(middle(bar()) - before - 120) <= 2);
        CHECK(rectOf(bar()).top == origin().y);
        int moved = middle(bar());
        away();
        wait(1200);
        CHECK(isLine());
        CHECK(abs(middle(bar()) - moved) <= 2);

        // It follows the stream window by itself, and stays inside
        SetWindowPos(owner, nullptr, 300, 200, 420, 400, SWP_NOZORDER);
        wait(200);
        CHECK(rectOf(bar()).top == origin().y);
        click(5);
        CHECK(rectOf(bar()).left >= origin().x);
        GetClientRect(owner, &client);
        CHECK(rectOf(bar()).right <= origin().x + client.right);

        // Another window lying over the stream doesn't open it
        away();
        wait(1200);
        CHECK(isLine());
        HWND over = CreateWindowExW(WS_EX_TOPMOST, wc.lpszClassName, L"over", WS_POPUP | WS_VISIBLE,
                                    300, 150, 420, 200, nullptr, nullptr, wc.hInstance, nullptr);
        put(middle(bar()), origin().y + 3);
        wait(600);
        CHECK(isLine());
        DestroyWindow(over);

        // Picking a screen shows a loading panel until the new picture arrives
        wait(600);
        CHECK(isOpen());
        got.clear();
        click(centre(2));
        CHECK((got == std::vector<int>{2}));
        CHECK(loading());
        snapshot(FindWindowW(L"KDeskLoading", nullptr), "out\\loading.bmp");
        wait(200);
        CHECK(loading());                    // no new picture yet
        KDesk::noteKeyFrame();
        wait(200);
        CHECK(!loading());
        click(centre(2));
        CHECK(!loading());                   // same screen again: nothing to wait for
        click(centre(0));
        CHECK(loading());
        wait(6500);
        CHECK(!loading());                   // gives up if no picture ever comes
        click(centre(0));
        CHECK(loading());                    // and doesn't claim that screen is the one shown
        KDesk::noteKeyFrame();
        wait(200);
    }
    CHECK(!bar());
    printf("%s (%d failures)\n", failures ? "RED" : "GREEN", failures);
    return failures != 0;
}
