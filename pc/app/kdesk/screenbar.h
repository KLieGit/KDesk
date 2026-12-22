#pragma once
#include <functional>
#include <windows.h>

namespace KDesk {

// Called by the video decoder: a new picture (key frame) has arrived. Any thread.
void noteKeyFrame();

// Bar at the top of the stream window: screens 1/2/3, paste, full screen, pin, close.
// At rest it's a thin line that never disappears; the pointer staying on it, or a
// click, opens it, and it closes again once the pointer has left, unless pinned.
// The grip slides it along the top edge.
// After a screen change, a loading panel stays up until the new picture arrives.
// It's a plain owned Win32 window, so it works with every video renderer and
// gets its messages from SDL's own message pump. It never takes the focus.
// onAction runs inside that pump: it must not tear the stream window down.
class ScreenBar
{
public:
    enum Action { Screen1, Screen2, Screen3, Paste, FullScreen, Close };

    ScreenBar(HWND owner, std::function<void(Action)> onAction);
    ~ScreenBar();
    ScreenBar(const ScreenBar&) = delete;
    ScreenBar& operator=(const ScreenBar&) = delete;

    void reposition();  // call when the stream window moves or resizes
    const wchar_t* tooltip(int button) const;

private:
    static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    void paint(HDC dc);
    void tick();
    void open(bool opened);
    void press(int button);
    bool isFullScreen() const;
    void updateTooltips();
    void showLoading(int screen);
    void placeLoading();
    void paintLoading(HDC dc);
    void tickLoading();
    RECT buttonRect(int button) const;
    int buttonAt(int x) const;
    int px(int v) const { return MulDiv(v, m_Dpi, 96); }

    HWND m_Owner;
    HWND m_Window = nullptr;
    HWND m_Tooltips = nullptr;
    std::function<void(Action)> m_OnAction;
    int m_Dpi = 96;
    int m_Active = -1;    // screen last picked; unknown at first
    int m_Previous = -1;  // the one before, if that screen turns out not to exist
    int m_Hover = -1;
    int m_Pressed = -1;
    int m_GrabX = 0;      // where the grip was taken, from the bar's left edge
    bool m_Open = true;   // shown at first, so one knows it's there
    ULONGLONG m_Since;    // when the pointer came (closed) or left (open); 0 if it didn't
    RECT m_Stream = {};   // the stream window's client area on the screen
    // Kept from one session to the next while KDesk runs
    static bool s_Pinned;
    static double s_Position;  // centre of the bar, 0 to 1 along the top edge
    HWND m_Loading = nullptr;
    unsigned m_KeyFramesAtClick = 0;
    ULONGLONG m_LoadingSince = 0;
};

}
