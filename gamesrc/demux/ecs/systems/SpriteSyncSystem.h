#pragma once

#include "demux/ecs/Components.h"

#include <secs/secs.h>

namespace Demux {

/// The drawing part of DrawingSystem: puts each sprite node where the original drew its sprite,
/// centered on the entity plus the graphics offset, with its frame and flip. Owns the nodes:
/// removing an entity removes its sprite from the scene.
///
/// The center of a solid entity is the center of its AABB, rounded down to whole pixels (the
/// original drew bodies at their pixel-snapped position, UpdatePhysicsSystem); other entities are
/// centered on their TransformComponent. The original drew the position of the previous physics
/// step (UpdatePhysicsSystem ran before it); this draws the current one.
///
/// Flip, as the original did it: isFlipped never changes, so a sprite is mirrored every frame its
/// flipX is false. Animated sprites get their region back (unflipped) every frame, so they are
/// mirrored exactly when flipX is false (the art faces right); a sprite without animation toggles
/// every frame while flipX is false.
///
/// Rotation: the GraphicsComponent's rotation (the original's TransformComponent.angle), about the
/// sprite center; only bullets have one.
///
/// Hit blink (port's combat): while the entity's PainComponent blinkTimer runs, the sprite is
/// hidden and shown in turns of tuning.ini [effects] blink_step (alpha 0 / 1). The afterimages are not.
///
/// Afterimage trail (hasShadowEffect, the player and the slimes; only the player ever turns it on):
/// every 0.05 s the sprite as it was last drawn (last frame's position, this frame's frame and
/// flip) is copied into the next of 5 slots, at alpha 0.5, shown if the effect is on
/// (shadowEffectEnabled: dashing or superjumping). Shown copies fade at 1 alpha per second. They
/// are translucent sprites, so they live in the "ui" render layer (drawn after the world, engine
/// change E3) with the world camera, just behind their entity: the entity covers them, as it was
/// drawn after them.
///
/// Not run by secs::Engine::Step: DemuxEcs steps it after the movement step, where the original drew.
class SpriteSyncSystem : public secs::TypedEntitySystem<GraphicsComponent, TransformComponent>
{
public:
    SECS_SYSTEM(SpriteSyncSystem)

    SpriteSyncSystem();

    void Process(double delta, const secs::Entity& e, GraphicsComponent& gc, TransformComponent& tc) override;
    void OnEntityRemoved(const secs::Entity& e) override;

private:
    // The trail of DrawingSystem: copies the sprite into the buffer and fades the copies.
    void StepAfterimages(float dt, GraphicsComponent& gc);
};

}
