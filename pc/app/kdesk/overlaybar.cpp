#include "overlaybar.h"
#include <QPainter>
#include <QPainterPath>
#include <algorithm>

namespace KDesk {

static const QColor kDark(20, 21, 26), kLight(242, 243, 246), kRed(224, 41, 59);

bool OverlayBar::s_Pinned = false;
double OverlayBar::s_Position = 0.5;

OverlayBar::OverlayBar(std::function<void(int)> onAction, unsigned now)
    : m_OnAction(std::move(onAction)), m_Now(now), m_Since(now + kFirstMs)
{
}

void OverlayBar::resize(int width, int height, bool fullScreen)
{
    // ponytail: sized on the window's height, as Linux desktops don't agree on how to tell
    // the scaling: 1 up to 1080p, 1.5 from 1440p, 2 from 4K. Add a setting if it's ever off.
    double scale = height >= 2000 ? 2 : height >= 1400 ? 1.5 : 1;
    if (width != m_Width || scale != m_Scale || fullScreen != m_FullScreen) {
        m_Width = width;
        m_Scale = scale;
        m_FullScreen = fullScreen;
        m_Dirty = true;
    }
}

QRect OverlayBar::shape() const
{
    int w = px(m_Open ? kBarW : kLineW), h = px(m_Open ? kBarH : kLineH);
    // The open bar decides how far it can go, so that the line stays right above its middle
    int half = std::min(px(kBarW), m_Width) / 2;
    int middle = std::clamp(int(m_Width * s_Position), half, m_Width - half);
    return QRect(std::max(0, middle - w / 2), 0, w, h);
}

QRect OverlayBar::buttonRect(int button) const
{
    return QRect(shape().left() + px(kLeft[button]), px(kPad), px(kWidth[button]), px(kBarH - 2 * kPad));
}

int OverlayBar::buttonAt(int x, int y) const
{
    if (!shape().contains(x, y)) {
        return -1;
    }
    for (int i = 0; m_Open && i < kButtons; i++) {
        // The whole height counts, up to the edge of the screen
        QRect r = buttonRect(i);
        if (x >= r.left() && x <= r.right()) {
            return i;
        }
    }
    return m_Open ? kButtons : 0;   // kButtons: on the bar, between two buttons
}

void OverlayBar::setHover(int button)
{
    if (button != m_Hover) {
        m_Hover = button;
        m_Dirty = true;
    }
}

void OverlayBar::open(bool opened)
{
    m_Open = opened;
    m_Since = 0;
    m_Hover = -1;
    m_Dirty = true;
}

void OverlayBar::tick(unsigned now, bool inside, int x, int y, bool held)
{
    m_Now = now;

    if (m_Loading >= 0) {
        bool arrived = s_KeyFrames != m_KeyFramesAtClick;
        if (arrived || now - m_LoadingSince > kGiveUpMs) {
            if (!arrived) {
                m_Active = m_Previous;
            }
            m_Loading = -1;
            m_Dirty = true;
        }
    }

    if (m_Grabbed) {
        return;
    }

    setHover(inside && !held ? buttonAt(x, y) : -1);
    bool there = inside && shape().adjusted(-px(kNearX), 0, px(kNearX), px(kNearY)).contains(x, y);
    // Dragging something up there on the PC isn't a call for the bar
    if (there == m_Open || (m_Open && s_Pinned) || (!m_Open && held)) {
        m_Since = 0;
    }
    else if (!m_Since) {
        m_Since = now ? now : 1;
    }
    else if (int(now - m_Since) >= int(m_Open ? kCloseMs : kOpenMs)) {
        open(!m_Open);
    }
}

bool OverlayBar::mouseMove(int x, int y, bool held)
{
    if (!m_Grabbed) {
        setHover(held ? -1 : buttonAt(x, y));
        return m_Hover >= 0;
    }

    int half = px(kBarW) / 2;
    if (m_Pressed == kGrip && m_Width > 2 * half) {
        int middle = x - m_GrabX + half;
        s_Position = std::clamp(double(middle), double(half), double(m_Width - half)) / m_Width;
        m_Dirty = true;
    }
    return true;
}

bool OverlayBar::mouseButton(int x, int y, bool left, bool down)
{
    if (down) {
        int button = buttonAt(x, y);
        if (button < 0 && !m_Grabbed) {
            return false;
        }
        if (left && !m_Grabbed) {
            m_Grabbed = true;
            if (!m_Open) {
                open(true);
            }
            else {
                m_Pressed = button;
                m_GrabX = x - shape().left();
                m_Dirty = true;
            }
        }
        return true;
    }

    if (!m_Grabbed) {
        return false;
    }
    if (left) {
        int pressed = m_Pressed;
        m_Pressed = -1;
        m_Grabbed = false;
        m_Dirty = true;
        if (pressed >= 0 && pressed == buttonAt(x, y)) {
            press(pressed, m_Now);
        }
    }
    return true;
}

void OverlayBar::press(int button, unsigned now)
{
    if (button == kPin) {
        s_Pinned = !s_Pinned;
    }
    if (button > BarClose) {
        return;
    }
    if (button <= BarScreen3 && button != m_Active) {
        m_Previous = m_Active;
        m_Active = button;
        m_Loading = button;
        m_LoadingSince = now;
        m_KeyFramesAtClick = s_KeyFrames;
    }
    m_OnAction(button);
}

bool OverlayBar::takeDirty()
{
    bool dirty = m_Dirty;
    m_Dirty = false;
    return dirty && m_Width > 0;
}

QImage OverlayBar::image() const
{
    QRect bar = shape();
    // Below the bar, room for the "Screen 2..." panel
    int height = m_Loading >= 0 ? px(kBarH + 8 + 34) : bar.height();
    QImage image(m_Width, height, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);

    // Rounded at the bottom only: the top is drawn outside the picture
    auto hanging = [&](QRectF r, double radius) {
        QPainterPath path;
        path.addRoundedRect(r.adjusted(0, -2 * radius, 0, 0), radius, radius);
        return path;
    };

    if (!m_Open) {
        // Dark with a light rim: seen on white as on black
        QPainterPath line = hanging(QRectF(bar).adjusted(0.5, 0, -0.5, -0.5), px(6));
        p.fillPath(line, m_Hover >= 0 ? kRed : QColor(20, 21, 26, 190));
        p.strokePath(line, QPen(QColor(242, 243, 246, 190), 1));
    }
    else {
        p.fillPath(hanging(bar, px(10)), QColor(20, 21, 26, 235));
        p.fillRect(QRect(bar.left() + px(kSeparator), px(9), 1, px(16)), QColor(58, 62, 72));
    }

    QFont font("Sans Serif");
    font.setPixelSize(px(14));
    font.setBold(true);
    p.setFont(font);

    // The same strokes as in maquette/barre.html, on a 24x24 grid
    auto icon = [&](const QRect& r, const QColor& ink, std::initializer_list<QPolygonF> lines) {
        p.save();
        double size = px(15) / 24.0;
        p.translate(QRectF(r).center() - QPointF(12, 12) * size);
        p.scale(size, size);
        p.setPen(QPen(ink, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        for (const QPolygonF& l : lines) {
            p.drawPolyline(l);
        }
        p.restore();
    };
    using L = QPolygonF;

    for (int i = 0; m_Open && i < kButtons; i++) {
        QRect r = buttonRect(i);
        bool on = i == m_Active || (i == kPin && s_Pinned);
        bool hot = i == m_Hover || i == m_Pressed;
        QColor ink = on ? kDark : kLight;
        if (on || hot) {
            QPainterPath back;
            back.addRoundedRect(r, px(6), px(6));
            p.fillPath(back, on ? kLight : i == BarClose ? kRed : i == m_Pressed ? QColor(80, 84, 96) : QColor(54, 57, 66));
        }
        switch (i) {
        case BarPaste:
            icon(r, ink, { L{{9, 4}, {15, 4}, {15, 7}, {9, 7}, {9, 4}}, L{{9, 5}, {6, 5}, {6, 21}, {18, 21}, {18, 5}, {15, 5}} });
            break;
        case BarFullScreen:
            if (m_FullScreen) {   // arrows inwards: leave it
                icon(r, ink, { L{{9, 4}, {9, 9}, {4, 9}}, L{{15, 4}, {15, 9}, {20, 9}}, L{{15, 20}, {15, 15}, {20, 15}}, L{{9, 20}, {9, 15}, {4, 15}} });
            }
            else {
                icon(r, ink, { L{{4, 9}, {4, 4}, {9, 4}}, L{{15, 4}, {20, 4}, {20, 9}}, L{{20, 15}, {20, 20}, {15, 20}}, L{{9, 20}, {4, 20}, {4, 15}} });
            }
            break;
        case BarClose:
            icon(r, ink, { L{{6, 6}, {18, 18}}, L{{18, 6}, {6, 18}} });
            break;
        case kPin:
            icon(r, ink, { L{{9, 3}, {15, 3}, {14, 9}, {17, 13}, {7, 13}, {10, 9}, {9, 3}}, L{{12, 13}, {12, 21}} });
            break;
        case kGrip:
            icon(r, QColor(125, 129, 142), { L{{9, 6}, {9, 18}}, L{{15, 6}, {15, 18}} });
            break;
        default:
            p.setPen(ink);
            p.drawText(r, Qt::AlignCenter, QString::number(i + 1));
        }
    }

    if (m_Loading >= 0) {
        QRect panel(0, px(kBarH + 8), px(120), px(32));
        panel.moveLeft(std::clamp(bar.center().x() - panel.width() / 2, 0, std::max(0, m_Width - panel.width())));
        QPainterPath back;
        back.addRoundedRect(panel, panel.height() / 2.0, panel.height() / 2.0);
        p.fillPath(back, QColor(20, 21, 26, 240));
        p.setPen(kLight);
        p.drawText(panel, Qt::AlignCenter, QString::fromUtf8("\xC3\x89" "cran %1\xE2\x80\xA6").arg(m_Loading + 1));
    }

    p.end();
    return image.convertToFormat(QImage::Format_ARGB32);
}

}
