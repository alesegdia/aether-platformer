#include "demux/render/FrameAnimation.h"

#include <algorithm>
#include <utility>

namespace Demux {

FrameAnimation::FrameAnimation(float frameDuration, std::vector<aether::render::TextureRegion*> keyFrames, PlayMode playMode)
    : m_frameDuration(frameDuration)
    , m_keyFrames(std::move(keyFrames))
    , m_playMode(playMode)
{
}

aether::render::TextureRegion* FrameAnimation::GetKeyFrame(float stateTime, bool looping) const
{
    if (m_keyFrames.empty())
    {
        return nullptr;
    }
    const PlayMode mode = looping && m_playMode == PlayMode::Normal ? PlayMode::Loop : m_playMode;
    return m_keyFrames[GetKeyFrameIndex(stateTime, mode)];
}

std::size_t FrameAnimation::GetKeyFrameIndex(float stateTime, PlayMode playMode) const
{
    const int count = int(m_keyFrames.size());
    if (count <= 1)
    {
        return 0;
    }

    // (int)(stateTime / frameDuration), in float as in the original.
    int frameNumber = int(stateTime / m_frameDuration);
    switch (playMode)
    {
    case PlayMode::Normal:
        frameNumber = std::min(count - 1, frameNumber);
        break;
    case PlayMode::Loop:
        frameNumber = frameNumber % count;
        break;
    case PlayMode::LoopPingPong:
        frameNumber = frameNumber % (count * 2 - 2);
        if (frameNumber >= count)
        {
            frameNumber = count - 2 - (frameNumber - count);
        }
        break;
    }
    return std::size_t(std::max(frameNumber, 0));
}

bool FrameAnimation::IsEmpty() const
{
    return m_keyFrames.empty();
}

}
