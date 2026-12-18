#include "demux/ecs/systems/AnimationSystem.h"

#include "demux/render/FrameAnimation.h"

namespace Demux {

void AnimationSystem::Process(double delta, const secs::Entity& /*e*/, AnimationComponent& ac, GraphicsComponent& gc)
{
    ac.currentTime += float(delta);
    if (ac.currentAnim == nullptr)
    {
        return;
    }
    gc.drawElement = ac.currentAnim->GetKeyFrame(ac.currentTime, true);
    // gc.sprite.setRegion(gc.drawElement): also clears the flip of the LibGDX sprite.
    gc.spriteFlipped = false;
}

}
