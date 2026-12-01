#pragma once

#include "../Core/_GameManager.h"
#include "../IO/_StoryPresentation.h"
#include "_Scene.h"
#include <cstddef>

class PlayScene : public Scene
{
public:
	PlayScene(Game& game, GameMode mode, int startLevel, bool borderless, InBlockClearRule inBlockRule);

	void onEnter() override;
	void handleInput(const InputHandler& input) override;
	void update(float dt) override;
	void render(Console& console, const Renderer& renderer) const override;

private:
	void beginBriefing(bool handoff);

	GameMode mode_;
	int startLevel_;
	bool borderless_;
	InBlockClearRule inBlockRule_;
	GameManager gameManager_;
	const InputHandler* lastInput_ = nullptr;
	bool gameOverPushed_ = false;
	std::span<const StoryPresentation::DialogueLine> briefing_;
	std::size_t briefingLine_ = 0;
	bool briefingHandoff_ = false;
};
