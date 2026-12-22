// The bar drawn over the video: same rules as the Windows one, with pretend time and pointer
#include <QGuiApplication>
#include <cstdio>
#include <map>
#include <vector>
#include "../app/kdesk/overlaybar.h"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

static std::vector<int> got;
static KDesk::OverlayBar* bar;
static unsigned now = 1000;
static int px = 500, py = 400;
static bool held = false;

static void wait(unsigned ms) { for (unsigned end = now + ms; now < end;) { now += 20; bar->tick(now, true, px, py, held); } }
static bool put(int x, int y) { px = x; py = y; return bar->mouseMove(x, y, held); }
static void away() { put(500, 400); }
static bool click(int x, int y = 3)
{
    bool down = bar->mouseButton(x, y, true, true);
    return bar->mouseButton(x, y, true, false) && down;
}
// What is really drawn: the strip's height, and the first and last opaque columns
static int left, right;
static int height()
{
    QImage i = bar->image();
    left = -1;
    for (int x = 0; x < i.width(); x++) if (qAlpha(i.pixel(x, 1)) > 100) { if (left < 0) left = x; right = x; }
    return i.height();
}
static bool isOpen() { return height() > 20 && left >= 0; }
static bool isLine() { return height() >= 4 && height() <= 14 && left >= 0; }

int main(int argc, char** argv)
{
    QGuiApplication app(argc, argv);
    KDesk::OverlayBar b([](int a) { got.push_back(a); }, now);
    bar = &b;
    b.resize(1000, 600, true);

    CHECK(b.takeDirty() && !b.takeDirty());
    CHECK(isOpen());
    CHECK(b.image().width() == 1000 && b.image().format() == QImage::Format_ARGB32);
    wait(4500);
    CHECK(isLine());
    CHECK(abs((left + right) / 2 - 500) <= 1);
    CHECK(b.takeDirty());
    b.image().save("out/overlay-line.png");
    wait(500);
    CHECK(!b.takeDirty());                    // nothing changes: nothing to redraw

    // The PC gets the pointer everywhere but on the bar
    CHECK(!put(500, 100) && !click(500, 100) && !b.hasPointer());
    CHECK(!put(300, 2) && !click(300, 2));
    CHECK(put(500, 3) && b.hasPointer());

    wait(80); away(); wait(400);
    CHECK(isLine());                          // crossed quickly
    CHECK(!put(530, 10));                     // near is enough to call it, but the PC keeps the pointer
    wait(400);
    CHECK(isOpen());
    away(); wait(300);
    CHECK(isOpen());
    put(500, 15); wait(1200);
    CHECK(isOpen());
    away(); wait(1200);
    CHECK(isLine());

    // A window dragged to the top on the PC doesn't open it, nor lose its button
    held = true;
    CHECK(!put(500, 3));
    wait(600);
    CHECK(isLine());
    CHECK(!b.mouseButton(500, 3, true, false));
    held = false;
    away(); wait(100);

    CHECK(click(500));
    CHECK(isOpen() && got.empty());
    put(500, 15); wait(40);
    height();
    int first = left, last = right;
    std::map<int, std::pair<int, int>> span;
    std::vector<int> order;
    for (int x = first; x <= last; x++) {
        size_t n = got.size();
        CHECK(click(x, 0));                   // even on the top row of pixels
        if (got.size() == n) continue;
        int a = got.back();
        if (order.empty() || order.back() != a) order.push_back(a);
        if (!span.count(a)) span[a] = {x, x};
        span[a].second = x;
    }
    CHECK((order == std::vector<int>{0, 1, 2, 3, 4, 5}));
    if (order.size() != 6) { printf("RED (%d failures)\n", failures); return 1; }
    auto centre = [&](int a) { return (span[a].first + span[a].second) / 2; };
    int pin = (span[4].second + span[5].first) / 2, grip = (first + span[0].first) / 2;

    got.clear();
    b.mouseButton(centre(3), 10, true, true);
    CHECK(b.mouseButton(700, 300, true, false));   // released elsewhere: nothing, and the PC isn't told
    CHECK(got.empty());
    CHECK(b.mouseButton(centre(5), 10, false, true) && got.empty());   // right button

    KDesk::noteKeyFrame();
    away(); wait(1200);
    if (isLine()) { click(500); click(pin, 10); wait(1200); }
    CHECK(isOpen());                          // pinned
    CHECK(height() < 40);                     // no panel left
    b.image().save("out/overlay-bar.png");
    b.resize(1000, 600, false);
    b.image().save("out/overlay-bar-windowed.png");
    click(pin, 10); wait(1200);
    CHECK(isLine());

    // Dragging the grip
    click(500);
    b.mouseButton(grip, 10, true, true);
    CHECK(put(grip + 120, 200));
    CHECK(b.mouseButton(grip + 120, 200, true, false));
    away(); wait(1200);
    CHECK(isLine());
    CHECK(abs((left + right) / 2 - 620) <= 2);
    b.resize(400, 300, false);                // narrower window: stays inside
    click(200 + 30);
    height();
    if (isLine()) { height(); click((left + right) / 2); }
    CHECK(isOpen() && left >= 0 && right < 400);
    b.resize(200, 300, false);                // narrower than the bar: no crash
    CHECK(isOpen());
    b.resize(1000, 600, true);

    // Loading panel
    got.clear();
    height();
    int second = left + 54 + 14, third = left + 84 + 14;
    put(second, 10); wait(40);
    KDesk::noteKeyFrame();
    click(second, 10);
    CHECK(got.size() == 1 && got[0] == 1);
    CHECK(height() > 60);
    b.image().save("out/overlay-loading.png");
    wait(200);
    CHECK(height() > 60);
    KDesk::noteKeyFrame();
    wait(40);
    CHECK(height() < 40);
    click(second, 10);
    CHECK(height() < 40);                     // same screen: nothing to wait for
    click(third, 10);
    wait(6500);
    CHECK(height() < 40);                     // gives up
    click(third, 10);
    CHECK(height() > 60);                     // and doesn't claim that screen is shown

    // 4K: twice as big
    KDesk::noteKeyFrame(); wait(40);
    b.resize(3840, 2160, true);
    CHECK(height() == 68);

    printf("%s (%d failures)\n", failures ? "RED" : "GREEN", failures);
    return failures != 0;
}
