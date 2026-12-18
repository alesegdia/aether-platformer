#include "DemuxApp.h"
#include "demux/screens/SplashScreen.h"
#include "demux/DemuxConfig.h"
#include "demux/core/GameConfig.h"

#include <aether/api/aetherapi.h>
#include <aether/plugin/fpscam/DebugFPSCamera.h>

#include <initializer_list>


namespace Demux {


DemuxApp::DemuxApp(int w, int h)
    : aether::core::Application(w, h)
{

}

std::vector<std::string> DemuxApp::GetAssetPaths() const
{
    return { "media/", "assets/" };
}

int DemuxApp::Ready(const aether::core::CommandLineArguments& args)
{
    SetUpdateFPS(60);
    SetRenderFPS(60);
    for (const auto flags : { aether::render::CameraFlags::Default, aether::render::CameraFlags::UI })
    {
        aether::GEngine->GetCamera(flags)->SetZPosition(config::kCameraZ);
    }
    aether::fpscamera::InstallDebugFPSCamera();
    return aether::core::ApplicationBase::Ready(args);
}

void DemuxApp::Update(uint64_t delta)
{
    aether::core::Application::Update(delta);
}

void DemuxApp::Dispose()
{

}

}

std::shared_ptr<aether::core::Application> aether_create_app()
{
    return std::make_shared<Demux::DemuxApp>(
        Demux::DemuxConfig::instance().GetWindowWidth(),
        Demux::DemuxConfig::instance().GetWindowHeight());
}

std::shared_ptr<aether::core::IScreen> aether_boot_screen(const aether::core::CommandLineArguments& /*args*/)
{
    return std::make_shared<Demux::SplashScreen>();
}

const char* get_window_name()
{
    return "Demux";
}
