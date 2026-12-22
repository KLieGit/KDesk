#pragma once
#include <QImage>
#include <QRect>
#include <functional>
#include "barlayout.h"

namespace KDesk {

// The screen bar where there's no small window to put over the stream (Wayland forbids
// it): drawn into the picture, as a strip along the top. Same look and rules as
// ScreenBar. It knows neither SDL nor the session: feed it the pointer and the time.
class OverlayBar
{
public:
    OverlayBar(std::function<void(int)> onAction, unsigned now);

    void resize(int width, int height, bool fullScreen);
    // Call often. held: a mouse button is down over the stream
    void tick(unsigned now, bool inside, int x, int y, bool held);
    // These return true if the event was for the bar: the PC must not get it
    bool mouseMove(int x, int y, bool held);
    bool mouseButton(int x, int y, bool left, bool down);
    bool hasPointer() const { return m_Grabbed || m_Hover >= 0; }

    void redraw() { m_Dirty = true; }
    bool takeDirty();
    QImage image() const;   // to be drawn at the top left of the window

private:
    int px(int v) const { return qRound(v * m_Scale); }
    QRect shape() const;
    QRect buttonRect(int button) const;
    int buttonAt(int x, int y) const;   // 0 on the closed line, -1 elsewhere
    void open(bool opened);
    void press(int button, unsigned now);
    void setHover(int button);

    std::function<void(int)> m_OnAction;
    int m_Width = 0;
    double m_Scale = 1;
    bool m_FullScreen = false;
    bool m_Open = true;       // shown at first, so one knows it's there
    bool m_Dirty = true;
    bool m_Grabbed = false;   // a press began on the bar: it owns the pointer until released
    int m_Pressed = -1;
    int m_GrabX = 0;
    int m_Hover = -1;
    int m_Active = -1;        // screen last picked; unknown at first
    int m_Previous = -1;
    int m_Loading = -1;       // screen being waited for
    unsigned m_KeyFramesAtClick = 0;
    unsigned m_LoadingSince = 0;
    unsigned m_Now;
    unsigned m_Since;         // when the pointer came (closed) or left (open); 0 if it didn't
    static bool s_Pinned;
    static double s_Position;
};

}
