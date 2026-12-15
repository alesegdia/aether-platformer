
#include "EnerjimApp.h"
#include <Tmx.h.in>
#include "imgui.h"

#include <aether/api/aetherapi.h>
#include <aether/plugin/fpscam/DebugFPSCamera.h>

#include "enerjim/EnerjimConfig.h"
#include "enerjim/screens/gameplayscreen.h"


namespace enerjim {


EnerjimApp::EnerjimApp(int w, int h)
    : aether::core::Application(w, h)
{

}

// The first screen is handed to the engine by aether_boot_screen() below, so
// Ready() only installs the debug free-fly camera. It lives in the fpscam
// plugin and registers the "debugfpscam" feature GameplayScreen toggles on N1.
// Ready() rather than AppImplementationInit(): GEngine is only usable from here.
int EnerjimApp::Ready(const aether::core::CommandLineArguments& args)
{
    aether::fpscamera::InstallDebugFPSCamera();
    return aether::core::ApplicationBase::Ready(args);
}

void EnerjimApp::Update(uint64_t delta)
{
    aether::core::Application::Update(delta);
    if( aether::core::is_key_down(aether::core::KeyCode::Escape) )
    {
        Close();
    }
}

void EnerjimApp::Dispose()
{

}


}

// Engine entry-point hooks, called by aether_run_app() from main().

std::shared_ptr<aether::core::Application> aether_create_app()
{
    // Window size comes from assets/enerjim/boot.lua, read before the window exists.
    return std::make_shared<enerjim::EnerjimApp>(
        enerjim::EnerjimConfig::instance().GetWindowWidth(),
        enerjim::EnerjimConfig::instance().GetWindowHeight());
}

std::shared_ptr<aether::core::IScreen> aether_boot_screen(const aether::core::CommandLineArguments& /*args*/)
{
    return std::make_shared<enerjim::GameplayScreen>();
}

const char* get_window_name()
{
    return "Enerjim";
}
