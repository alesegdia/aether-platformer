#pragma once

#include <cstdint>


namespace Demux {

// Values read once from assets/demux/boot.lua.
class DemuxConfig
{
public:
    static const DemuxConfig& instance();

	int GetWindowWidth() const;
    int GetWindowHeight() const;
    int GetOrthoScale() const;

    // World generation seed; 0 means "pick a new one every run".
    int64_t GetSeed() const;

private:
    DemuxConfig();

    void LoadLUA();

    int mWindowWidth;
    int mWindowHeight;
    int mOrthoScale;
    int64_t mSeed;

};


}
