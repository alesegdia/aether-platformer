
#include "jojoapp.h"
#include <Tmx.h.in>
#include "imgui.h"

#include <aether/api/aetherapi.h>
#include <aether/plugin/fpscam/DebugFPSCamera.h>

#include "jojo/jojoconfig.h"
#include "jojo/screens/gameplayscreen.h"


namespace jojo {



JojoApp::JojoApp(int w, int h)
    : aether::core::Application(w, h)
{

}

// The first screen is handed to the engine by aether_boot_screen() below, so
// Ready() only installs the debug free-fly camera. It lives in the fpscam
// plugin and registers the "debugfpscam" feature GameplayScreen toggles on N1.
// Ready() rather than AppImplementationInit(): GEngine is only usable from here.
int JojoApp::Ready(const aether::core::CommandLineArguments& args)
{
    aether::fpscamera::InstallDebugFPSCamera();
    return aether::core::ApplicationBase::Ready(args);
}

void JojoApp::Update(uint64_t delta)
{
    aether::core::Application::Update(delta);
    if( aether::core::is_key_down(aether::core::KeyCode::Escape) )
    {
        Close();
    }
}

void JojoApp::Dispose()
{

}


}

// Engine entry-point hooks, called by aether_run_app() from main().

std::shared_ptr<aether::core::Application> aether_create_app()
{
    // Window size comes from the game config, read before the window exists.
    return std::make_shared<jojo::JojoApp>(
        static_cast<int>(jojo::JojoConfig::instance().windowWidth),
        static_cast<int>(jojo::JojoConfig::instance().windowHeight));
}

std::shared_ptr<aether::core::IScreen> aether_boot_screen(const aether::core::CommandLineArguments& /*args*/)
{
    return std::make_shared<jojo::GameplayScreen>();
}

const char* get_window_name()
{
    return "Jojo";
}
