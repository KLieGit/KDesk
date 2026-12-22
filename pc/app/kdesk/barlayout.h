#pragma once
#include <atomic>

// What the two screen bars share: the window on Windows (screenbar.cpp) and the one
// drawn over the video elsewhere (overlaybar.cpp). Sizes are for a 96 dpi screen.
namespace KDesk {

enum BarButton { BarScreen1, BarScreen2, BarScreen3, BarPaste, BarFullScreen, BarClose, kGrip, kPin, kButtons };

// Left edge and width of each button, in the order above
constexpr int kLeft[kButtons] = { 24, 54, 84, 123, 153, 213, 4, 183 };
constexpr int kWidth[kButtons] = { 28, 28, 28, 28, 28, 28, 18, 28 };
constexpr int kSeparator = 117;
constexpr int kBarW = 245, kBarH = 34, kPad = 3;
constexpr int kLineW = 48, kLineH = 7;
constexpr int kNearX = 20, kNearY = 12;   // the line is easier to reach than it looks
constexpr unsigned kOpenMs = 200, kCloseMs = 700, kFirstMs = 3000;
constexpr unsigned kGiveUpMs = 6000;      // e.g. that screen doesn't exist on the PC

// Called by the video decoder, on its own thread: a new picture (key frame) has arrived
inline std::atomic<unsigned> s_KeyFrames{0};
inline void noteKeyFrame() { s_KeyFrames++; }

}
