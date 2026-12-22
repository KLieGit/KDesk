#pragma once
#include <functional>
#include <windows.h>

namespace KDesk {

// Called by the video decoder: a new picture (key frame) has arrived. Any thread.
void noteKeyFrame();

// Floating bar above the stream window: screens 1/2/3, paste, full screen, close,
// and a button that folds it away. Folded, the whole bar comes back while the
// pointer is at the top of the stream; the same button then keeps it open.
// After a screen change, a loading panel stays up until the new picture arrives.
// It's a plain owned Win32 window, so it works with every video renderer and
// gets its messages from SDL's own message pump. It never takes the focus.
class ScreenBar
{
public:
    enum Action { Screen1, Screen2, Screen3, Paste, FullScreen, Close };

    ScreenBar(HWND owner, std::function<void(Action)> onAction);
    ~ScreenBar();
    ScreenBar(const ScreenBar&) = delete;
    ScreenBar& operator=(const ScreenBar&) = delete;

    void reposition();  // call when the stream window moves or resizes

private:
    static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    void paint(HDC dc);
    void tickFolded();
    int streamTop() const;
    void showLoading(int screen);
    void placeLoading();
    void paintLoading(HDC dc);
    void tickLoading();
    RECT buttonRect(int index) const;
    int buttonAt(POINT p) const;
    int px(int v) const { return MulDiv(v, m_Dpi, 96); }

    HWND m_Owner;
    HWND m_Window = nullptr;
    std::function<void(Action)> m_OnAction;
    int m_Dpi = 96;
    int m_Active = -1;  // unknown until a screen is picked
    bool m_Peek = false;   // folded, but shown because the pointer is up there
    static bool s_Folded;  // kept from one session to the next while KDesk runs
    HWND m_Loading = nullptr;
    unsigned m_KeyFramesAtClick = 0;
    ULONGLONG m_LoadingSince = 0;
};

}
