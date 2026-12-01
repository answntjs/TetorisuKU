#pragma once

#include <string>

class Player;
class GameManager;

class IItem
{
public:
	virtual ~IItem() = default;

	// Return false when the effect cannot be applied and the item should stay in its slot.
	virtual bool use(Player& user, GameManager& gm) = 0;
	virtual std::string getName() const = 0;
	virtual std::string getDescription() const = 0;
};
