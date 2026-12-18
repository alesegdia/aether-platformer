#include "DemuxConfig.h"
#include "aether/lua/helpers.h"


namespace Demux {

	const Demux::DemuxConfig& DemuxConfig::instance()
	{
		static DemuxConfig config;
		return config;
	}

	int DemuxConfig::GetWindowWidth() const
    {
        return mWindowWidth;
    }

    int DemuxConfig::GetWindowHeight() const
    {
        return mWindowHeight;
    }

    int DemuxConfig::GetOrthoScale() const
    {
        return mOrthoScale;
    }

    int64_t DemuxConfig::GetSeed() const
    {
        return mSeed;
    }

	DemuxConfig::DemuxConfig()
    {
        LoadLUA();
    }

    void DemuxConfig::LoadLUA()
    {
        int status;
        aether::lua::LuaState L;
        status = L.LoadFile("assets/demux/boot.lua");

		mWindowWidth = static_cast<int>(L.GetGlobalFloat("windowWidth", status));
		mWindowHeight = static_cast<int>(L.GetGlobalFloat("windowHeight", status));
		mOrthoScale = static_cast<int>(L.GetGlobalFloat("orthoScale", status));

		// Lua numbers are doubles, exact for seeds up to 2^53.
		const auto seed = L.GetGlobalNumber<double>("seed", status);
		mSeed = status == 0 ? static_cast<int64_t>(seed) : 0;
    }

}
