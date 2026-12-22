#include "screenbar.h"
#include <windowsx.h>
#include <commctrl.h>
#include <algorithm>
#include <atomic>
#include <cmath>

namespace KDesk {

static const wchar_t* const kClassName = L"KDeskScreenBar";
static const wchar_t* const kLoadingClass = L"KDeskLoading";
static const int kLoadingW = 210, kLoadingH = 52;
static const ULONGLONG kGiveUpMs = 6000;  // e.g. that screen doesn't exist on the PC
static std::atomic<unsigned> s_KeyFrames{0};

// The other buttons, after ScreenBar::Action
static const int kGrip = 6, kPin = 7, kButtons = 8;
// Left edge and width of each button, in the order Screen1..Close, grip, pin
static const int kLeft[kButtons] = { 24, 54, 84, 123, 153, 213, 4, 183 };
static const int kWidth[kButtons] = { 28, 28, 28, 28, 28, 28, 18, 28 };
static const int kSeparator = 117;
static const int kBarW = 245, kBarH = 34, kPad = 3;
static const int kLineW = 48, kLineH = 7;
static const int kNearX = 20, kNearY = 12;   // the line is easier to reach than it looks
static const ULONGLONG kOpenMs = 200, kCloseMs = 700, kFirstMs = 3000;

static const COLORREF kDark = RGB(20, 21, 26), kLight = RGB(242, 243, 246), kRed = RGB(224, 41, 59);

bool ScreenBar::s_Pinned = false;
double ScreenBar::s_Position = 0.5;

void noteKeyFrame()
{
    s_KeyFrames++;
}

ScreenBar::ScreenBar(HWND owner, std::function<void(Action)> onAction)
    : m_Owner(owner), m_OnAction(std::move(onAction)), m_Since(GetTickCount64() + kFirstMs)
{
    WNDCLASSW wc = {};
    wc.lpfnWndProc = wndProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = kClassName;
    RegisterClassW(&wc);  // fails harmlessly on the second session
    wc.lpszClassName = kLoadingClass;
    RegisterClassW(&wc);

    m_Window = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_LAYERED, kClassName, L"", WS_POPUP,
                               0, 0, 0, 0, owner, nullptr, wc.hInstance, this);
    if (!m_Window) {
        return;
    }

    INITCOMMONCONTROLSEX controls = { sizeof(controls), ICC_BAR_CLASSES };
    InitCommonControlsEx(&controls);
    m_Tooltips = CreateWindowExW(WS_EX_TOPMOST | WS_EX_NOACTIVATE, TOOLTIPS_CLASSW, nullptr,
                                 WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX, 0, 0, 0, 0,
                                 m_Window, nullptr, wc.hInstance, nullptr);
    for (int i = 0; i < kButtons; i++) {
        TTTOOLINFOW tool = { TTTOOLINFOW_V1_SIZE, TTF_SUBCLASS, m_Window, UINT_PTR(i) };
        tool.lpszText = LPSTR_TEXTCALLBACKW;
        SendMessageW(m_Tooltips, TTM_ADDTOOLW, 0, LPARAM(&tool));
    }

    reposition();
    // Polling, so it doesn't depend on which window the mouse messages go to
    SetTimer(m_Window, 1, 40, nullptr);
}

ScreenBar::~ScreenBar()
{
    if (m_Loading) {
        DestroyWindow(m_Loading);
    }
    if (m_Window) {
        DestroyWindow(m_Window);  // and its tooltips
    }
}

RECT ScreenBar::buttonRect(int button) const
{
    int x = px(kLeft[button]);
    return { x, px(kPad), x + px(kWidth[button]), px(kBarH - kPad) };
}

// The whole height counts, up to the edge of the screen: the pointer stops there by itself
int ScreenBar::buttonAt(int x) const
{
    for (int i = 0; m_Open && i < kButtons; i++) {
        RECT r = buttonRect(i);
        if (x >= r.left && x < r.right) {
            return i;
        }
    }
    return -1;
}

bool ScreenBar::isFullScreen() const
{
    return (GetWindowLongW(m_Owner, GWL_STYLE) & WS_CAPTION) != WS_CAPTION;
}

const wchar_t* ScreenBar::tooltip(int button) const
{
    switch (button) {
    case Screen1: return L"\u00c9cran 1";
    case Screen2: return L"\u00c9cran 2";
    case Screen3: return L"\u00c9cran 3";
    case Paste: return L"Coller le texte copi\u00e9";
    case FullScreen: return isFullScreen() ? L"Quitter le plein \u00e9cran" : L"Plein \u00e9cran";
    case Close: return L"Fermer la session";
    case kGrip: return L"D\u00e9placer la barre";
    case kPin: return s_Pinned ? L"Ne plus garder ouverte" : L"Garder ouverte";
    }
    return L"";
}

void ScreenBar::updateTooltips()
{
    for (int i = 0; i < kButtons; i++) {
        TTTOOLINFOW tool = { TTTOOLINFOW_V1_SIZE, 0, m_Window, UINT_PTR(i) };
        if (m_Open) {
            tool.rect = buttonRect(i);
            tool.rect.top = 0;
        }
        SendMessageW(m_Tooltips, TTM_NEWTOOLRECTW, 0, LPARAM(&tool));
    }
}

void ScreenBar::reposition()
{
    // Minimized, the stream window has no size; Windows hides the bar with it
    if (!m_Window || IsIconic(m_Owner)) {
        return;
    }

    UINT dpi = GetDpiForWindow(m_Owner);
    m_Dpi = dpi ? dpi : 96;
    GetClientRect(m_Owner, &m_Stream);
    MapWindowPoints(m_Owner, nullptr, reinterpret_cast<POINT*>(&m_Stream), 2);

    int w = px(m_Open ? kBarW : kLineW), h = px(m_Open ? kBarH : kLineH), round = px(m_Open ? 20 : 12);
    int width = m_Stream.right - m_Stream.left;
    // Z order is left alone: moving the bar to the top would bring the stream window along.
    // The open bar decides how far it can go, so that the line stays right above its middle
    int half = (std::min)(px(kBarW), width) / 2;
    int middle = std::clamp(int(width * s_Position), half, width - half);

    // Rounded at the bottom only: the top of the region is cut off
    SetWindowRgn(m_Window, CreateRoundRectRgn(0, -round, w + 1, h + 1, round, round), TRUE);
    SetLayeredWindowAttributes(m_Window, 0, m_Open ? 235 : 190, LWA_ALPHA);
    SetWindowPos(m_Window, nullptr, m_Stream.left + (std::max)(0, middle - w / 2), m_Stream.top, w, h,
                 SWP_NOACTIVATE | SWP_NOZORDER | SWP_SHOWWINDOW);
    InvalidateRect(m_Window, nullptr, FALSE);
    updateTooltips();
    placeLoading();
}

void ScreenBar::open(bool opened)
{
    m_Open = opened;
    m_Hover = -1;
    m_Since = 0;
    reposition();
}

void ScreenBar::tick()
{
    // Follow the stream window, wherever its new place comes from
    RECT stream;
    GetClientRect(m_Owner, &stream);
    MapWindowPoints(m_Owner, nullptr, reinterpret_cast<POINT*>(&stream), 2);
    if (!EqualRect(&stream, &m_Stream)) {
        reposition();
    }

    POINT p;
    if (IsIconic(m_Owner) || m_Pressed >= 0 || !GetCursorPos(&p)) {
        return;
    }

    RECT area;
    GetWindowRect(m_Window, &area);
    InflateRect(&area, px(kNearX), 0);
    area.bottom += px(kNearY);
    HWND under = WindowFromPoint(p);
    bool there = PtInRect(&area, p) && (under == m_Window || under == m_Owner);

    POINT inside = p;
    ScreenToClient(m_Window, &inside);
    int hover = under == m_Window ? (m_Open ? buttonAt(inside.x) : 0) : -1;
    if (hover != m_Hover) {
        m_Hover = hover;
        InvalidateRect(m_Window, nullptr, FALSE);
    }

    ULONGLONG now = GetTickCount64();
    // Dragging something up there on the PC isn't a call for the bar either
    bool dragging = !m_Open && GetCapture() == m_Owner;
    if (there == m_Open || (m_Open && s_Pinned) || dragging) {
        m_Since = 0;
    }
    else if (!m_Since) {
        m_Since = now;
    }
    else if (now >= m_Since + (m_Open ? kCloseMs : kOpenMs)) {
        open(!m_Open);
    }
}

void ScreenBar::press(int button)
{
    if (button == kPin) {
        s_Pinned = !s_Pinned;
        InvalidateRect(m_Window, nullptr, FALSE);
        return;
    }
    if (button < 0 || button == kGrip) {
        return;
    }
    if (button <= Screen3 && button != m_Active) {
        m_Previous = m_Active;
        m_Active = button;
        InvalidateRect(m_Window, nullptr, FALSE);
        showLoading(button);
    }
    m_OnAction(static_cast<Action>(button));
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

    int w = px(kLoadingW), h = px(kLoadingH);
    SetWindowRgn(m_Loading, CreateRoundRectRgn(0, 0, w + 1, h + 1, h, h), TRUE);
    SetWindowPos(m_Loading, nullptr, (m_Stream.left + m_Stream.right - w) / 2, (m_Stream.top + m_Stream.bottom - h) / 2,
                 w, h, SWP_NOACTIVATE | SWP_NOZORDER);
}

void ScreenBar::tickLoading()
{
    bool arrived = s_KeyFrames != m_KeyFramesAtClick;
    if (arrived || GetTickCount64() - m_LoadingSince > kGiveUpMs) {
        if (!arrived) {
            m_Active = m_Previous;
            InvalidateRect(m_Window, nullptr, FALSE);
        }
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
    SetDCBrushColor(dc, kDark);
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
    auto fill = [dc](const RECT& r, COLORREF color) {
        SetDCBrushColor(dc, color);
        FillRect(dc, &r, (HBRUSH)GetStockObject(DC_BRUSH));
    };

    if (!m_Open) {
        // Dark with a light rim: seen on white as on black
        fill(all, m_Hover >= 0 ? kRed : kDark);
        HRGN shape = CreateRectRgn(0, 0, 0, 0);
        GetWindowRgn(m_Window, shape);
        SetDCBrushColor(dc, kLight);
        FrameRgn(dc, shape, (HBRUSH)GetStockObject(DC_BRUSH), 1, 1);
        DeleteObject(shape);
        return;
    }

    fill(all, kDark);
    fill({ px(kSeparator), px(9), px(kSeparator) + 1, px(25) }, RGB(58, 62, 72));

    HFONT icons = CreateFontW(-px(14), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                              CLEARTYPE_QUALITY, 0, L"Segoe MDL2 Assets");
    HFONT digits = CreateFontW(-px(14), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                               CLEARTYPE_QUALITY, 0, L"Segoe UI");
    SetBkMode(dc, TRANSPARENT);
    HGDIOBJ oldFont = SelectObject(dc, icons);
    HGDIOBJ oldPen = SelectObject(dc, GetStockObject(DC_PEN));
    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(DC_BRUSH));

    for (int i = 0; i < kButtons; i++) {
        RECT r = buttonRect(i);
        bool on = i == m_Active || (i == kPin && s_Pinned);
        bool hot = i == m_Hover;
        if (on || hot) {
            COLORREF back = on ? kLight : i == Close ? kRed : i == m_Pressed ? RGB(80, 84, 96) : RGB(54, 57, 66);
            SetDCBrushColor(dc, back);
            SetDCPenColor(dc, back);
            RoundRect(dc, r.left, r.top, r.right, r.bottom, px(12), px(12));
        }
        SetTextColor(dc, on ? kDark : i == kGrip ? RGB(125, 129, 142) : kLight);

        wchar_t text[2] = {};
        if (i <= Screen3) {
            text[0] = wchar_t(L'1' + i);
        }
        else {
            text[0] = i == Paste ? L'\xE77F' : i == FullScreen ? (isFullScreen() ? L'\xE73F' : L'\xE740')
                    : i == Close ? L'\xE8BB' : i == kPin ? L'\xE718' : L'\xE784';  // Pin, GripperBarVertical
        }
        SelectObject(dc, i <= Screen3 ? digits : icons);
        DrawTextW(dc, text, 1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOCLIP);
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
            self->tick();
        }
        else {
            self->tickLoading();
        }
        return 0;

    case WM_LBUTTONDOWN:
        if (hwnd != self->m_Window) {
            break;
        }
        if (!self->m_Open) {
            self->open(true);
            return 0;
        }
        self->m_Pressed = self->buttonAt(GET_X_LPARAM(lp));
        if (self->m_Pressed >= 0) {
            self->m_GrabX = GET_X_LPARAM(lp);
            SetCapture(hwnd);
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;

    case WM_MOUSEMOVE:
        if (hwnd == self->m_Window && self->m_Pressed == kGrip) {
            POINT p = { GET_X_LPARAM(lp), 0 };
            ClientToScreen(hwnd, &p);
            int width = self->m_Stream.right - self->m_Stream.left;
            int half = self->px(kBarW) / 2;
            int middle = p.x - self->m_GrabX + half - self->m_Stream.left;
            if (width > 2 * half) {
                s_Position = std::clamp(double(middle), double(half), double(width - half)) / width;
                self->reposition();
            }
        }
        break;

    case WM_LBUTTONUP: {
        if (hwnd != self->m_Window) {
            break;
        }
        int pressed = self->m_Pressed;
        ReleaseCapture();  // clears m_Pressed
        if (pressed >= 0 && pressed == self->buttonAt(GET_X_LPARAM(lp))) {
            self->press(pressed);
        }
        return 0;
    }

    case WM_CAPTURECHANGED:
        self->m_Pressed = -1;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;

    case WM_NOTIFY: {
        auto info = reinterpret_cast<NMTTDISPINFOW*>(lp);
        if (info->hdr.code == TTN_GETDISPINFOW) {
            info->lpszText = const_cast<wchar_t*>(self->tooltip(int(info->hdr.idFrom)));
            return 0;
        }
        break;
    }
    }

    return DefWindowProcW(hwnd, msg, wp, lp);
}

}
