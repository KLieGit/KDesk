#pragma once
#include <vector>

namespace KDesk {

// ponytail: the protocol doesn't tell us how many screens the PC has, so offer 3 (as on the phones)
constexpr int kScreenCount = 3;

struct KeyStep {
    int vk;
    bool down;
    int modifiers;
};

// Sunshine's built-in Ctrl+Alt+Shift+F(n) switches the captured display (index 0 = F1)
inline std::vector<KeyStep> screenSwitchKeys(int screen)
{
    if (screen < 0 || screen >= kScreenCount) {
        return {};
    }

    // Limelight's MODIFIER_SHIFT 0x01, MODIFIER_CTRL 0x02, MODIFIER_ALT 0x04
    const int keys[] = { 0xA2, 0xA4, 0xA0, 0x70 + screen };
    const int bits[] = { 0x02, 0x04, 0x01, 0 };

    std::vector<KeyStep> steps;
    int held = 0;
    for (int i = 0; i < 4; i++) {
        held |= bits[i];
        steps.push_back({ keys[i], true, held });
    }
    for (int i = 3; i >= 0; i--) {
        held &= ~bits[i];
        steps.push_back({ keys[i], false, held });
    }
    return steps;
}

}
