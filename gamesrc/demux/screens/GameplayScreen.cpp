#include "GameplayScreen.h"

#include <secs/secs.h>
#include "demux/DemuxWorld.h"
#include "demux/core/InputBindings.h"
#include "demux/screens/GameOverScreen.h"

namespace Demux {


GameplayScreen::GameplayScreen()
{

}

int GameplayScreen::Load()
{
	m_gameWorld.reset(new DemuxWorld());
	const int initResult = m_gameWorld->Init();
	if (initResult != 0)
	{
		// The engine closes the application when a screen fails to load.
		m_gameWorld->Dispose();
		m_gameWorld = nullptr;
		return initResult;
	}

	// Not N1 as in the other games: 1-4 select weapon slots in Demux.
	aether::core::get_input_manager().AddEventOnKeyJustPressed("game", input::BindingOf(input::Action::DebugFpsCamera).keys[0], [this]() {
		aether::GEngine->ToggleFeature("debugfpscam");
	});


	return 0;
}

int GameplayScreen::Unload()
{
	aether::core::get_input_manager().ClearAllFromTag("game");
	if (m_gameWorld != nullptr)
	{
		m_gameWorld->Dispose();
		m_gameWorld = nullptr;
	}
	return 0;
}

void GameplayScreen::Render()
{
	if (m_gameWorld != nullptr)
	{
		m_gameWorld->Render();
	}
}


void GameplayScreen::Update(uint64_t delta)
{
	if (m_gameWorld == nullptr)
	{
		aether::Logger::LogError() << "GameplayScreen::Update: m_gameWorld is nullptr";
	}
	else
	{
		m_gameWorld->Update(double(delta));

		// The player died: the game over screen, then the splash screen, where a new run starts.
		if (m_gameWorld->IsGameOver())
		{
			GoToScreen(std::make_shared<GameOverScreen>());
		}
	}
}

void GameplayScreen::ImGui()
{

}


}
