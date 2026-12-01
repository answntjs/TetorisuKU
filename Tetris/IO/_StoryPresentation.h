#pragma once

#include <span>
#include <string>
#include <string_view>

class Console;
enum class PursuitCue;
enum class InBlockKind;
struct InBlockEffectResult;

namespace StoryPresentation
{
	enum class Icon { Police, Suspect, Arrest, RotationLock, Badge };
	enum class Speaker { TeamLeader, Detective, Police, Thief };

	struct DialogueLine
	{
		Speaker speaker;
		std::string_view text;
	};

	void drawPortrait(Console& console, int x, int y, int caseNumber);
	void drawIcon(Console& console, int x, int y, Icon icon, int caseNumber = 1);
	void drawBriefingPortrait(Console& console, int centerX, int y, Speaker speaker, bool faceLeft);
	std::string_view speakerName(Speaker speaker);
	std::span<const DialogueLine> briefing(int caseNumber, bool handoff);
	std::span<const DialogueLine> duelBriefing();
	std::string_view dialogue(PursuitCue cue, int caseNumber);
	std::string itemNotice(const InBlockEffectResult& effect, InBlockKind kind, bool thief);
	inline constexpr std::string_view FearOpening = "다들 여기까진 잘 쫓아왔어";
	inline constexpr std::string_view Promotion = "이번 추격, 네가 끝냈어 오늘부로 진급이다";
}
