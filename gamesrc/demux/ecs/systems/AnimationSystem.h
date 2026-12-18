#pragma once

#include "demux/ecs/Components.h"

#include <secs/secs.h>

namespace Demux {

/// Port of AnimationSystem: advances the entity's animation time (never reset when the animation
/// changes, as in the original) and picks the frame to draw. The sprite gets it in
/// SpriteSyncSystem.
class AnimationSystem : public secs::TypedEntitySystem<AnimationComponent, GraphicsComponent>
{
public:
    SECS_SYSTEM(AnimationSystem)

    void Process(double delta, const secs::Entity& e, AnimationComponent& ac, GraphicsComponent& gc) override;
};

}
