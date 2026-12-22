#include <cstdio>
#include <QVector>
#include "../app/kdesk/directapp.h"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

struct App { int id; QString name; bool directLaunch = false; };

int main()
{
    using KDesk::directAppIndex;
    QVector<App> apps = { { 1, "Playnite" }, { 2, "Bureau" }, { 3, "Steam" } };
    CHECK(directAppIndex(apps, 0) == 1);
    CHECK(directAppIndex(apps, 3) == 2);      // Steam already running: join it
    CHECK(directAppIndex(apps, 99) == -1);    // something hidden is running: show the list
    apps[1].name = "desktop";
    CHECK(directAppIndex(apps, 0) == 1);
    apps[0].directLaunch = true;              // the user's own choice comes first
    CHECK(directAppIndex(apps, 0) == 0);
    CHECK(directAppIndex(apps, 3) == 2);
    CHECK(directAppIndex(QVector<App>{ { 1, "Steam" } }, 0) == -1);
    CHECK(directAppIndex(QVector<App>{}, 0) == -1);
    printf("%s (%d failures)\n", failures ? "RED" : "GREEN", failures);
    return failures != 0;
}
