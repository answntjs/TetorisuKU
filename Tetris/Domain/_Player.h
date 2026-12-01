#pragma once

#include "_Block.h"
#include "_BlockFactory.h"
#include "_Board.h"
#include "_InBlockItem.h"
#include "../Core/_IItem.h"
#include "../IO/_InputHandler.h"
#include "../Core/_Types.h"
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class Player
{
public:
	static constexpr int NextPreviewCount = 3;
	static constexpr int MaxItemStock = 2;

	struct ItemSlot
	{
		std::unique_ptr<IItem> item;
		int quantity = 1;
	};

	struct InBlockNotice
	{
		InBlockEffectResult effect;
		InBlockKind kind = InBlockKind::Buff;
		float timeLeft = 0.0f;
	};

	Player(const std::string& name, const KeyBinding& keyBinding, const Viewport& viewport,
		bool borderless = false, unsigned int seed = std::random_device{}());
	virtual ~Player() = default;

	virtual void reset(bool borderless, unsigned int seed);
	virtual void update(float dt, const InputHandler& input, float dropInterval,
		LineClearResult& outResult, bool& outLocked);

	bool moveLeft();
	bool moveRight();
	bool softDrop();
	void hardDrop(LineClearResult& outResult, bool& outLocked);
	bool rotate(bool clockwise = true);
	bool hold();
	void spawnNextBlock();

	bool receiveGarbage(int nLines, int xHoles);
	bool receivePermanentLine();
	bool stealHoldBlock();
	bool fakeNextPreview(std::mt19937& rng);
	bool lockCurrentRotation();
	bool markHostage(const std::shared_ptr<IBlockEffect>& marker, std::mt19937& rng);
	void removeHostageMarker(const IBlockEffect& marker);
	std::optional<BlockType> getFakeNextPreview() const { return fakeNextPreview_; }
	void grantStartingItems();
	void addItem(std::unique_ptr<IItem> item);
	std::string replenishRandomItem();
	bool useItem(size_t slot, GameManager& gm);
	void activateSlowDrop();
	void activateFastDrop();
	int lockNextBlockRotations();
	int repeatNextBlockShape();
	bool rerollNextBlock();
	bool removeLowestRow();
	void processInBlockLock(const LineClearResult& result, GameManager& game);
	const InBlockItem* getInBlockItem() const { return inBlockItem_.get(); }
	const InBlockNotice& getStoryItemNotice() const { return storyItemNotice_; }
	bool useFirstItem(GameManager& gm);

	void setBorderless(bool borderless) { board_.setBorderless(borderless); }
	void setStickRate(int rate) { factory_.setStickRate(rate); }
	void resetStageClearedLines() { stageClearedLines_ = 0; }
	void setBanner(const std::string& text, float duration = 1.5f);

	const std::string& getName() const { return name_; }
	const Board& getBoard() const { return board_; }
	const Block* getCurrentBlock() const { return currentBlock_.get(); }
	const Block* getHoldBlock() const { return holdBlock_.get(); }
	const std::deque<std::unique_ptr<Block>>& getNextBlocks() const { return nextBlocks_; }
	const KeyBinding& getKeyBinding() const { return keyBinding_; }
	const Viewport& getViewport() const { return viewport_; }
	void setViewport(const Viewport& vp) { viewport_ = vp; }

	int getScore() const { return score_; }
	int getComboCount() const { return comboCount_; }
	int getLastClearedLines() const { return lastClearedLines_; }
	int getTotalClearedLines() const { return totalClearedLines_; }
	int getStageClearedLines() const { return stageClearedLines_; }
	bool isAlive() const { return alive_; }
	bool canHold() const { return canHold_; }
	const std::string& getBannerText() const { return bannerText_; }
	float getBannerTimer() const { return bannerTimer_; }
	// Positive values speed up falling; negative values slow it down.
	int getDropSpeedBlocks() const { return dropSpeedBlocks_; }
	int getRotationLockBlockCount() const;
	int getRepeatedBlockCount() const;
	const std::vector<ItemSlot>& getItems() const { return items_; }

protected:
	void lockCurrentBlock(LineClearResult& outResult, bool& outLocked);
	void updateBanner(float dt);

	std::string name_;
	Board board_;
	BlockFactory factory_;
	std::unique_ptr<Block> currentBlock_;
	std::unique_ptr<Block> holdBlock_;
	std::deque<std::unique_ptr<Block>> nextBlocks_;
	bool canHold_ = true;

	KeyBinding keyBinding_;
	Viewport viewport_;

	int comboCount_ = 0;
	int lastClearedLines_ = 0;
	bool backToBack_ = false;
	int score_ = 0;
	int totalClearedLines_ = 0;
	int stageClearedLines_ = 0;
	bool alive_ = true;
	float dropTimer_ = 0.0f;

	std::string bannerText_;
	float bannerTimer_ = 0.0f;

	std::vector<ItemSlot> items_;

private:
	bool finishRowRise(bool boardSurvived, int lines);
	void discardInBlockItem();
	void applyDropSpeedEffect(int blocks);
	void placeCurrentBlockAtSpawn(bool withRandomRotationLock);

	std::mt19937 garbageRng_;
	std::mt19937 rerollRng_;
	std::optional<BlockType> fakeNextPreview_;
	int dropSpeedBlocks_ = 0;
	int pendingRotationLocks_ = 0;
	std::mt19937 inBlockRng_;
	std::shared_ptr<InBlockItem> inBlockItem_;
	InBlockNotice storyItemNotice_;
	int inBlockWait_ = 0;
	size_t inBlockCycle_ = 0;
};
