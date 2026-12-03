#include "_PlayScene.h"
#include "../Core/_Game.h"
#include "_GameOverScene.h"
#include "_PauseScene.h"

PlayScene::PlayScene(Game& game, GameMode mode, int startLevel, bool borderless, InBlockClearRule inBlockRule)
	: Scene(game)
	, mode_(mode)
	, startLevel_(startLevel)
	, borderless_(borderless)
	, inBlockRule_(inBlockRule)
{
}

void PlayScene::onEnter()
{
	gameManager_.setup(mode_, startLevel_, borderless_, std::random_device{}(), inBlockRule_);
	gameOverPushed_ = false;
	lastInput_ = nullptr;
	briefing_ = {};
	if (isStoryMode(mode_))
	{
		beginBriefing(false);
	}
}

void PlayScene::beginBriefing(bool handoff)
{
	const int caseNumber = gameManager_.getStage()->getConfig().stageNumber;
	briefing_ = mode_ == GameMode::StorySolo
		? StoryPresentation::briefing(caseNumber, handoff, inBlockRule_)
		: StoryPresentation::duelBriefing();
	briefingLine_ = 0;
	briefingHandoff_ = handoff;
}

void PlayScene::handleInput(const InputHandler& input)
{
	if (input.isKeyPressed(VK_ESCAPE))
	{
		const int restartLevel = mode_ == GameMode::StorySolo
			? gameManager_.getStage()->getConfig().stageNumber : startLevel_;
		game_.pushScene(std::make_unique<PauseScene>(game_, mode_, restartLevel, borderless_, inBlockRule_));
		return;
	}

	if (!briefing_.empty())
	{
		if (input.isKeyPressed(VK_RETURN) || input.isKeyPressed(VK_SPACE))
		{
			++briefingLine_;
			if (briefingLine_ == briefing_.size())
			{
				briefing_ = {};
			}
		}
		return;
	}

	if (!gameManager_.isFinished())
	{
		// Input for players is processed in update(dt) via GameManager::update(dt, input)
		lastInput_ = &input;
	}
}

void PlayScene::update(float dt)
{
	if (gameManager_.isFinished())
	{
		if (!gameOverPushed_)
		{
			gameOverPushed_ = true;
			game_.pushScene(std::make_unique<GameOverScene>(game_, gameManager_));
		}
		return;
	}

	if (lastInput_)
	{
		const int previousCase = gameManager_.getStage()->getConfig().stageNumber;
		gameManager_.update(dt, *lastInput_);
		lastInput_ = nullptr;
		if (mode_ == GameMode::StorySolo
			&& gameManager_.getStage()->getConfig().stageNumber != previousCase)
		{
			beginBriefing(true);
		}
	}
}

void PlayScene::render(Console& console, const Renderer& renderer) const
{
	if (!briefing_.empty())
	{
		renderer.renderStoryBriefing(console, gameManager_, briefing_[briefingLine_],
			briefingHandoff_, briefingLine_ + 1 == briefing_.size());
	}
	else
	{
		renderer.renderGame(console, gameManager_);
	}
}
