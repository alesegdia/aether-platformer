#pragma once

#include "demux/ecs/Components.h"

#include <secs/secs.h>

namespace Demux {

/// Port of AIWalkingSystem: walking enemies move at their walking speed, left or right, and their
/// vertical speed is set to 0 every frame (so they only fall by one frame of gravity per frame,
/// slowly). Enemy limits turn them around (TriggerSystem).
class AIWalkingSystem : public secs::TypedEntitySystem<AIWalkComponent, VelocityComponent>
{
public:
    SECS_SYSTEM(AIWalkingSystem)

    void Process(double delta, const secs::Entity& e, AIWalkComponent& aiwc, VelocityComponent& vc) override;
};

}
