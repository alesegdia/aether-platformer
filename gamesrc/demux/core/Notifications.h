#pragma once

#include "demux/core/Tuning.h"

#include <string>
#include <utility>

namespace Demux {

/// GameWorld.notification / notificationTTL: the line of text the HUD shows at the top left after
/// a pickup. The gameplay counts the time down (MapGameplayScreen.render); the menu does not.
struct Notifications
{
    std::string text;
    float ttl = 0.f;

    /// GameWorld.notify: shown for 3 seconds (tuning.ini [ui] notification_time).
    void Notify(std::string message)
    {
        text = std::move(message);
        ttl = Tuning::Get().ui.notificationTime;
    }
};

}
