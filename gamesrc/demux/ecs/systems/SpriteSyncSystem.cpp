#include "demux/ecs/systems/SpriteSyncSystem.h"

#include "demux/core/GameConfig.h"
#include "demux/core/Tuning.h"

#include <aether/aether.h>

#include <cstddef>

namespace Demux {

SpriteSyncSystem::SpriteSyncSystem()
{
    SetStepConfiguration(false, false);
}

void SpriteSyncSystem::Process(double delta, const secs::Entity& e, GraphicsComponent& gc, TransformComponent& tc)
{
    if (gc.allowFlip)
    {
        if (gc.isFlipped && gc.flipX)
        {
            gc.spriteFlipped = !gc.spriteFlipped;
            gc.isFlipped = true;
        }

        if (!gc.isFlipped && !gc.flipX)
        {
            gc.spriteFlipped = !gc.spriteFlipped;
            gc.isFlipped = false;
        }
    }

    if (gc.sprite == nullptr)
    {
        return;
    }

    if (gc.hasShadowEffect)
    {
        StepAfterimages(float(delta), gc);
    }

    if (gc.drawElement != nullptr && gc.drawElement != gc.shownRegion)
    {
        gc.sprite->SetTextureRegion(gc.drawElement);
        gc.shownRegion = gc.drawElement;
    }
    gc.sprite->SetXFlip(gc.spriteFlipped);

    if (gc.rotation != gc.shownRotation)
    {
        gc.sprite->IncreaseZRotation(glm::radians(gc.rotation - gc.shownRotation));
        gc.shownRotation = gc.rotation;
    }

    // Hidden in the first step of each pair while the hit blink lasts.
    float alpha = 1.f;
    if (HasComponent<PainComponent>(e))
    {
        const float blinkTimer = GetComponent<PainComponent>(e).blinkTimer;
        if (blinkTimer > 0.f && int(blinkTimer / Tuning::Get().effects.blinkStep) % 2 == 0)
        {
            alpha = 0.f;
        }
    }
    if (alpha != gc.shownAlpha)
    {
        gc.sprite->SetColor({ 1.f, 1.f, 1.f, alpha });
        gc.shownAlpha = alpha;
    }

    // Drawn centered (setOriginCenter), in room pixels.
    float x = tc.position.GetX();
    float y = tc.position.GetY();
    if (HasComponent<AABBComponent>(e))
    {
        const rzml::Recti& aabb = GetComponent<AABBComponent>(e).aabb;
        x = float(aabb.GetX() + aabb.GetW() / 2);
        y = float(aabb.GetY() + aabb.GetH() / 2);
    }
    gc.sprite->SetRelativePosition(
        x + gc.offset.x * config::kMetersToPixels,
        y + gc.offset.y * config::kMetersToPixels,
        gc.z);
}

void SpriteSyncSystem::StepAfterimages(float dt, GraphicsComponent& gc)
{
    gc.nextBufferCopy -= dt;
    if (gc.nextBufferCopy <= 0.f)
    {
        // DrawingSystem: a copy every 0.05 s, at alpha 0.5.
        const EffectTuning& effects = Tuning::Get().effects;
        gc.nextBufferCopy = effects.afterimageInterval;
        ShadowBufferEntry& entry = gc.shadowBuffer[std::size_t(gc.currentShadowIndex)];
        entry.alpha = effects.afterimageAlpha;
        entry.active = gc.shadowEffectEnabled;

        // new Sprite(gc.sprite): this frame's region and flip, the position it was last drawn at.
        // Copies that are not shown need no node.
        if (entry.active && gc.drawElement != nullptr)
        {
            if (entry.sprite == nullptr)
            {
                entry.sprite = aether::GEngine->CreateSpriteNode(gc.size, "ui");
            }
            entry.sprite->SetTextureRegion(gc.drawElement);
            entry.sprite->SetXFlip(gc.spriteFlipped);
            const glm::vec3 position = gc.sprite->GetRelativePosition();
            entry.sprite->SetRelativePosition(position.x, position.y, gc.z + config::kAfterimageZOffset);
        }

        gc.currentShadowIndex = (gc.currentShadowIndex + 1) % int(gc.shadowBuffer.size());
    }

    for (ShadowBufferEntry& entry : gc.shadowBuffer)
    {
        if (entry.sprite == nullptr)
        {
            continue;
        }

        if (entry.active)
        {
            entry.alpha -= dt;
            if (entry.alpha < 0.f)
            {
                entry.alpha = 0.f;
            }
        }
        // sbe.sprite.draw(batch, sbe.alpha), and nothing for inactive copies (alpha 0 hides them).
        entry.sprite->SetColor({ 1.f, 1.f, 1.f, entry.active ? entry.alpha * gc.alpha : 0.f });
    }
}

void SpriteSyncSystem::OnEntityRemoved(const secs::Entity& e)
{
    auto& gc = GetComponent<GraphicsComponent>(e);
    aether::GEngine->RemoveNode(gc.sprite);
    gc.sprite = nullptr;
    gc.shownRegion = nullptr;
    for (ShadowBufferEntry& entry : gc.shadowBuffer)
    {
        aether::GEngine->RemoveNode(entry.sprite);
        entry.sprite = nullptr;
    }
}

}
