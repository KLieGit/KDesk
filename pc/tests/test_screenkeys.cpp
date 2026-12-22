#include <cstdio>
#include "../app/kdesk/screenkeys.h"
#include <Limelight.h>

static int failures = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

int main()
{
    const int all = MODIFIER_CTRL | MODIFIER_ALT | MODIFIER_SHIFT;
    for (int s = 0; s < KDesk::kScreenCount; s++) {
        auto k = KDesk::screenSwitchKeys(s);
        CHECK(k.size() == 8);
        if (k.size() != 8) continue;
        // Ctrl, Alt, Shift, F(n) pressed, then released in reverse order
        const int vk[8] = {0xA2, 0xA4, 0xA0, 0x70 + s, 0x70 + s, 0xA0, 0xA4, 0xA2};
        for (int i = 0; i < 8; i++) {
            CHECK(k[i].vk == vk[i]);
            CHECK(k[i].down == (i < 4));
        }
        CHECK(k[3].modifiers == all);
        CHECK(k[7].modifiers == 0);   // nothing left held on the PC
    }
    CHECK(KDesk::screenSwitchKeys(-1).empty());
    CHECK(KDesk::screenSwitchKeys(KDesk::kScreenCount).empty());
    printf("%s (%d failures)\n", failures ? "RED" : "GREEN", failures);
    return failures != 0;
}
