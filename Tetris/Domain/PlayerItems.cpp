#include "_Player.h"

namespace
{
	class SlowDropItem final : public IItem
	{
	public:
		bool use(Player& user, GameManager&) override
		{
			user.activateSlowDrop();
			return true;
		}
		std::string getName() const override { return "낙하 감속"; }
		std::string getDescription() const override { return "블록 3개 동안 자동 낙하 간격 1.5배"; }
	};

	class RerollItem final : public IItem
	{
	public:
		bool use(Player& user, GameManager&) override { return user.rerollNextBlock(); }
		std::string getName() const override { return "리롤"; }
		std::string getDescription() const override { return "현재 블록과 대기열에 없는 모양으로 첫 다음 블록 교체"; }
	};

	class RemoveRowItem final : public IItem
	{
	public:
		bool use(Player& user, GameManager&) override { return user.removeLowestRow(); }
		std::string getName() const override { return "한 줄 제거"; }
		std::string getDescription() const override { return "제거 가능한 가장 아래 줄을 제거"; }
	};
}

void Player::grantStartingItems()
{
	addItem(std::make_unique<SlowDropItem>());
	addItem(std::make_unique<RerollItem>());
	addItem(std::make_unique<RemoveRowItem>());
}

std::string Player::replenishRandomItem()
{
	std::vector<size_t> eligibleSlots;
	for (size_t i = 0; i < items_.size(); ++i)
	{
		if (items_[i].quantity < MaxItemStock)
		{
			eligibleSlots.push_back(i);
		}
	}
	if (eligibleSlots.empty())
	{
		return {};
	}

	std::uniform_int_distribution<size_t> pick(0, eligibleSlots.size() - 1);
	auto& slot = items_[eligibleSlots[pick(inBlockRng_)]];
	++slot.quantity;
	return slot.item->getName();
}
