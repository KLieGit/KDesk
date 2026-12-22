#include "screenbar.h"
#include <windowsx.h>
#include <atomic>
#include <cmath>

namespace KDesk {

static const wchar_t* const kClassName = L"KDeskScreenBar";
static const wchar_t* const kLoadingClass = L"KDeskLoading";
static const int kLoadingW = 210, kLoadingH = 52;
static const ULONGLONG kGiveUpMs = 6000;  // e.g. that screen doesn't exist on the PC
static std::atomic<unsigned> s_KeyFrames{0};
static const int kButtons = 6;
static const int kButtonW = 52, kButtonH = 40, kPad = 6, kGap = 10;
static const int kFold = kButtons, kFoldW = 30;        // the fold button follows the others
static const int kReachW = 400, kReachH = 12;         // where the pointer calls it back

bool ScreenBar::s_Folded = false;

void noteKeyFrame()
{
    s_KeyFrames++;
}

ScreenBar::ScreenBar(HWND owner, std::function<void(Action)> onAction)
    : m_Owner(owner), m_OnAction(std::move(onAction))
{
    WNDCLASSW wc = {};
    wc.lpfnWndProc = wndProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = kClassName;
    RegisterClassW(&wc);  // fails harmlessly on the second session
    wc.lpszClassName = kLoadingClass;
    RegisterClassW(&wc);

    m_Window = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, kClassName, L"", WS_POPUP,
                               0, 0, 0, 0, owner, nullptr, wc.hInstance, this);
    reposition();
    // Polling, so it doesn't depend on which window the mouse messages go to
    SetTimer(m_Window, 1, 100, nullptr);
}

ScreenBar::~ScreenBar()
{
    if (m_Loading) {
        DestroyWindow(m_Loading);
    }
    if (m_Window) {
        DestroyWindow(m_Window);
    }
}

RECT ScreenBar::buttonRect(int i) const
{
    // A wider gap separates the screens from the other buttons
    int x = px(kPad + i * kButtonW + (i >= 3 ? kGap : 0));
    return { x, px(kPad), x + px(i == kFold ? kFoldW : kButtonW), px(kPad + kButtonH) };
}

int ScreenBar::buttonAt(POINT p) const
{
    for (int i = 0; i <= kFold; i++) {
        RECT r = buttonRect(i);
        if (PtInRect(&r, p)) {
            return i;
        }
    }
    return -1;
}

void ScreenBar::reposition()
{
    if (!m_Window) {
        return;
    }

    UINT dpi = GetDpiForWindow(m_Owner);
    m_Dpi = dpi ? dpi : 96;

    RECT client;
    GetClientRect(m_Owner, &client);
    POINT origin = { 0, 0 };
    ClientToScreen(m_Owner, &origin);

    int w = px(2 * kPad + kButtons * kButtonW + kGap + kFoldW);
    int h = px(2 * kPad + kButtonH);
    SetWindowRgn(m_Window, CreateRoundRectRgn(0, 0, w + 1, h + 1, px(18), px(18)), TRUE);
    bool shown = !s_Folded || m_Peek;
    SetWindowPos(m_Window, HWND_TOP, origin.x + (client.right - w) / 2, streamTop() + px(8), w, h,
                 SWP_NOACTIVATE | (shown ? SWP_SHOWWINDOW : SWP_HIDEWINDOW));
    InvalidateRect(m_Window, nullptr, FALSE);
    placeLoading();
}

// The highest point the pointer can reach over the stream. In full screen it may be
// confined to the picture, below the black band of a screen with another shape.
int ScreenBar::streamTop() const
{
    POINT origin = { 0, 0 };
    ClientToScreen(m_Owner, &origin);
    RECT clip;
    return GetClipCursor(&clip) && clip.top > origin.y ? clip.top : origin.y;
}

void ScreenBar::tickFolded()
{
    POINT p;
    if (!s_Folded || IsIconic(m_Owner) || !GetCursorPos(&p)) {
        return;
    }

    RECT area;
    if (m_Peek) {
        // Stay while the pointer is on the bar or just around it
        GetWindowRect(m_Window, &area);
        area.top = streamTop();
        InflateRect(&area, px(24), 0);
        area.bottom += px(24);
    }
    else {
        RECT client;
        GetClientRect(m_Owner, &client);
        POINT origin = { 0, 0 };
        ClientToScreen(m_Owner, &origin);
        int mid = origin.x + client.right / 2;
        area = { mid - px(kReachW / 2), streamTop(), mid + px(kReachW / 2), streamTop() + px(kReachH) };
    }

    if (bool(PtInRect(&area, p)) != m_Peek) {
        m_Peek = !m_Peek;
        reposition();
    }
}

void ScreenBar::showLoading(int screen)
{
    if (!m_Loading) {
        m_Loading = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TRANSPARENT | WS_EX_LAYERED,
                                    kLoadingClass, L"", WS_POPUP, 0, 0, 0, 0, m_Owner, nullptr,
                                    GetModuleHandle(nullptr), this);
        if (!m_Loading) {
            return;
        }
        SetLayeredWindowAttributes(m_Loading, 0, 240, LWA_ALPHA);
    }

    wchar_t text[] = L"\u00c9cran 0\u2026";
    text[6] = wchar_t(L'1' + screen);
    SetWindowTextW(m_Loading, text);
    m_KeyFramesAtClick = s_KeyFrames;
    m_LoadingSince = GetTickCount64();
    SetTimer(m_Loading, 1, 40, nullptr);
    placeLoading();
    ShowWindow(m_Loading, SW_SHOWNOACTIVATE);
}

void ScreenBar::placeLoading()
{
    if (!m_Loading) {
        return;
    }

    RECT client;
    GetClientRect(m_Owner, &client);
    POINT origin = { 0, 0 };
    ClientToScreen(m_Owner, &origin);

    int w = px(kLoadingW), h = px(kLoadingH);
    SetWindowRgn(m_Loading, CreateRoundRectRgn(0, 0, w + 1, h + 1, h, h), TRUE);
    SetWindowPos(m_Loading, HWND_TOP, origin.x + (client.right - w) / 2, origin.y + (client.bottom - h) / 2,
                 w, h, SWP_NOACTIVATE);
}

void ScreenBar::tickLoading()
{
    if (s_KeyFrames != m_KeyFramesAtClick || GetTickCount64() - m_LoadingSince > kGiveUpMs) {
        KillTimer(m_Loading, 1);
        ShowWindow(m_Loading, SW_HIDE);
    }
    else {
        InvalidateRect(m_Loading, nullptr, FALSE);
    }
}

void ScreenBar::paintLoading(HDC dc)
{
    RECT all;
    GetClientRect(m_Loading, &all);
    SetDCBrushColor(dc, RGB(20, 22, 27));
    FillRect(dc, &all, (HBRUSH)GetStockObject(DC_BRUSH));

    // Spinner: three quarters of a circle turning once a second
    const double turn = 6.283185307179586;
    double a = (GetTickCount64() % 1000) / 1000.0 * turn;
    int cx = px(30), cy = (all.bottom) / 2, radius = px(11);
    HPEN pen = CreatePen(PS_SOLID, px(3), RGB(242, 243, 246));
    HGDIOBJ oldPen = SelectObject(dc, pen);
    MoveToEx(dc, cx + int(radius * cos(a)), cy + int(radius * sin(a)), nullptr);
    for (int i = 1; i <= 18; i++) {
        double b = a + turn * 0.75 * i / 18;
        LineTo(dc, cx + int(radius * cos(b)), cy + int(radius * sin(b)));
    }
    SelectObject(dc, oldPen);
    DeleteObject(pen);

    HFONT font = CreateFontW(-px(16), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                             CLEARTYPE_QUALITY, 0, L"Segoe UI");
    HGDIOBJ oldFont = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(242, 243, 246));
    wchar_t text[32] = {};
    GetWindowTextW(m_Loading, text, 32);
    RECT label = { px(56), 0, all.right - px(10), all.bottom };
    DrawTextW(dc, text, -1, &label, DT_VCENTER | DT_SINGLELINE);
    SelectObject(dc, oldFont);
    DeleteObject(font);
}

void ScreenBar::paint(HDC dc)
{
    RECT all;
    GetClientRect(m_Window, &all);
    SetDCBrushColor(dc, RGB(20, 22, 27));
    FillRect(dc, &all, (HBRUSH)GetStockObject(DC_BRUSH));

    HFONT icons = CreateFontW(-px(17), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                              CLEARTYPE_QUALITY, 0, L"Segoe MDL2 Assets");
    HFONT digits = CreateFontW(-px(13), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                               CLEARTYPE_QUALITY, 0, L"Segoe UI");
    SetBkMode(dc, TRANSPARENT);
    HGDIOBJ oldFont = SelectObject(dc, icons);
    HGDIOBJ oldPen = SelectObject(dc, GetStockObject(DC_PEN));
    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(DC_BRUSH));

    for (int i = 0; i <= kFold; i++) {
        RECT r = buttonRect(i);
        bool active = i == m_Active;
        bool close = i == Close;
        if (active || close) {
            COLORREF fill = close ? RGB(214, 69, 61) : RGB(242, 243, 246);
            SetDCBrushColor(dc, fill);
            SetDCPenColor(dc, fill);
            RoundRect(dc, r.left, r.top, r.right, r.bottom, px(14), px(14));
        }
        COLORREF ink = active ? RGB(20, 22, 27) : close ? RGB(255, 255, 255) : RGB(174, 179, 192);
        SetTextColor(dc, ink);

        if (i <= Screen3) {
            // A little monitor carrying the screen number
            int cx = (r.left + r.right) / 2;
            RECT monitor = { cx - px(15), r.top + px(8), cx + px(15), r.top + px(28) };
            SetDCPenColor(dc, ink);
            SetDCBrushColor(dc, active ? RGB(242, 243, 246) : RGB(20, 22, 27));
            RoundRect(dc, monitor.left, monitor.top, monitor.right, monitor.bottom, px(5), px(5));
            MoveToEx(dc, cx - px(6), r.top + px(32), nullptr);
            LineTo(dc, cx + px(6), r.top + px(32));
            wchar_t digit[] = { wchar_t(L'1' + i), 0 };
            SelectObject(dc, digits);
            DrawTextW(dc, digit, 1, &monitor, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        else {
            // Paste, FullScreen, ChromeClose
            const wchar_t* glyph = i == Paste ? L"\xE77F" : i == FullScreen ? L"\xE740"
                                 : i == kFold ? (s_Folded ? L"\xE718" : L"\xE70E")  // Pin, ChevronUp
                                 : L"\xE8BB";
            SelectObject(dc, icons);
            DrawTextW(dc, glyph, 1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
    }

    SelectObject(dc, oldFont);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(icons);
    DeleteObject(digits);
}

LRESULT CALLBACK ScreenBar::wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_NCCREATE) {
        auto create = reinterpret_cast<CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
    }

    auto self = reinterpret_cast<ScreenBar*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (!self) {
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    switch (msg) {
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;  // the keyboard stays with the stream

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        if (hwnd == self->m_Window) {
            self->paint(dc);
        }
        else {
            self->paintLoading(dc);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_TIMER:
        if (hwnd == self->m_Window) {
            self->tickFolded();
        }
        else {
            self->tickLoading();
        }
        return 0;

    case WM_LBUTTONUP: {
        int button = self->buttonAt({ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) });
        if (button == kFold) {
            s_Folded = !s_Folded;
            self->m_Peek = false;
            self->reposition();
        }
        else if (button >= 0) {
            if (button <= Screen3 && button != self->m_Active) {
                self->showLoading(button);
                self->m_Active = button;
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            self->m_OnAction(static_cast<Action>(button));
        }
        return 0;
    }
    }

    return DefWindowProcW(hwnd, msg, wp, lp);
}

}
