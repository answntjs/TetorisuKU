#include "_InBlockItem.h"
#include "../Core/_GameManager.h"
#include <array>
#include <iterator>
#include <utility>

namespace
{
	using CellPosition = std::pair<int, int>;
	// Indexed by BlockType and SRS angle. O rotates its marker inside a fixed footprint.
	constexpr std::array<CellPosition, 4> kMarkedCells[] = {
		{{ {0, 1}, {2, 0}, {3, 2}, {1, 3} }}, // I
		{{ {1, 0}, {2, 0}, {2, 1}, {1, 1} }}, // O
		{{ {0, 1}, {1, 0}, {2, 1}, {1, 2} }}, // T
		{{ {0, 0}, {2, 0}, {2, 2}, {0, 2} }}, // J
		{{ {2, 0}, {2, 2}, {0, 2}, {0, 0} }}, // L
		{{ {2, 0}, {2, 2}, {0, 2}, {0, 0} }}, // S
		{{ {0, 0}, {2, 0}, {2, 2}, {0, 2} }}, // Z
	};
	static_assert(std::size(kMarkedCells) == static_cast<size_t>(BlockType::Count));
}

std::vector<InBlockEffectDefinition> createInBlockEffectCatalog()
{
	const std::vector allModes{ GameMode::Single, GameMode::PvP, GameMode::VsBot,
		GameMode::PvE, GameMode::StorySolo, GameMode::StoryDuel };
	return {
		{ "아이템 보충", InBlockKind::Buff, allModes,
			[](Player& player, GameManager&) {
				const std::string name = player.replenishRandomItem();
				player.setBanner(name.empty() ? "소지 아이템 최대 보유 중" : name + " +1");
			} },
		{ "즉시 감속", InBlockKind::Buff, allModes,
			[](Player& player, GameManager&) { player.activateSlowDrop(); } },
		{ "즉시 한 줄 제거", InBlockKind::Buff, allModes,
			[](Player& player, GameManager&) {
				if (!player.removeLowestRow())
				{
					player.setBanner("한 줄 제거 대상 없음");
				}
			} },
		{ "상대 방해 줄", InBlockKind::Buff, { GameMode::PvP, GameMode::StoryDuel },
			[](Player& player, GameManager& game) { game.queueInBlockAttack(player); } },
		{ "도주 감점 면제", InBlockKind::Buff, { GameMode::StorySolo },
			[](Player&, GameManager& game) { game.shieldStoryEscapePenalty(1); } },
		{ "낙하 가속", InBlockKind::Debuff, allModes,
			[](Player& player, GameManager&) { player.activateFastDrop(); } },
		{ "자기 방해 줄", InBlockKind::Debuff, allModes,
			[](Player& player, GameManager&) { player.receiveGarbage(1, 2); } },
		{ "추격 점수 감소", InBlockKind::Debuff, { GameMode::StorySolo },
			[](Player&, GameManager& game) { game.applyStoryEscapePenalty(2); } },
		{ "회전 봉쇄", InBlockKind::Debuff, allModes,
			[](Player& player, GameManager&) { player.lockNextBlockRotations(); } },
		{ "같은 모양 반복", InBlockKind::Debuff, allModes,
			[](Player& player, GameManager&) { player.repeatNextBlockShape(); } }
	};
}

InBlockItem::InBlockItem(InBlockEffectDefinition effect, InBlockClearRule rule)
	: effect_(std::move(effect))
	, rule_(rule)
	, requiredCells_(rule == InBlockClearRule::AllCells ? 4 : 1)
	, remainingCells_(requiredCells_)
{
}

void InBlockItem::onDestroy(Player&, GameManager&, int, int)
{
	if (remainingCells_ > 0)
	{
		--remainingCells_;
	}
}

std::string InBlockItem::getName() const { return effect_.name; }
Color InBlockItem::getTintColor() const { return getKind() == InBlockKind::Buff ? Color::SkyBlue : Color::Red; }
const char* InBlockItem::getCellGlyph() const { return getKind() == InBlockKind::Buff ? "B+" : "D!"; }

bool InBlockItem::marksCell(BlockType shape, int angle, int x, int y) const
{
	return rule_ == InBlockClearRule::AllCells ||
		kMarkedCells[static_cast<size_t>(shape)][angle] == CellPosition{ x, y };
}

bool InBlockItem::allowsItemRowRemoval() const { return true; }

void InBlockItem::place(int lockLimit)
{
	placed_ = true;
	remainingLocks_ = lockLimit;
}

bool InBlockItem::tick()
{
	return --remainingLocks_ == 0;
}

void InBlockItem::apply(Player& player, GameManager& game) const
{
	effect_.apply(player, game);
}
