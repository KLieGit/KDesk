#pragma once
#include <QString>

namespace KDesk {

// Which of the PC's apps to open when the PC is clicked; -1 to show the list instead
template <typename Apps>
int directAppIndex(const Apps& apps, int runningId)
{
    auto find = [&apps](auto matches) {
        for (int i = 0; i < apps.count(); i++) {
            if (matches(apps[i])) {
                return i;
            }
        }
        return -1;
    };

    // Whatever is running on the PC, its screen is what we want to see. Joining the
    // running app shows it without closing anything.
    if (runningId != 0) {
        return find([&](const auto& app) { return app.id == runningId; });
    }

    int chosen = find([](const auto& app) { return app.directLaunch; });
    // The names Sunshine gives the desktop
    return chosen >= 0 ? chosen : find([](const auto& app) {
        return app.name.compare(QLatin1String("Desktop"), Qt::CaseInsensitive) == 0 ||
               app.name.compare(QLatin1String("Bureau"), Qt::CaseInsensitive) == 0;
    });
}

}
