#include "DemuxApp.h"
#include "Demux/screens/gameplayscreen.h"
#include "Demux/DemuxConfig.h"

#include <aether/api/aetherapi.h>
#include <aether/plugin/fpscam/DebugFPSCamera.h>


namespace Demux {


DemuxApp::DemuxApp(int w, int h)
    : aether::core::Application(w, h)
{

}

std::vector<std::string> DemuxApp::GetAssetPaths() const
{
    return { "media/", "assets/" };
}

// The first screen is handed to the engine by aether_boot_screen() below, so
// Ready() only installs the debug free-fly camera. It lives in the fpscam
// plugin and registers the "debugfpscam" feature GameplayScreen toggles on N1.
// Ready() rather than AppImplementationInit(): GEngine is only usable from here.
int DemuxApp::Ready(const aether::core::CommandLineArguments& args)
{
    aether::fpscamera::InstallDebugFPSCamera();
    return aether::core::ApplicationBase::Ready(args);
}

void DemuxApp::Update(uint64_t delta)
{
    aether::core::Application::Update(delta);
    if( aether::core::is_key_down(aether::core::KeyCode::Escape) )
    {
        Close();
    }
}

void DemuxApp::Dispose()
{

}


}

// Engine entry-point hooks, called by aether_run_app() from main().

std::shared_ptr<aether::core::Application> aether_create_app()
{
    // Window size comes from assets/Demux/boot.lua, read before the window exists.
    return std::make_shared<Demux::DemuxApp>(
        Demux::DemuxConfig::instance().GetWindowWidth(),
        Demux::DemuxConfig::instance().GetWindowHeight());
}

std::shared_ptr<aether::core::IScreen> aether_boot_screen(const aether::core::CommandLineArguments& /*args*/)
{
    return std::make_shared<Demux::GameplayScreen>();
}

const char* get_window_name()
{
    return "Demux";
}
