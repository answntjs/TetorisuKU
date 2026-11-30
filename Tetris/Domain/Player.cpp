#include "_Player.h"
#include "_InBlockItem.h"
#include <algorithm>
#include <array>

namespace {
constexpr int kSlowDropBlocks = 3;
constexpr int kFastDropBlocks = 5;
constexpr float kSlowDropMultiplier = 1.5f;
constexpr float kFastDropMultiplier = 0.75f;
}

Player::Player(const std::string &name, const KeyBinding &keyBinding,
               const Viewport &viewport, bool borderless, unsigned int seed)
    : name_(name), factory_(seed), keyBinding_(keyBinding),
      viewport_(viewport), inBlockRng_(seed ^ 0x8ab4ae63u) {
  reset(borderless, seed);
}

void Player::reset(bool borderless, unsigned int seed) {
  discardInBlockItem();
  board_.reset();
  board_.setBorderless(borderless);
  factory_.setSeed(seed);
  garbageRng_.seed(seed ^ 0x9e3779b9u);
  rerollRng_.seed(seed ^ 0x4b1d29c3u);
  holdBlock_.reset();
  nextBlocks_.clear();
  pendingRotationLocks_ = 0;
  canHold_ = true;
  comboCount_ = 0;
  lastClearedLines_ = 0;
  backToBack_ = false;
  score_ = 0;
  totalClearedLines_ = 0;
  stageClearedLines_ = 0;
  alive_ = true;
  dropTimer_ = 0.0f;
  bannerText_.clear();
  bannerTimer_ = 0.0f;

  for (int i = 0; i < NextPreviewCount; ++i) {
    nextBlocks_.push_back(factory_.createNextBlock());
  }
  spawnNextBlock();
}

void Player::spawnNextBlock() {
  fakeNextPreview_.reset();
  if (nextBlocks_.empty()) {
    nextBlocks_.push_back(factory_.createNextBlock());
  }
  currentBlock_ = std::move(nextBlocks_.front());
  nextBlocks_.pop_front();
  nextBlocks_.push_back(factory_.createNextBlock());

  const bool rotationLock = pendingRotationLocks_ > 0;
  if (rotationLock) {
    --pendingRotationLocks_;
  }
  placeCurrentBlockAtSpawn(rotationLock);
}

void Player::placeCurrentBlockAtSpawn(bool withRandomRotationLock) {
  if (withRandomRotationLock) {
    std::array angles{0, 1, 2, 3};
    std::shuffle(angles.begin(), angles.end(), inBlockRng_);
    for (int y : {2, 0}) {
      currentBlock_->block_start(3, y);
      const auto valid = std::find_if(angles.begin(), angles.end(), [&](int angle) {
        return board_.canPlace(*currentBlock_, 0, 0, angle);
      });
      if (valid != angles.end()) {
        currentBlock_->setAngle(*valid);
        currentBlock_->lockRotation();
        return;
      }
    }
  } else {
    for (int y : {2, 0}) {
      currentBlock_->block_start(3, y);
      if (board_.canPlace(*currentBlock_)) {
        return;
      }
    }
  }
  alive_ = false;
}

void Player::update(float dt, const InputHandler &input, float dropInterval,
                    LineClearResult &outResult, bool &outLocked) {
  outResult = LineClearResult{};
  outLocked = false;
  updateBanner(dt);

  if (!alive_ || !currentBlock_) {
    return;
  }

  if (input.isKeyPressed(keyBinding_.hold)) {
    hold();
    if (!alive_) {
      return;
    }
  }
  if (input.isKeyPressed(keyBinding_.rotateCW)) {
    rotate(true);
  }
  if (input.isKeyPressed(keyBinding_.rotateCCW)) {
    rotate(false);
  }
  if (input.isKeyPressed(keyBinding_.moveLeft, true)) {
    moveLeft();
  }
  if (input.isKeyPressed(keyBinding_.moveRight, true)) {
    moveRight();
  }
  if (input.isKeyPressed(keyBinding_.hardDrop)) {
    hardDrop(outResult, outLocked);
    return;
  }

  if (input.isKeyPressed(keyBinding_.softDrop, true)) {
    if (softDrop()) {
      score_ += 1;
      dropTimer_ = 0.0f;
    } else {
      lockCurrentBlock(outResult, outLocked);
      return;
    }
  }

  // Accumulate normal-speed time to keep the drop's progress on a speed change.
  const float multiplier = dropSpeedBlocks_ < 0 ? kSlowDropMultiplier
                           : dropSpeedBlocks_ > 0 ? kFastDropMultiplier
                                                  : 1.0f;
  dropTimer_ += dt / multiplier;
  if (dropTimer_ >= dropInterval) {
    dropTimer_ -= dropInterval;
    if (!softDrop()) {
      lockCurrentBlock(outResult, outLocked);
    }
  }
}

bool Player::moveLeft() {
  if (!currentBlock_ || !board_.canPlace(*currentBlock_, -1, 0)) {
    return false;
  }
  currentBlock_->moveBy(-1, 0);
  if (board_.isBorderless()) {
    currentBlock_->setPos(board_.wrapX(currentBlock_->getX()),
                          currentBlock_->getY());
  }
  currentBlock_->setLastActionRotate(false);
  return true;
}

bool Player::moveRight() {
  if (!currentBlock_ || !board_.canPlace(*currentBlock_, 1, 0)) {
    return false;
  }
  currentBlock_->moveBy(1, 0);
  if (board_.isBorderless()) {
    currentBlock_->setPos(board_.wrapX(currentBlock_->getX()),
                          currentBlock_->getY());
  }
  currentBlock_->setLastActionRotate(false);
  return true;
}

bool Player::softDrop() {
  if (!currentBlock_ || !board_.canPlace(*currentBlock_, 0, 1)) {
    return false;
  }
  currentBlock_->moveBy(0, 1);
  currentBlock_->setLastActionRotate(false);
  return true;
}

void Player::hardDrop(LineClearResult &outResult, bool &outLocked) {
  outResult = LineClearResult{};
  outLocked = false;
  if (!currentBlock_) {
    return;
  }

  int dropped = 0;
  while (board_.canPlace(*currentBlock_, 0, 1)) {
    currentBlock_->moveBy(0, 1);
    currentBlock_->setLastActionRotate(false);
    ++dropped;
  }
  score_ += dropped * 2;
  lockCurrentBlock(outResult, outLocked);
}

bool Player::rotate(bool clockwise) {
  if (!currentBlock_) {
    return false;
  }
  return board_.tryRotate(*currentBlock_, clockwise);
}

bool Player::hold() {
  if (!canHold_ || !currentBlock_) {
    return false;
  }

  if (!holdBlock_) {
    holdBlock_ = std::move(currentBlock_);
    holdBlock_->block_start();
    spawnNextBlock();
  } else {
    std::swap(currentBlock_, holdBlock_);
    holdBlock_->block_start();
    placeCurrentBlockAtSpawn(false);
  }

  canHold_ = false;
  dropTimer_ = 0.0f;
  return true;
}

void Player::lockCurrentBlock(LineClearResult &outResult, bool &outLocked) {
  outLocked = true;
  const bool isTSpin = board_.checkTSpin(*currentBlock_);
  const bool lockedInBlockItem = inBlockItem_ && currentBlock_->getDestroyEffect() == inBlockItem_;
  board_.merge(*currentBlock_);

  if (board_.isTopOut()) {
    alive_ = false;
  }

  outResult = board_.clearFullLines(isTSpin);
  outResult.lockedInBlockItem = lockedInBlockItem;

  if (outResult.clearedLines > 0) {
    comboCount_ += outResult.clearedLines;
    outResult.comboCount = comboCount_;
    lastClearedLines_ = outResult.clearedLines;

    const bool isDifficult = (outResult.clearedLines == 4) || outResult.isTSpin;
    outResult.isBackToBack = isDifficult && backToBack_;
    backToBack_ = isDifficult;

    totalClearedLines_ += outResult.clearedLines;
    stageClearedLines_ += outResult.clearedLines;

    int baseScore = 0;
    if (outResult.isTSpin) {
      static constexpr int kTSpinScores[5] = {400, 800, 1200, 1600, 1600};
      baseScore = kTSpinScores[std::min(outResult.clearedLines, 4)];
    } else {
      static constexpr int kLineScores[5] = {0, 100, 300, 500, 800};
      baseScore = kLineScores[std::min(outResult.clearedLines, 4)];
    }

    if (outResult.isBackToBack) {
      baseScore = baseScore * 3 / 2;
    }
    const int comboBonus = (comboCount_ > 1) ? (comboCount_ - 1) * 50 : 0;
    outResult.lineClearScore = baseScore + comboBonus;
    score_ += outResult.lineClearScore;

    if (outResult.isTSpin) {
      setBanner("T-스핀 +" + std::to_string(outResult.clearedLines) +
                "줄 (콤보 " + std::to_string(comboCount_) + ")");
    } else if (outResult.clearedLines == 4) {
      setBanner("테트리스 +4줄 (콤보 " + std::to_string(comboCount_) + ")");
    } else {
      setBanner("+" + std::to_string(outResult.clearedLines) + "줄 (콤보 " +
                std::to_string(comboCount_) + ")");
    }
  } else {
    comboCount_ = 0;
    outResult.comboCount = 0;
    lastClearedLines_ = 0;
    if (isTSpin) {
      score_ += 400;
      setBanner("티스핀!");
    }
  }

  canHold_ = true;
  dropTimer_ = 0.0f;
  // A newly triggered in-block effect is applied after this lock.
  if (dropSpeedBlocks_ > 0) {
    --dropSpeedBlocks_;
  } else if (dropSpeedBlocks_ < 0) {
    ++dropSpeedBlocks_;
  }
  currentBlock_.reset();
}

bool Player::receiveGarbage(int nLines, int xHoles) {
  if (!alive_ || nLines <= 0) {
    return alive_;
  }

  return finishRowRise(board_.pushGarbageLines(nLines, xHoles, garbageRng_),
                       nLines);
}

bool Player::receivePermanentLine() {
  return alive_ && finishRowRise(board_.pushPermanentLine(), 1);
}

bool Player::finishRowRise(bool boardSurvived, int lines) {
  if (!boardSurvived) {
    alive_ = false;
    return false;
  }

  if (currentBlock_) {
    int safety = 0;
    while (!board_.canPlace(*currentBlock_) && safety < lines + 4) {
      currentBlock_->moveBy(0, -1);
      ++safety;
    }
    if (!board_.canPlace(*currentBlock_)) {
      alive_ = false;
      return false;
    }
  }
  return true;
}

bool Player::stealHoldBlock() {
  if (!holdBlock_) {
    return false;
  }
  if (inBlockItem_ && holdBlock_->getDestroyEffect() == inBlockItem_) {
    discardInBlockItem();
  }
  holdBlock_.reset();
  return true;
}

bool Player::fakeNextPreview(std::mt19937 &rng) {
  if (fakeNextPreview_ || nextBlocks_.empty()) {
    return false;
  }
  std::uniform_int_distribution<int> choose(
      1, static_cast<int>(BlockType::Count) - 1);
  const int realShape = static_cast<int>(nextBlocks_.front()->getShape());
  fakeNextPreview_ = static_cast<BlockType>((realShape + choose(rng)) %
                                            static_cast<int>(BlockType::Count));
  return true;
}

bool Player::lockCurrentRotation() {
  if (!currentBlock_ || currentBlock_->isRotationLocked()) {
    return false;
  }
  currentBlock_->lockRotation();
  return true;
}

bool Player::markHostage(const std::shared_ptr<IBlockEffect> &marker,
                         std::mt19937 &rng) {
  return board_.markHostageCell(marker, rng);
}

void Player::removeHostageMarker(const IBlockEffect &marker) {
  board_.removeCellEffect(marker);
}

void Player::addItem(std::unique_ptr<IItem> item) {
  if (item) {
    items_.push_back({std::move(item)});
  }
}

bool Player::useItem(size_t slot, GameManager &gm) {
  if (!alive_ || slot >= items_.size() || items_[slot].quantity == 0) {
    return false;
  }

  auto *item = items_[slot].item.get();
  const std::string name = item->getName();
  if (!item->use(*this, gm)) {
    setBanner(name + " 사용 불가");
    return false;
  }

  --items_[slot].quantity;
  setBanner(name + " 사용!");
  return true;
}

bool Player::useFirstItem(GameManager &gm) {
  const auto first = std::find_if(items_.begin(), items_.end(),
                                  [](const ItemSlot &slot) { return slot.quantity > 0; });
  return first != items_.end() &&
         useItem(static_cast<size_t>(first - items_.begin()), gm);
}

void Player::activateSlowDrop() {
  applyDropSpeedEffect(-kSlowDropBlocks);
}

void Player::activateFastDrop() {
  applyDropSpeedEffect(kFastDropBlocks);
}

void Player::applyDropSpeedEffect(int blocks) {
  if (blocks > 0 && dropSpeedBlocks_ > 0) {
    dropSpeedBlocks_ = std::max(dropSpeedBlocks_, blocks);
  } else if (blocks < 0 && dropSpeedBlocks_ < 0) {
    dropSpeedBlocks_ = std::min(dropSpeedBlocks_, blocks);
  } else {
    dropSpeedBlocks_ += blocks;
  }
}

bool Player::rerollNextBlock() {
  if (!currentBlock_ || nextBlocks_.empty()) {
    return false;
  }

  constexpr auto shapeCount = static_cast<size_t>(BlockType::Count);
  std::array<bool, shapeCount> excluded{};
  excluded[static_cast<size_t>(currentBlock_->getShape())] = true;
  for (const auto &block : nextBlocks_) {
    excluded[static_cast<size_t>(block->getShape())] = true;
  }

  std::array<BlockType, shapeCount> candidates{};
  size_t candidateCount = 0;
  for (size_t shape = 0; shape < shapeCount; ++shape) {
    if (!excluded[shape]) {
      candidates[candidateCount++] = static_cast<BlockType>(shape);
    }
  }
  if (candidateCount == 0) {
    return false;
  }

  const BlockType firstShape = nextBlocks_.front()->getShape();
  std::uniform_int_distribution<size_t> choose(0, candidateCount - 1);
  const BlockType replacement = candidates[choose(rerollRng_)];
  nextBlocks_.front() =
      std::make_unique<Block>(replacement, Block::getDefaultColor(replacement));
  if (fakeNextPreview_ == replacement) {
    fakeNextPreview_ = firstShape;
  }
  return true;
}

bool Player::removeLowestRow() {
  Board updatedBoard = board_;
  std::vector<std::shared_ptr<IBlockEffect>> removedEffects;
  if (!updatedBoard.removeLowestEligibleRow(removedEffects) ||
      (currentBlock_ && !updatedBoard.canPlace(*currentBlock_))) {
    return false;
  }
  board_ = std::move(updatedBoard);
  if (inBlockItem_ &&
      std::find(removedEffects.begin(), removedEffects.end(), inBlockItem_) != removedEffects.end()) {
    discardInBlockItem();
  }
  return true;
}

void Player::setBanner(const std::string &text, float duration) {
  bannerText_ = text;
  bannerTimer_ = duration;
}

void Player::updateBanner(float dt) {
  if (bannerTimer_ > 0.0f) {
    bannerTimer_ -= dt;
    if (bannerTimer_ <= 0.0f) {
      bannerTimer_ = 0.0f;
      bannerText_.clear();
    }
  }
}
