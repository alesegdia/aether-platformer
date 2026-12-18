#include "demux/ecs/systems/SineMovementSystem.h"

#include "demux/core/GameConfig.h"
#include "demux/core/Tuning.h"

#include <troidgen/FloatMath.h>

#include <cmath>

namespace Demux {

void SineMovementSystem::Process(double delta, const secs::Entity& /*e*/, SineMovementComponent& smc, TransformComponent& tc,
    GraphicsComponent& gc)
{
    const GunTuning& guns = Tuning::Get().guns;
    smc.timer += float(delta);
    // 1 * sin(timer * 40) in the original.
    const float sine = float(double(guns.wavegunAmplitude) * std::sin(double(smc.timer * guns.wavegunFrequency)));
    const float finalY = smc.baseY + sine;

    // setTransform(tc.position.x, finalY, 0): tc.position.x was the body x rounded to pixels.
    tc.position.Set(float(troidgen::fmath::Round(tc.position.GetX())), finalY * config::kMetersToPixels);
    gc.rotation = 0.f;
}

}
