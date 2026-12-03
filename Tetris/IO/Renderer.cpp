#include "_Renderer.h"
#include "_StoryPresentation.h"
#include "_TextBox.h"
#include "../Domain/_PursuitStage.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>

void Renderer::drawStoryPortrait(Console& console, int x, int y, int portrait) const
{
	StoryPresentation::drawPortrait(console, x, y, portrait);
}

void Renderer::renderStoryBriefing(Console& console, const GameManager& gm,
	const StoryPresentation::DialogueLine& line, bool handoff, bool lastLine) const
{
	using StoryPresentation::Speaker;
	const bool solo = gm.getMode() == GameMode::StorySolo;
	const bool onRight = line.speaker == Speaker::Detective || line.speaker == Speaker::Thief;
	const auto accent = line.speaker == Speaker::TeamLeader ? Color::Yellow
		: line.speaker == Speaker::Thief ? Color::Violet : Color::SkyBlue;
	const int width = console.getWidth();
	const int margin = width / 10;
	const int speakerCenter = width / 2 + (onRight ? width / 8 : -width / 8);
	const auto* stage = gm.getStage();
	const int target = stage->getPursuitStatus()->target;

	const std::string heading = solo
		? std::string(handoff ? "다음 사건  |  " : "수사 브리핑  |  ") + stage->getConfig().name
		: "2인 추격전  |  경찰과 도둑";
	console.drawText(margin, 2, heading, Color::SkyBlue);
	if (line.speaker != Speaker::Guide)
	{
		StoryPresentation::drawBriefingPortrait(console, speakerCenter, 3, line.speaker, onRight);
	}

	TextBox box(margin, 19, width - 2 * margin - 4, std::string(line.text), BorderStyle::Bold);
	box.setTitle(std::string(line.heading.empty() ? StoryPresentation::speakerName(line.speaker) : line.heading));
	box.setFixedHeight(4);
	box.setColors(Color::White, accent, Color::Black, true);
	box.draw(console);

	if (solo)
	{
		console.drawText(margin, 26, "줄을 지우면 용의자와의 거리가 줄어든다.  체포 목표 "
			+ std::to_string(target) + "점", Color::Gray);
	}
	else
	{
		console.drawText(margin, 26, "경찰은 " + std::to_string(target) + "점에 체포, 도둑은 0점에 도주.", Color::Gray);
		console.drawText(margin, 27, "1P WASD / SPACE / LSHIFT    2P 방향키 / RSHIFT / ENTER", Color::Gray);
	}

	const std::string prompt = lastLine ? "[ENTER / SPACE] 추격 시작" : "[ENTER / SPACE] 다음 대사";
	console.drawText(width - margin - Console::getStringWidth(prompt), 28, prompt, accent);
}

void Renderer::renderStoryPromotion(Console& console, const std::string& result,
	const StoryPresentation::DialogueLine& line, bool lastLine) const
{
	drawStoryPortrait(console, 51, 3, 0);
	StoryPresentation::drawIcon(console, 56, 12, StoryPresentation::Icon::Badge);

	std::string body = result + "\n\n";
	body += StoryPresentation::speakerName(line.speaker);
	body += '\n';
	body += line.text;
	body += lastLine ? "\n\n[ENTER / SPACE] 타이틀    [R] 처음부터"
		: "\n\n[ENTER / SPACE] 다음 대사";
	TextBox box(31, 17, 56, body, BorderStyle::Bold);
	box.setTitle("포상 진급식");
	box.setColors(Color::White, Color::Yellow, Color::Black, true);
	box.draw(console);
}

void Renderer::drawPursuit(Console& console, const PursuitStatus& pursuit, const GameManager& gm) const
{
	using StoryPresentation::Icon;
	const bool duel = gm.getMode() == GameMode::StoryDuel;
	const int caseNumber = gm.getStage()->getConfig().stageNumber;
	const int gap = pursuit.target - pursuit.score;
	constexpr int policeX = 38;
	constexpr int nearestSuspectX = policeX + 7;
	constexpr int farthestSuspectX = 74;
	const int marker = nearestSuspectX + gap * (farthestSuspectX - nearestSuspectX) / pursuit.target;
	console.drawText(4, 2, duel ? "경찰과 도둑의 거리" : "용의자와의 거리", Color::SkyBlue);
	console.fillRect(policeX + 2, 5, 40, 1, '.', Color::DarkGray);
	console.fillRect(policeX + 3, 5, marker - policeX, 1, '-', Color::Violet);
	StoryPresentation::drawIcon(console, policeX, 2, Icon::Police);
	StoryPresentation::drawIcon(console, marker, 2, gap == 0 ? Icon::Arrest : Icon::Suspect,
		duel ? StoryCaseCount : caseNumber);
	console.drawText(84, 2, "추격 " + std::to_string(pursuit.score) + " / "
		+ std::to_string(pursuit.target), Color::Yellow);
	console.drawText(84, 4, gap == 0 ? "체포" : "남은 거리 " + std::to_string(gap), Color::Gray);

	if (duel)
	{
		if (pursuit.attackTime[0] > 0.0f)
		{
			const int travel = static_cast<int>((0.8f - pursuit.attackTime[0]) * 15.0f);
			console.drawText(policeX + 2 + travel, 5, (travel % 4 < 2) ? "*|==>" : "+|==>", Color::SkyBlue);
			console.drawText(4, 4, "경찰 차단선", Color::SkyBlue);
		}
		if (pursuit.attackTime[1] > 0.0f)
		{
			const int travel = static_cast<int>((0.8f - pursuit.attackTime[1]) * 15.0f);
			console.drawText(farthestSuspectX - travel, 5, "<-[]", Color::Violet);
			console.drawText(106, 5, "도둑 투척", Color::Violet);
		}
		return;
	}

	if (pursuit.escapeShieldCount > 0)
	{
		console.drawText(84, 3, "도주 감점 면제 " + std::to_string(pursuit.escapeShieldCount) + "회",
			Color::SkyBlue);
	}

	if (const auto* current = gm.getPlayer(0)->getCurrentBlock(); current && current->isRotationLocked())
	{
		StoryPresentation::drawIcon(console, 4, 3, Icon::RotationLock);
		console.drawText(12, 4, "회전 불가", Color::Yellow);
	}
	if (pursuit.hostageTime > 0.0f)
	{
		console.drawText(78, 24, "인질 " + std::to_string(static_cast<int>(std::ceil(pursuit.hostageTime)))
			+ "초  |  H! 줄 삭제", Color::Yellow);
	}
	if (gm.getPlayer(0)->getFakeNextPreview())
	{
		console.drawText(78, 25, "다음 블록 표시 위조", Color::Yellow);
	}
	if (pursuit.notice.timeLeft > 0.0f)
	{
		const auto line = StoryPresentation::dialogue(pursuit.notice.cue, caseNumber);
		if (pursuit.notice.cue == PursuitCue::HostageExpired)
		{
			console.drawText(78, 24, std::string(line), Color::Yellow);
		}
		else
		{
			console.drawText(4, 6, "용의자  \"" + std::string(line) + "\"", Color::Violet);
		}
	}
	if (pursuit.fear.timeLeft > 0.0f)
	{
		console.drawText(80, 6, "용의자  \"" + std::string(StoryPresentation::FearOpening) + "\"", Color::Violet);
		if (pursuit.fear.cue == PursuitCue::FearRise)
		{
			console.drawText(80, 7, std::string(StoryPresentation::dialogue(pursuit.fear.cue, caseNumber)),
				Color::Red);
			console.drawText(78, 26, "공포 층 한 줄 상승 · 삭제 불가", Color::Red);
		}
	}
}

void Renderer::renderGame(Console& console, const GameManager& gm) const
{
	const Stage* stage = gm.getStage();

	if (stage)
	{
		std::string header = std::string(kGameTitle) + "  |  " + stage->getConfig().name;
		if (gm.isBorderless())
		{
			header += "  |  [좌우 연결]";
		}
		if (stage->getConfig().garbageIntervalSec > 0.0f)
		{
			const int remain = std::max(0, static_cast<int>(
				stage->getConfig().garbageIntervalSec - stage->getGarbageTimer() + 0.99f));
			header += "  |  방해 줄: " + std::to_string(remain) + "초";
		}
		console.drawText(4, 1, header, Color::Yellow);
		console.drawText(96, 1, "[ESC] 일시정지", Color::DarkGray);
		if (const auto* pursuit = stage->getPursuitStatus())
		{
			drawPursuit(console, *pursuit, gm);
		}
	}

	for (size_t i = 0; i < gm.getPlayerCount(); ++i)
	{
		const Player* p = gm.getPlayer(i);
		if (p)
		{
			renderPlayer(console, *p, stage, gm.getMode(), i == 1);
		}
	}

	if (gm.getPlayerCount() == 1)
	{
		TextBox guide(78, gm.getPlayer(0)->getViewport().originY, 34,
			"좌/우  : 이동\n"
			"위 / Z : 시계 / 반시계 회전\n"
			"아래   : 소프트 드롭\n"
			"SPACE  : 하드 드롭\n"
			"LSHIFT : 홀드\n"
			"ESC    : 일시정지",
			BorderStyle::Single);
		guide.setTitle("조작키");
		guide.setColors(Color::Gray, Color::DarkSkyBlue, Color::Black, true);
		guide.draw(console);
	}
}

void Renderer::renderPlayer(Console& console, const Player& player, const Stage* stage, GameMode mode, bool secondPlayer) const
{
	const bool compactStory = mode == GameMode::StorySolo;
	const bool storyDuel = mode == GameMode::StoryDuel;
	const bool thief = storyDuel && secondPlayer;
	const Board& board = player.getBoard();
	const int ox = player.getViewport().originX;
	const int oy = player.getViewport().originY;
	const int bw = board.getWidth();
	const int vh = board.getVisibleHeight();
	const int hidden = board.getHiddenRows();

	const int stageNum = stage ? stage->getConfig().stageNumber : 1;
	const Color wallColor = static_cast<Color>((stageNum % 6) + 1);

	if (!compactStory)
	{
		const int nameX = thief ? ox + 4 + bw * 2 : ox + 1;
		console.drawText(nameX, oy - 1, player.getName(), Color::White);
	}

	for (int r = 0; r < vh; ++r)
	{
		console.drawChar(ox, oy + r, '|', wallColor);
		console.drawChar(ox + 1 + bw * 2, oy + r, '|', wallColor);
	}

	console.drawChar(ox, oy + vh, '+', wallColor);
	for (int c = 0; c < bw * 2; ++c)
	{
		console.drawChar(ox + 1 + c, oy + vh, '-', wallColor);
	}
	console.drawChar(ox + 1 + bw * 2, oy + vh, '+', wallColor);

	for (int r = 0; r < vh; ++r)
	{
		const int gridRow = r + hidden;
		for (int c = 0; c < bw; ++c)
		{
			const Cell& cell = board.getCell(gridRow, c);
			if (cell.occupied)
			{
				const char* glyph = cell.effect ? cell.effect->getCellGlyph() : cell.clearable ? "[]" : "##";
				const Color tint = cell.effect ? cell.effect->getTintColor() : cell.color;
				console.drawText(ox + 1 + c * 2, oy + r, glyph, tint);
			}
		}
	}

	if (player.isAlive() && player.getCurrentBlock() != nullptr)
	{
		const Block& cur = *player.getCurrentBlock();
		const int ghostY = board.getGhostY(cur);
		const int ghostDy = ghostY - cur.getY();

		if (ghostDy > 0)
		{
			const auto ghostCells = cur.getWorldCells(0, ghostDy);
			for (const auto& [col, gy] : ghostCells)
			{
				const int vr = gy - hidden;
				if (vr < 0 || vr >= vh) continue;
				if (col < 0 || col >= bw) continue;
				console.drawText(ox + 1 + col * 2, oy + vr, "[]", Color::Ghost);
			}
		}

		const auto effect = cur.getDestroyEffect();
		const auto activeCells = cur.getWorldCells();
		for (const auto& [col, ay] : activeCells)
		{
			const int vr = ay - hidden;
			if (vr < 0 || vr >= vh) continue;
			if (col < 0 || col >= bw) continue;
			const bool marked = effect && effect->marksCell(cur.getShape(), cur.getAngle(),
				col - cur.getX(), ay - cur.getY());
			const auto glyph = marked ? effect->getCellGlyph() : cur.isRotationLocked() ? "!!" : "[]";
			const Color color = marked ? effect->getTintColor() : cur.isRotationLocked() ? Color::Yellow : cur.getColor();
			console.drawText(ox + 1 + col * 2, oy + vr, glyph, color);
		}
	}

	const int holdX = ox - 12;
	drawSideBox(console, holdX, oy, 8, 4, "홀드", player.canHold() ? Color::SkyBlue : Color::DarkGray);
	drawMiniBlock(console, holdX + 1, oy + 1, player.getHoldBlock());

	const int sideX = ox + 2 + bw * 2 + 2;
	drawSideBox(console, sideX, oy, 8, 12, "다음", wallColor);
	int nextIdx = 0;
	for (const auto& nb : player.getNextBlocks())
	{
		if (nextIdx >= 3) break;
		if (const auto fake = player.getFakeNextPreview(); nextIdx == 0 && fake)
		{
			const Block decoy(*fake, Block::getDefaultColor(*fake));
			drawMiniBlock(console, sideX + 1, oy + 1, &decoy);
		}
		else
		{
			drawMiniBlock(console, sideX + 1, oy + 1 + nextIdx * 4, nb.get());
		}
		++nextIdx;
	}

	const int statY = oy + 15;
	if (compactStory)
	{
		console.drawText(78, 17, "점수 " + std::to_string(player.getScore()) + " · 줄 "
			+ std::to_string(player.getTotalClearedLines()) + " · 콤보 " + std::to_string(player.getComboCount()),
			Color::White);
		console.drawText(78, 19, "현재 상태", Color::SkyBlue);
	}
	else if (storyDuel)
	{
		const int duelStatY = oy + 14;
		console.drawText(sideX, duelStatY, "점수 " + std::to_string(player.getScore()), Color::White);
		console.drawText(sideX, duelStatY + 1, "줄 " + std::to_string(player.getTotalClearedLines()), Color::White);
		console.drawText(sideX, duelStatY + 2, "콤보 " + std::to_string(player.getComboCount()),
			player.getComboCount() > 0 ? Color::Yellow : Color::DarkGray);
		if (player.getLastClearedLines() > 0)
		{
			console.drawText(sideX, duelStatY + 3, "삭제 +" + std::to_string(player.getLastClearedLines()) + "줄",
				Color::SkyBlue);
		}
	}
	else
	{
		console.drawText(sideX, statY, "점수", Color::Gray);
		console.drawText(sideX, statY + 1, std::to_string(player.getScore()), Color::White);

		console.drawText(sideX, statY + 3, "줄", Color::Gray);
		if (stage && stage->getConfig().clearLineGoal > 0)
		{
			const int remain = std::max(0, stage->getConfig().clearLineGoal - player.getStageClearedLines());
			console.drawText(sideX, statY + 4, std::to_string(remain) + "줄 남음", Color::White);
		}
		else
		{
			console.drawText(sideX, statY + 4, std::to_string(player.getTotalClearedLines()), Color::White);
		}

		console.drawText(sideX, statY + 6, "콤보", Color::Gray);
		console.drawText(sideX, statY + 7, std::to_string(player.getComboCount()),
			player.getComboCount() > 0 ? Color::Yellow : Color::DarkGray);
		if (player.getLastClearedLines() > 0)
		{
			console.drawText(sideX, statY + 9, "삭제 +" + std::to_string(player.getLastClearedLines()) + "줄",
				Color::SkyBlue);
		}
	}

	const int statusX = compactStory ? 78 : ox + 1;
	const int bannerY = compactStory ? 20 : oy + vh + 1;
	if (player.getBannerTimer() > 0.0f && !player.getBannerText().empty())
	{
		console.drawText(statusX, bannerY, player.getBannerText(), Color::Yellow);
	}

	const int rotationLocks = player.getRotationLockBlockCount();
	const int repeats = player.getRepeatedBlockCount();
	if (player.isAlive() && (rotationLocks > 0 || repeats > 0))
	{
		std::string status;
		if (rotationLocks > 0)
		{
			status = "봉쇄 " + std::to_string(rotationLocks) + "개";
		}
		if (repeats > 0)
		{
			if (!status.empty())
			{
				status += "  ";
			}
			status += "반복 " + std::to_string(repeats) + "개";
		}
		console.drawText(storyDuel ? sideX : statusX, storyDuel ? oy + vh - 2 : bannerY + 1, status, Color::Red);
	}

	const auto& items = player.getItems();
	if (!items.empty())
	{
		constexpr std::array labels{ "감속", "리롤", "한 줄" };
		const auto& keys = player.getKeyBinding().useItems;
		const int itemY = compactStory ? 18 : oy + vh + 3;
		int itemX = statusX;
		for (size_t slot = 0; slot < labels.size(); ++slot)
		{
			const int key = keys[slot];
			const char keyLabel = key == VK_OEM_COMMA ? ','
				: key == VK_OEM_PERIOD ? '.' : static_cast<char>(key);
			const int quantity = slot < items.size() ? items[slot].quantity : 0;
			const std::string label = std::string("[") + keyLabel + "] " + labels[slot]
				+ " " + std::to_string(quantity);
			console.drawText(itemX, itemY, label, quantity > 0 ? Color::SkyBlue : Color::DarkGray);
			itemX += Console::getStringWidth(label) + 2;
		}
	}

	if (const int blocks = player.getDropSpeedBlocks(); blocks != 0 && player.isAlive())
	{
		const bool accelerated = blocks > 0;
		const int speedY = storyDuel ? oy + vh - 1 : (compactStory ? 22 : oy + vh + 4);
		console.drawText(storyDuel ? sideX : statusX, speedY,
			std::string(accelerated ? "가속 " : "감속 ") + std::to_string(std::abs(blocks)) + "개 남음",
			accelerated ? Color::Red : Color::Yellow);
	}

	const int inBlockY = storyDuel ? bannerY + 1 : (compactStory ? 23 : oy + vh + 5);
	if (const auto* item = player.getInBlockItem())
	{
		std::string status = item->getName();
		if (item->isPlaced())
		{
			if (item->getRequiredCells() > 1)
			{
				const int cleared = item->getRequiredCells() - item->getRemainingCells();
				status += " " + std::to_string(cleared) + "/4칸";
			}
			status += " | " + std::to_string(item->getLockLimitRemaining()) + "개 남음";
		}
		else
		{
			status += " | 고정 대기";
		}
		console.drawText(statusX, inBlockY, status, item->getTintColor());
	}
	else if (const auto& notice = player.getStoryItemNotice(); notice.timeLeft > 0.0f)
	{
		const auto text = StoryPresentation::itemNotice(notice.effect, notice.kind, thief);
		const auto color = notice.kind == InBlockKind::Buff ? Color::SkyBlue : Color::Red;
		console.drawText(statusX, inBlockY, text, color);
	}

	if (!player.isAlive())
	{
		console.drawText(ox + 6, oy + 9, "게임 오버", Color::Red, Color::Black);
	}
}

void Renderer::drawMiniBlock(Console& console, int x, int y, const Block* block) const
{
	if (!block)
	{
		return;
	}
	const bool rotationLocked = block->isRotationLocked();
	const int angle = rotationLocked ? block->getAngle() : 0;
	const auto cells = block->getLocalCells(angle);
	const auto effect = block->getDestroyEffect();
	for (const auto& [cx, cy] : cells)
	{
		const bool marked = effect && effect->marksCell(block->getShape(), angle, cx, cy);
		const auto glyph = marked ? effect->getCellGlyph() : rotationLocked ? "!!" : "[]";
		const Color color = marked ? effect->getTintColor() : rotationLocked ? Color::Yellow : block->getColor();
		console.drawText(x + cx * 2, y + cy, glyph, color);
	}
}

void Renderer::drawSideBox(Console& console, int x, int y, int innerCols, int innerRows,
	const std::string& title, Color borderColor) const
{
	console.drawChar(x, y, '+', borderColor);
	console.drawChar(x, y + innerRows + 1, '+', borderColor);
	for (int cx = 1; cx <= innerCols; ++cx)
	{
		console.drawChar(x + cx, y, '-', borderColor);
		console.drawChar(x + cx, y + innerRows + 1, '-', borderColor);
	}
	console.drawChar(x + 1 + innerCols, y, '+', borderColor);
	console.drawChar(x + 1 + innerCols, y + innerRows + 1, '+', borderColor);

	for (int r = 1; r <= innerRows; ++r)
	{
		console.drawChar(x, y + r, '|', borderColor);
		console.drawChar(x + 1 + innerCols, y + r, '|', borderColor);
	}

	if (!title.empty())
	{
		console.drawText(x + 2, y, title, Color::White);
	}
}
