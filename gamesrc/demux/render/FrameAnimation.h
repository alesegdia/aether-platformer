#pragma once

#include <cstddef>
#include <vector>

namespace aether::render {
class TextureRegion;
}

namespace Demux {

/// Port of com.badlogic.gdx.graphics.g2d.Animation (LibGDX 1.7.2), the frame picking only: the
/// original kept one time per entity that never reset when the animation changed, and walk used
/// LOOP_PINGPONG, which aether's Animation has neither of.
class FrameAnimation
{
public:
    enum class PlayMode
    {
        Normal,
        Loop,
        LoopPingPong,
    };

    FrameAnimation() = default;
    FrameAnimation(float frameDuration, std::vector<aether::render::TextureRegion*> keyFrames, PlayMode playMode = PlayMode::Normal);

    /// Animation.getKeyFrame(stateTime, looping): looping turns Normal into Loop for this call.
    aether::render::TextureRegion* GetKeyFrame(float stateTime, bool looping) const;

    /// Animation.getKeyFrameIndex with the given mode.
    std::size_t GetKeyFrameIndex(float stateTime, PlayMode playMode) const;

    bool IsEmpty() const;

private:
    float m_frameDuration = 0.f;
    std::vector<aether::render::TextureRegion*> m_keyFrames;
    PlayMode m_playMode = PlayMode::Normal;
};

}
