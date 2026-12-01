#include "_Player.h"
#include "../Core/_GameManager.h"
#include <algorithm>
#include <array>

namespace
{
	constexpr std::array kInBlockOrder{ InBlockKind::Buff, InBlockKind::Buff, InBlockKind::Debuff };
	constexpr int kQueuedDebuffBlocks = 3;
}

int Player::lockNextBlockRotations()
{
	pendingRotationLocks_ = kQueuedDebuffBlocks;
	return pendingRotationLocks_;
}

int Player::repeatNextBlockShape()
{
	if (nextBlocks_.empty())
	{
		return 0;
	}

	const BlockType shape = nextBlocks_.front()->getShape();
	const size_t count = std::min(nextBlocks_.size(), static_cast<size_t>(kQueuedDebuffBlocks));
	for (size_t i = 0; i < count; ++i)
	{
		nextBlocks_[i]->setRepeatedShape(shape);
	}
	return static_cast<int>(count);
}

int Player::getRotationLockBlockCount() const
{
	const bool active = currentBlock_ && currentBlock_->isRotationLocked();
	const bool held = holdBlock_ && holdBlock_->isRotationLocked();
	return pendingRotationLocks_ + active + held;
}

int Player::getRepeatedBlockCount() const
{
	const auto repeated = [](const auto& block) { return block && block->hasRepeatedShape(); };
	return static_cast<int>(std::count_if(nextBlocks_.begin(), nextBlocks_.end(), repeated))
		+ repeated(currentBlock_) + repeated(holdBlock_);
}

void Player::discardInBlockItem()
{
	if (inBlockItem_)
	{
		board_.removeCellEffect(*inBlockItem_);
		inBlockItem_.reset();
	}
}

void Player::processInBlockLock(const LineClearResult& result, GameManager& game)
{
	const auto& catalog = game.getInBlockEffects();
	if (!alive_ || catalog.empty())
	{
		return;
	}

	if (inBlockItem_)
	{
		if (result.lockedInBlockItem)
		{
			inBlockItem_->place(game.getInBlockLockLimit());
		}
		if (!inBlockItem_->isPlaced())
		{
			return;
		}

		const bool satisfied = inBlockItem_->isSatisfied();
		if (!satisfied && (result.lockedInBlockItem || !inBlockItem_->tick()))
		{
			return;
		}

		const auto resolved = inBlockItem_;
		discardInBlockItem();
		const bool buff = resolved->getKind() == InBlockKind::Buff;
		if (buff != satisfied)
		{
			setBanner(resolved->getName() + (satisfied ? " 해제!" : " 만료"));
			return;
		}

		const auto effect = resolved->apply(*this, game);
		if (isStoryMode(game.getMode()) && effect.type != InBlockEffectType::None)
		{
			storyItemNotice_ = { effect, resolved->getKind(), 3.0f };
		}
		else if (effect.type == InBlockEffectType::ItemRefill)
		{
			setBanner(effect.replenishedItem.empty() ? "소지 아이템 최대 보유 중" : effect.replenishedItem + " +1");
		}
		else if (effect.type == InBlockEffectType::NoRemovableRow)
		{
			setBanner("한 줄 제거 대상 없음");
		}
		else
		{
			setBanner(resolved->getName() + " 발동!");
		}
		return;
	}

	if (inBlockWait_ == 0)
	{
		inBlockWait_ = std::uniform_int_distribution<int>(4, 6)(inBlockRng_);
	}
	if (inBlockWait_ > 1)
	{
		--inBlockWait_;
		return;
	}
	if (nextBlocks_.empty() || nextBlocks_.front()->getDestroyEffect())
	{
		return;
	}

	std::vector<const InBlockEffectDefinition*> candidates;
	for (size_t step = 0; step < kInBlockOrder.size() && candidates.empty(); ++step)
	{
		const InBlockKind kind = kInBlockOrder[inBlockCycle_];
		inBlockCycle_ = (inBlockCycle_ + 1) % kInBlockOrder.size();
		for (const auto& effect : catalog)
		{
			if (effect.kind == kind)
			{
				candidates.push_back(&effect);
			}
		}
	}
	std::uniform_int_distribution<size_t> pick(0, candidates.size() - 1);
	inBlockItem_ = std::make_shared<InBlockItem>(*candidates[pick(inBlockRng_)], game.getInBlockRule());
	nextBlocks_.front()->setDestroyEffect(inBlockItem_);
	inBlockWait_ = std::uniform_int_distribution<int>(8, 12)(inBlockRng_);
}
