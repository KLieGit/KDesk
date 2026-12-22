// Drives the real bar window: every button, no focus stealing, follows its owner
#include <cstdio>
#include <vector>
#include <windowsx.h>
#include "../app/kdesk/screenbar.h"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

static void pump()
{
    MSG m;
    while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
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
    SendMessageW(w, WM_PAINT, 0, 0);
    PrintWindow(w, dc, PW_CLIENTONLY);
    BITMAPFILEHEADER fh = { 0x4D42, DWORD(54 + width * height * 4), 0, 0, 54 };
    FILE* f = fopen(path, "wb");
    fwrite(&fh, sizeof(fh), 1, f); fwrite(&bi.bmiHeader, sizeof(bi.bmiHeader), 1, f);
    fwrite(bits, 4, width * height, f); fclose(f);
    DeleteObject(bmp); DeleteDC(dc); ReleaseDC(nullptr, screen);
}

int main()
{
    HWND owner = CreateWindowExW(0, L"STATIC", L"owner", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                 100, 100, 900, 500, nullptr, nullptr, GetModuleHandle(nullptr), nullptr);
    std::vector<int> got;
    {
        KDesk::ScreenBar bar(owner, [&](KDesk::ScreenBar::Action a) { got.push_back(a); });
        pump();
        HWND w = FindWindowW(L"KDeskScreenBar", nullptr);
        CHECK(w && IsWindowVisible(w));
        if (!w) return 1;
        CHECK(GetWindow(w, GW_OWNER) == owner);
        CHECK(SendMessageW(w, WM_MOUSEACTIVATE, 0, 0) == MA_NOACTIVATE);

        RECT r; GetClientRect(w, &r);
        // Sweep the middle line: every button must be reachable, left to right
        std::vector<int> order;
        for (int x = 0; x < r.right; x += 2) {
            size_t before = got.size();
            SendMessageW(w, WM_LBUTTONUP, 0, MAKELPARAM(x, r.bottom / 2));
            if (got.size() > before && (order.empty() || order.back() != got.back())) order.push_back(got.back());
            if (!IsWindowVisible(w)) {   // reached the fold button: reopen and stop
                SendMessageW(w, WM_LBUTTONUP, 0, MAKELPARAM(x, r.bottom / 2));
                break;
            }
        }
        CHECK((order == std::vector<int>{0, 1, 2, 3, 4, 5}));
        size_t n = got.size();
        SendMessageW(w, WM_LBUTTONUP, 0, MAKELPARAM(1, 1));
        CHECK(got.size() == n);   // the margin does nothing

        RECT first; GetWindowRect(w, &first);
        SetWindowPos(owner, nullptr, 300, 200, 700, 400, SWP_NOZORDER);
        bar.reposition();
        RECT second; GetWindowRect(w, &second);
        POINT origin = {0, 0}; ClientToScreen(owner, &origin);
        RECT client; GetClientRect(owner, &client);
        CHECK(second.left != first.left);
        CHECK(abs((second.left + second.right) / 2 - (origin.x + client.right / 2)) <= 1);

        // Folding hides the whole bar: nothing left to see or to click on the remote screen
        GetClientRect(w, &r);
        RECT open; GetWindowRect(w, &open);
        POINT saved; GetCursorPos(&saved);
        auto wait0 = [&](int ms) { DWORD end = GetTickCount() + ms; while (GetTickCount() < end) { pump(); Sleep(10); } };
        POINT top = {0, 0}; ClientToScreen(owner, &top);
        RECT cr; GetClientRect(owner, &cr);
        int mid = top.x + cr.right / 2;
        SetForegroundWindow(owner);
        SetCursorPos(mid, top.y + 200);
        int foldX = r.right * 349 / 364;
        size_t before = got.size();
        SendMessageW(w, WM_LBUTTONUP, 0, MAKELPARAM(foldX, r.bottom / 2));
        wait0(300);
        CHECK(!IsWindowVisible(w));
        bar.reposition();                       // moving the stream window keeps it folded
        CHECK(!IsWindowVisible(w));
        // The real pointer goes to the top, well beside the centre: the whole bar comes back
        SetCursorPos(mid + 100, top.y + 2);
        wait0(400);
        CHECK(IsWindowVisible(w));
        RECT peek; GetWindowRect(w, &peek);
        CHECK(peek.right - peek.left == open.right - open.left);
        CHECK(peek.bottom - peek.top == open.bottom - open.top);
        // It stays while the pointer is on it, and leaves with it
        SetCursorPos((peek.left + peek.right) / 2, (peek.top + peek.bottom) / 2);
        wait0(1200);
        CHECK(IsWindowVisible(w));
        SetCursorPos(mid, top.y + 250);
        wait0(1200);
        CHECK(!IsWindowVisible(w));
        // The same button, while peeking, keeps it open for good
        SetCursorPos(mid, top.y + 2);
        wait0(400);
        SendMessageW(w, WM_LBUTTONUP, 0, MAKELPARAM(foldX, r.bottom / 2));
        SetCursorPos(mid, top.y + 250);
        wait0(1200);
        CHECK(IsWindowVisible(w));
        CHECK(got.size() == before);            // folding and opening send nothing to the PC
        SetCursorPos(saved.x, saved.y);
        GetClientRect(w, &r);

        // Picking another screen shows a loading panel until the new picture arrives
        auto click = [&](int action) {   // the centre of that button, nothing else
            size_t n0 = got.size();
            int x = r.right * (6 + action * 52 + 26) / 364;
            SendMessageW(w, WM_LBUTTONUP, 0, MAKELPARAM(x, r.bottom / 2));
            return got.size() == n0 + 1 && got.back() == action;
        };
        auto loading = []() { HWND l = FindWindowW(L"KDeskLoading", nullptr); return l && IsWindowVisible(l); };
        auto wait = [&](int ms) { DWORD end = GetTickCount() + ms; while (GetTickCount() < end) { pump(); Sleep(10); } };
        CHECK(click(2));
        CHECK(loading());
        HWND l = FindWindowW(L"KDeskLoading", nullptr);
        if (l) snapshot(l, "out\\loading.bmp");
        wait(200);
        CHECK(loading());                    // no new picture yet
        KDesk::noteKeyFrame();
        wait(200);
        CHECK(!loading());
        CHECK(click(2));
        CHECK(!loading());                   // same screen again: nothing to wait for
        CHECK(click(0));
        CHECK(loading());
        wait(6500);
        CHECK(!loading());                   // gives up if no picture ever comes

        // Click the second screen so the picture shows it selected
        for (int x = 0; x < r.right; x++) {
            SendMessageW(w, WM_LBUTTONUP, 0, MAKELPARAM(x, r.bottom / 2));
            if (!got.empty() && got.back() == 1) break;
        }
        snapshot(w, "out\\screenbar.bmp");
    }
    CHECK(!FindWindowW(L"KDeskScreenBar", nullptr));
    printf("%s (%d failures)\n", failures ? "RED" : "GREEN", failures);
    return failures != 0;
}
