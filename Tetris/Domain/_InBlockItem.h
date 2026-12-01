#pragma once

#include "../Core/_IBlockEffect.h"
#include <functional>
#include <string>
#include <vector>

enum class InBlockKind { Buff, Debuff };

enum class InBlockEffectType
{
	None, ItemRefill, SlowDrop, RowRemoved, NoRemovableRow, AttackLine,
	EscapeShield, FastDrop, GarbageLine, PursuitPenalty, RotationLock, RepeatShape
};

struct InBlockEffectResult
{
	InBlockEffectType type = InBlockEffectType::None;
	// For fall-speed effects, the sign follows Player::getDropSpeedBlocks().
	int blockCount = 0;
	std::string replenishedItem;
};

struct InBlockEffectDefinition
{
	std::string name;
	InBlockKind kind;
	std::vector<GameMode> modes;
	std::function<InBlockEffectResult(Player&, GameManager&)> apply;
};

std::vector<InBlockEffectDefinition> createInBlockEffectCatalog();

class InBlockItem final : public IBlockEffect
{
public:
	InBlockItem(InBlockEffectDefinition effect, InBlockClearRule rule);

	void onDestroy(Player&, GameManager&, int, int) override;
	std::string getName() const override;
	Color getTintColor() const override;
	const char* getCellGlyph() const override;
	bool marksCell(BlockType shape, int angle, int x, int y) const override;
	bool allowsItemRowRemoval() const override;

	void place(int lockLimit);
	bool tick();
	InBlockEffectResult apply(Player& player, GameManager& game) const;
	bool isPlaced() const { return placed_; }
	bool isSatisfied() const { return remainingCells_ == 0; }
	int getLockLimitRemaining() const { return remainingLocks_; }
	int getRequiredCells() const { return requiredCells_; }
	int getRemainingCells() const { return remainingCells_; }
	InBlockKind getKind() const { return effect_.kind; }

private:
	InBlockEffectDefinition effect_;
	InBlockClearRule rule_;
	int requiredCells_;
	int remainingCells_;
	int remainingLocks_ = 0;
	bool placed_ = false;
};
