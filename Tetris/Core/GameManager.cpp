#include "_GameManager.h"
#include "../Domain/_PursuitStage.h"
#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>
#include <vector>

GameManager::GameManager(std::vector<InBlockEffectDefinition> catalog)
	: inBlockCatalog_(std::move(catalog))
{
}

void GameManager::setup(GameMode mode, int startLevel, bool borderless, unsigned int seed, InBlockClearRule rule)
{
	mode_ = mode;
	const int maxLevel = mode == GameMode::StorySolo ? StoryCaseCount
		: mode == GameMode::VsBot ? 5 : 8;
	startLevel_ = std::clamp(startLevel, 1, maxLevel);
	borderless_ = borderless;
	inBlockRule_ = rule;
	inBlockEffects_.clear();
	for (const auto& effect : inBlockCatalog_)
	{
		const auto& modes = effect.modes;
		if (effect.apply && std::find(modes.begin(), modes.end(), mode) != modes.end())
		{
			inBlockEffects_.push_back(effect);
		}
	}
	players_.clear();
	pendingAttacks_.clear();
	finished_ = false;
	victory_ = false;
	winnerIndex_ = -1;
	endMessage_.clear();
	storyRng_.seed(seed ^ 0x517cc1b7u);

	switch (mode_)
	{
	case GameMode::Single:
		stage_ = std::make_unique<Stage>(Stage::createOriginalStage(startLevel_, borderless_));
		players_.push_back(std::make_unique<Player>(
			"플레이어 1", KeyBinding::SingleDefault(), Viewport{ 36, 3 }, borderless_, seed));
		break;
	case GameMode::PvE:
		stage_ = std::make_unique<Stage>(Stage::createPvEStage(borderless_));
		players_.push_back(std::make_unique<Player>(
			"플레이어 1", KeyBinding::SingleDefault(), Viewport{ 36, 3 }, borderless_, seed));
		break;
	case GameMode::PvP:
	case GameMode::StoryDuel:
	{
		const bool story = mode_ == GameMode::StoryDuel;
		const int top = story ? 9 : 3;
		stage_ = story ? makeStoryDuelStage(borderless_)
			: std::make_unique<Stage>(Stage::createPvPStage(borderless_));
		players_.push_back(std::make_unique<Player>(story ? "1P 경찰" : "플레이어 1",
			KeyBinding::Player1Default(), Viewport{ 14, top }, borderless_, seed));
		players_.push_back(std::make_unique<Player>(story ? "2P 도둑" : "플레이어 2",
			KeyBinding::Player2Default(), Viewport{ 72, top }, borderless_, seed));
		break;
	}
	case GameMode::VsBot:
		stage_ = std::make_unique<Stage>(Stage::createPvPStage(borderless_));
		players_.push_back(std::make_unique<Player>(
			"플레이어 1", KeyBinding::SingleDefault(), Viewport{ 14, 3 }, borderless_, seed));
		players_.push_back(std::make_unique<BotPlayer>(
			"봇 Lv." + std::to_string(startLevel_), Viewport{ 72, 3 }, borderless_, seed, startLevel_));
		break;
	case GameMode::StorySolo:
		stage_ = makeStorySoloStage(startLevel_, borderless_, storyRng_());
		players_.push_back(std::make_unique<Player>(
			"경찰", KeyBinding::SingleDefault(), Viewport{ 36, 10 }, borderless_, seed));
		break;
	default:
		throw std::invalid_argument("Unknown game mode");
	}

	// A bot has no human item controls. All other players start with the
	// same inventory, which stays with the player across stage changes.
	const size_t humanCount = mode_ == GameMode::VsBot ? 1 : players_.size();
	for (size_t i = 0; i < humanCount; ++i)
	{
		players_[i]->grantStartingItems();
	}

	stage_->onStart(*this);
}

void GameManager::update(float dt, const InputHandler& input)
{
	if (finished_ || !stage_)
	{
		return;
	}

	const float dropInterval = stage_->getConfig().dropIntervalSec;
	const bool versus = mode_ == GameMode::PvP || mode_ == GameMode::VsBot || mode_ == GameMode::StoryDuel;

	for (size_t i = 0; i < players_.size(); ++i)
	{
		auto& player = *players_[i];
		if (!player.isAlive())
		{
			continue;
		}

		if (!player.getItems().empty())
		{
			const auto& itemKeys = player.getKeyBinding().useItems;
			for (size_t slot = 0; slot < itemKeys.size(); ++slot)
			{
				if (input.isKeyPressed(itemKeys[slot]))
				{
					player.useItem(slot, *this);
				}
			}
		}

		LineClearResult result;
		bool locked = false;
		player.update(dt, input, dropInterval, result, locked);
		if (!locked)
		{
			continue;
		}

		if (result.clearedLines > 0)
		{
			for (const auto& [effect, row, col] : result.triggeredEffects)
			{
				if (effect)
				{
					effect->onDestroy(player, *this, row, col);
				}
			}

			stage_->onLineClear(player, result, *this);
			if (versus)
			{
				const int attack = computeAttackLines(result);
				if (attack > 0)
				{
					pendingAttacks_.emplace_back(static_cast<int>(i), attack);
				}
			}
		}

		if (mode_ != GameMode::VsBot || i == 0)
		{
			player.processInBlockLock(result, *this);
		}
		if (player.isAlive())
		{
			player.spawnNextBlock();
		}
		stage_->onBlockLocked(player, result, *this);
	}

	for (const auto& [attackerIndex, attackLines] : std::exchange(pendingAttacks_, {}))
	{
		sendGarbageToOpponents(attackerIndex, attackLines, 1);
		stage_->onAttackSent(attackerIndex);
	}

	stage_->onUpdate(dt, *this);

	switch (mode_)
	{
	case GameMode::Single:
		if (!players_[0]->isAlive())
		{
			finish(false, "게임 오버");
		}
		else if (stage_->isCleared(*this))
		{
			const int next = stage_->getConfig().stageNumber + 1;
			stage_ = std::make_unique<Stage>(Stage::createOriginalStage(next, borderless_));
			stage_->onStart(*this);
			players_[0]->resetStageClearedLines();
			players_[0]->setBanner(next == 8 ? "스테이지 8 - 무한" : "스테이지 " + std::to_string(next) + "!");
		}
		break;
	case GameMode::PvE:
		if (!players_[0]->isAlive())
		{
			finish(false, "생존 실패");
		}
		else if (stage_->isCleared(*this))
		{
			finish(true, "생존 성공!");
		}
		break;
	case GameMode::StorySolo:
		updateStoryProgress();
		break;
	case GameMode::StoryDuel:
	{
		const auto& pursuit = *stage_->getPursuitStatus();
		if (pursuit.score >= pursuit.target)
		{
			finishVersus(0);
		}
		else if (pursuit.score == 0)
		{
			finishVersus(1);
		}
		else
		{
			checkBoardWinner();
		}
		break;
	}
	case GameMode::PvP:
	case GameMode::VsBot:
		checkBoardWinner();
		break;
	}
}

int GameManager::getInBlockLockLimit() const
{
	const int level = stage_ ? stage_->getConfig().stageNumber : 1;
	constexpr std::array singleLimits{ 9, 9, 8, 8, 7, 7, 6, 5 };
	constexpr std::array storyLimits{ 9, 8, 7, 6, 5 };
	int limit = 7;
	if (mode_ == GameMode::Single)
	{
		limit = singleLimits[static_cast<size_t>(std::clamp(level, 1, 8) - 1)];
	}
	else if (mode_ == GameMode::StorySolo)
	{
		limit = storyLimits[static_cast<size_t>(std::clamp(level, 1, 5) - 1)];
	}
	return limit + (inBlockRule_ == InBlockClearRule::AllCells ? 2 : 0);
}

void GameManager::updateStoryProgress()
{
	if (!players_[0]->isAlive())
	{
		finish(false, "수사 실패 - 보드가 가득 찼다");
		return;
	}
	if (stage_->getPursuitStatus()->score == 0)
	{
		finish(false, "수사 실패 - 용의자가 달아났다");
		return;
	}
	if (!stage_->isCleared(*this))
	{
		return;
	}

	const int next = stage_->getConfig().stageNumber + 1;
	if (next > StoryCaseCount)
	{
		finish(true, "체포 성공 - 마지막 사건 해결!");
		return;
	}

	stage_ = makeStorySoloStage(next, borderless_, storyRng_());
	players_[0]->reset(borderless_, storyRng_());
	stage_->onStart(*this);
}

void GameManager::checkBoardWinner()
{
	int aliveCount = 0;
	int lastAlive = -1;
	for (size_t i = 0; i < players_.size(); ++i)
	{
		if (players_[i]->isAlive())
		{
			++aliveCount;
			lastAlive = static_cast<int>(i);
		}
	}
	if (aliveCount <= 1)
	{
		finishVersus(lastAlive);
	}
}

void GameManager::finishVersus(int winner)
{
	if (mode_ == GameMode::StoryDuel)
	{
		const char* message = winner == 0 ? "체포 성공 - 경찰 승리"
			: winner == 1 ? "도주 성공 - 도둑 승리" : "무승부";
		finish(winner == 0, message, winner);
		return;
	}
	finish(winner == 0, winner >= 0 ? players_[winner]->getName() + " 승리!" : "무승부!", winner);
}

void GameManager::finish(bool victory, std::string message, int winner)
{
	finished_ = true;
	victory_ = victory;
	winnerIndex_ = winner;
	endMessage_ = std::move(message);
}

void GameManager::sendGarbageToPlayer(int playerIndex, int nLines, int xHoles)
{
	if (playerIndex < 0 || playerIndex >= static_cast<int>(players_.size()))
	{
		return;
	}
	players_[playerIndex]->receiveGarbage(nLines, xHoles);
}

void GameManager::sendGarbageToOpponents(int attackerIndex, int nLines, int xHoles)
{
	for (size_t i = 0; i < players_.size(); ++i)
	{
		if (static_cast<int>(i) != attackerIndex && players_[i]->isAlive())
		{
			players_[i]->receiveGarbage(nLines, xHoles);
		}
	}
}

void GameManager::queueInBlockAttack(const Player& attacker)
{
	if (mode_ != GameMode::PvP && mode_ != GameMode::StoryDuel)
	{
		return;
	}

	for (size_t i = 0; i < players_.size(); ++i)
	{
		if (players_[i].get() == &attacker)
		{
			pendingAttacks_.emplace_back(static_cast<int>(i), 1);
			return;
		}
	}
}

void GameManager::shieldStoryEscapePenalty(int uses)
{
	if (stage_)
	{
		stage_->shieldEscapePenalty(uses);
	}
}

void GameManager::applyStoryEscapePenalty(int times)
{
	if (stage_)
	{
		stage_->applyEscapePenalty(times);
	}
}

const Player* GameManager::getPlayer(size_t index) const
{
	if (index >= players_.size()) return nullptr;
	return players_[index].get();
}

Player* GameManager::getPlayer(size_t index)
{
	if (index >= players_.size()) return nullptr;
	return players_[index].get();
}

int GameManager::computeAttackLines(const LineClearResult& result) const
{
	int attack = 0;
	if (result.isTSpin)
	{
		attack = result.clearedLines * 2;
	}
	else
	{
		switch (result.clearedLines)
		{
		case 1: attack = 0; break;
		case 2: attack = 1; break;
		case 3: attack = 2; break;
		case 4: attack = 4; break;
		default: break;
		}
	}

	if (result.isBackToBack && result.clearedLines > 0)
	{
		attack += 1;
	}
	if (result.comboCount >= 2)
	{
		attack += std::min(result.comboCount - 1, 4);
	}
	return attack;
}
