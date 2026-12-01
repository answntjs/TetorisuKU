#include "_StoryPresentation.h"
#include "_Console.h"
#include "../Domain/_InBlockItem.h"
#include "../Domain/_PursuitStage.h"
#include <algorithm>
#include <array>

namespace
{
	using Portrait = std::array<std::string_view, 16>;
	using SmallSprite = std::array<std::string_view, 6>;

	constexpr Portrait kTeamLeaderProfile{{
		"................",
		".....KKKKKK.....",
		"....KggggggK....",
		"...KggGGGGggK...",
		"...KgGSSSSSgK...",
		"...KgSSSSSSSK...",
		"...KgSsKKKSSK...",
		"...KgSSKSsSSSK..",
		"....KSSSSSSKK...",
		"....KsSSSKsK....",
		".....KsSSSK.....",
		"...KKKsSSsKKK...",
		"..KPPPWKKWPPPK..",
		".KPPYPPWKPPYPPK.",
		".KPPPPPKKPPPPPK.",
		"..KPPPPKKPPPPK.."
	}};

	constexpr Portrait kDetectiveProfile{{
		"................",
		".....BBBBBB.....",
		"....BUUUUUUB....",
		"...BUUUYOUUUB...",
		"...BBBBBBBBBB...",
		"..KKKKKKKKKKKK..",
		"....KSSSSSSK....",
		"....KSSSKSSSK...",
		"....KSSSSSKK....",
		".....sSSKSK.....",
		".....KKKKK......",
		"...BBUWWUBB.....",
		"..BBBUWWUBBB....",
		".BBBBBBYBBBBB...",
		".BBBBBBBUBBBB...",
		"..BBBBBBBBBB...."
	}};

	constexpr std::array<Portrait, StoryCaseCount + 1> kPortraits{{
		// 경찰
		{{
			"................",
			".....BBBBBB.....",
			"....BUUUUUUB....",
			"...BUUUYOUUUB...",
			"...BBBBBBBBBB...",
			"..KKKKKKKKKKKK..",
			"....KSSSSSK.....",
			"....KSKSKSK.....",
			"....KSSSSSK.....",
			".....sSSSs......",
			".....KKKKK......",
			"...BBUWWUBB.....",
			"..BBBUWWUBBB....",
			".BBBBBBYBBBBB...",
			".BBBBBBBUBBBB...",
			"..BBBBBBBBBB...."
		}},
		// 경범죄
		{{
			"................",
			"....rrrrr.......",
			"...rRRRRrr......",
			"..rRROORRRr.....",
			"..RRRRRRRrrr....",
			"..KKKKKKKKKKKK..",
			"...KSSSSSs......",
			"...KSsKSSKs.....",
			"...KSSSSSSK.....",
			"....sSSSK.......",
			"....rsssr.......",
			"..rRRwwRRr......",
			".rRrRWWRRRr.....",
			".rrRrWWrRRrr....",
			"..rrrrKrrrrr....",
			"................"
		}},
		// 소매치기
		{{
			"................",
			"......ggg.......",
			"....gGggGg......",
			"...gGGggGGg.....",
			"..gGGKKKKGGg....",
			"..gGKSsSsKGg....",
			"..gGKsKSKKGg....",
			"...gKKKKKKg..W..",
			"....gKKKKg..W.W.",
			".....gKKg..WWW..",
			"...gGgGGGg.WGw..",
			"..gGGgGGgggGGw..",
			"..gGGGGGgggg....",
			"...ggggggg......",
			"....KKKKK.......",
			"................"
		}},
		// 사기
		{{
			"................",
			".....KKKKK......",
			".....KVVVK......",
			".....KVKVK......",
			".....KvvvK......",
			"...KKKKKKKKK....",
			".....SSSSS......",
			".....KsKOSs.....",
			".....SSsOws.....",
			"......sKss......",
			".....vWwVv......",
			"...vVvWOVVv.....",
			"..vVVVWOVVVv....",
			"..vVvVwovVvV....",
			"...vvvvvvvv.....",
			"................"
		}},
		// 강도
		{{
			"................",
			"......KKK.......",
			"....KKKKKKK.....",
			"...KKKKgKKKK....",
			"...KKYYYYYKK....",
			"...KYOYYOYKK....",
			"...KYKYYKYKK....",
			"....YYOOYYK.....",
			".....OoOOK......",
			"...gGGKKGGg.....",
			"..gGGGGGGGGg....",
			".gGGoGGGGoGGg...",
			"gGGYYGGGYYGGGg..",
			".ggggGGGGgggg...",
			"..KKKKKKKKKK....",
			"................"
		}},
		// 살인 사건
		{{
			".........vv.....",
			"........vKVv....",
			"......vvKKVK....",
			".....vKKKKVKv...",
			"....vKvKKKKKKv..",
			"....vKWwKKKKKv..",
			"...vKKKKKKKvv...",
			"...vKKKKKKKv....",
			"..vKKKKKKKv.....",
			"..vKvKKKKKKv....",
			".vKKvvKKKKKv....",
			".vKKKVvKKKKKv...",
			"vKKKKKVvKKKKKv..",
			"vvKKKKKVvKKKKKv.",
			"..vvvvvvvvvvvv..",
			"................"
		}}
	}};

	constexpr std::array<SmallSprite, StoryCaseCount> kSuspects{{
		{{ "..rR..", ".rRRr.", "KKKKKK", ".KSKs.", ".rSSr.", ".rrRr." }},
		{{ "..gg..", ".gGGg.", ".gSKg.", ".gKKgW", ".gGGWW", "..ggg." }},
		{{ "..KvK.", "..KvK.", ".KKKKK", "..SsO.", ".vWVv.", ".vvVv." }},
		{{ "..KK..", ".KYYK.", ".YKYY.", "..Oo..", "gGoOGg", "ggGGgg" }},
		{{ "...vv.", "..vKKv", ".vWKKv", ".vKKv.", "vKKKv.", "vKKKKv" }}
	}};

	constexpr SmallSprite kPolice{{ "..BB..", ".BUUB.", "KKKKKK", ".KSKs.", ".BYYB.", ".BBBB." }};
	constexpr SmallSprite kCuffs{{ "......", ".WW.WW", "W..W.W", "W.W..W", ".W.WW.", "......" }};
	constexpr SmallSprite kLock{{ "..YY..", ".Y..Y.", ".Y..Y.", ".YYYY.", ".YKYY.", ".YYYY." }};
	constexpr SmallSprite kBadge{{ "..WW..", ".WYYW.", "WYYYYW", "WYOYYW", ".WYYW.", "..WW.." }};

	using StoryPresentation::DialogueLine;
	using StoryPresentation::Speaker;
	using DialogueExchange = std::array<DialogueLine, 2>;

	constexpr std::array<DialogueLine, 7> kFirstBriefing{{
		{ Speaker::TeamLeader, "신입 !! 첫 출동이지?\n상가 뒤 골목에서 소란을 피운 놈이 블록으로 길을 막으며 달아나고 있어" },
		{ Speaker::Detective, "블록으로 막힌 길은 어떻게 엽니까?" },
		{ Speaker::TeamLeader, "빈틈없이 한 줄을 채우면 그 줄이 무너져\n늦으면 더 멀어지니까 빨리 따라붙어" },
		{ Speaker::TeamLeader, "지원팀에서 파란 표식을 붙인 블록을 보낼 거야\n표식을 지우면 지원을 받을 수 있어" },
		{ Speaker::Detective, "빨간 표식도 있던데요?" },
		{ Speaker::TeamLeader, "누가 중간에 손을 댄 모양이야\n빨간 건 기한 안에 지워 놔두면 함정이 작동한다" },
		{ Speaker::Detective, "막힌 길부터 열겠습니다" }
	}};

	constexpr DialogueExchange kDuelBriefing{{
		{ Speaker::Police, "이번엔 놓치지 않는다" },
		{ Speaker::Thief, "따라올 수 있으면 와 봐" }
	}};

	struct CaseBriefing
	{
		DialogueExchange opening;
		DialogueExchange handoff;
	};

	constexpr std::array<CaseBriefing, StoryCaseCount - 2> kLaterBriefings{{
		{
			{{
				{ Speaker::TeamLeader, "시장에 소매치기 신고가 잇따라 들어왔어\n현장에 가서 확인해 "
					"앞서 나간 순찰도 자기 물건을 털렸어 너도 조심해" },
				{ Speaker::Detective, "신고가 들어온 구역부터 돌아보겠습니다" }
			}},
			{{
				{ Speaker::TeamLeader, "첫 출동치고 침착했어\n내일부터 시장 순찰에 들어가 요 며칠 소매치기 신고가 계속 들어와 "
					"앞서 나간 순찰도 자기 물건을 털렸어 쫓는 동안 네 것에도 눈 떼지 마" },
				{ Speaker::Detective, "신고가 들어온 구역부터 돌아보겠습니다" }
			}}
		},
		{
			{{
				{ Speaker::TeamLeader, "사기 신고가 들어왔는데 피해자들 말이 다 달라 네가 처음부터 다시 들어봐 "
					"다음에 뭐가 올지 뻔해 보일 때 조심해 그렇게 보이게 해 둔 걸 수도 있어" },
				{ Speaker::Detective, "각자 어디서 그 사람을 만났는지부터 물어보겠습니다" }
			}},
			{{
				{ Speaker::TeamLeader, "그 인파 속에서도 잘 잡았어, 이번엔 사기 신고인데 피해자들 말이 다 달라 네가 처음부터 다시 들어봐 "
					"다음에 뭐가 올지 뻔해 보일 때 조심해 그렇게 보이게 해 둔 걸 수도 있어" },
				{ Speaker::Detective, "각자 어디서 그 사람을 만났는지부터 물어보겠습니다" }
			}}
		},
		{
			{{
				{ Speaker::TeamLeader, "강도 현장에 인질이 있어 네가 먼저 상황을 파악해 "
					"놈이 사람을 붙잡으면, 그때부턴 쫓는 것보다 빼내는 게 먼저야" },
				{ Speaker::Detective, "도착하면 인질이 어디 있는지부터 확인하겠습니다" }
			}},
			{{
				{ Speaker::TeamLeader, "다들 같은 얘길 믿을 때 너만 다시 확인했지 이번 현장엔 인질이 있어 네가 먼저 상황을 파악해 "
					"놈이 사람을 붙잡으면, 그때부턴 쫓는 것보다 빼내는 게 먼저야" },
				{ Speaker::Detective, "도착하면 인질이 어디 있는지부터 확인하겠습니다" }
			}}
		}
	}};

	constexpr std::array<DialogueLine, 3> kFinalBriefing{{
		{ Speaker::TeamLeader, "현장에 낯익은 수법이 몇 개 나왔어 전에 우리가 잡아넣은 놈들이 쓰던 거야" },
		{ Speaker::Detective, "이번 용의자가 그 수법을 따라 한 겁니까?" },
		{ Speaker::TeamLeader, "그럴 수도 있지 애초에 그놈들한테 가르쳐 준 게 이 용의자였을 수도 있고 "
			"…먼저 쫓던 팀은 뒤쪽 길이 막히는 줄도 모르고 따라 들어갔다가 당했어 "
			"앞만 보고 뛰지 마 네가 놈을 쫓는 동안, 놈도 널 노리고 있으니까" }
	}};

	std::string describeDropSpeed(int blocks)
	{
		if (blocks == 0)
		{
			return "낙하 속도 정상";
		}
		return blocks < 0 ? "낙하 감속 " + std::to_string(-blocks) + "개 남음"
			: "낙하 가속 " + std::to_string(blocks) + "개 남음";
	}

	Color pixelColor(char pixel)
	{
		switch (pixel)
		{
		case 'K': return Color::Black;
		case 'S': return Color::Yellow;
		case 's': return Color::DarkYellow;
		case 'w': return Color::Gray;
		case 'W': return Color::White;
		case 'G': return Color::Gray;
		case 'g': return Color::DarkGray;
		case 'Y': return Color::Yellow;
		case 'O': return Color::DarkYellow;
		case 'o': return Color::DarkRed;
		case 'B': return Color::Blue;
		case 'P': return Color::DarkBlue;
		case 'U': return Color::SkyBlue;
		case 'V': return Color::Violet;
		case 'v': return Color::DarkViolet;
		case 'R': return Color::Red;
		case 'r': return Color::DarkRed;
		default: return Color::Black;
		}
	}

	template<std::size_t Height>
	void drawSprite(Console& console, int x, int y, const std::array<std::string_view, Height>& pixels,
		std::size_t scale = 1, bool faceLeft = false)
	{
		static_assert(Height % 2 == 0);
		for (std::size_t row = 0; row < Height * scale; row += 2)
		{
			const auto topRow = pixels[row / scale];
			const auto bottomRow = pixels[(row + 1) / scale];
			for (std::size_t col = 0; col < topRow.size(); ++col)
			{
				const auto pixel = faceLeft ? topRow.size() - 1 - col : col;
				const char top = topRow[pixel];
				const char bottom = bottomRow[pixel];
				if (top != '.' || bottom != '.')
				{
					const auto foreground = pixelColor(top);
					const auto background = pixelColor(bottom);
					for (std::size_t copy = 0; copy < scale; ++copy)
					{
						console.drawGlyph(x + static_cast<int>(col * scale + copy), y + static_cast<int>(row / 2),
							"▀", 1, foreground, background);
					}
				}
			}
		}
	}
}

void StoryPresentation::drawPortrait(Console& console, int x, int y, int caseNumber)
{
	drawSprite(console, x, y, kPortraits[std::clamp(caseNumber, 0, StoryCaseCount)]);
}

void StoryPresentation::drawBriefingPortrait(Console& console, int centerX, int y, Speaker speaker, bool faceLeft)
{
	const Portrait& portrait = speaker == Speaker::TeamLeader ? kTeamLeaderProfile
		: speaker == Speaker::Thief ? kPortraits.back() : kDetectiveProfile;
	constexpr std::size_t scale = 2;
	const int halfWidth = static_cast<int>(portrait.front().size() * scale / 2);
	drawSprite(console, centerX - halfWidth, y, portrait, scale, faceLeft);
}

std::string_view StoryPresentation::speakerName(Speaker speaker)
{
	switch (speaker)
	{
	case Speaker::TeamLeader: return "팀장";
	case Speaker::Detective: return "형사";
	case Speaker::Police: return "경찰";
	case Speaker::Thief: return "도둑";
	}
	return {};
}

void StoryPresentation::drawIcon(Console& console, int x, int y, Icon icon, int caseNumber)
{
	switch (icon)
	{
	case Icon::Police:
		drawSprite(console, x, y, kPolice);
		break;
	case Icon::Suspect:
		drawSprite(console, x, y, kSuspects[std::clamp(caseNumber, 1, StoryCaseCount) - 1]);
		break;
	case Icon::Arrest:
		drawSprite(console, x, y, kCuffs);
		break;
	case Icon::RotationLock:
		drawSprite(console, x, y, kLock);
		break;
	case Icon::Badge:
		drawSprite(console, x, y, kBadge);
		break;
	}
}

std::span<const StoryPresentation::DialogueLine> StoryPresentation::briefing(int caseNumber, bool handoff)
{
	const int number = std::clamp(caseNumber, 1, StoryCaseCount);
	if (number == 1)
	{
		return kFirstBriefing;
	}
	if (number == StoryCaseCount)
	{
		return kFinalBriefing;
	}
	const auto& brief = kLaterBriefings[number - 2];
	return handoff ? brief.handoff : brief.opening;
}

std::span<const StoryPresentation::DialogueLine> StoryPresentation::duelBriefing()
{
	return kDuelBriefing;
}

std::string_view StoryPresentation::dialogue(PursuitCue cue, int caseNumber)
{
	const bool copycat = caseNumber == StoryCaseCount;
	switch (cue)
	{
	case PursuitCue::HoldStolen:
		return copycat ? "그 소매치기도 이렇게 했던가 이거 가져갈게"
			: "아까 빼 둔 거? 내가 챙겼어";
	case PursuitCue::FalsePreview:
		return copycat ? "그 사기꾼 말이 맞네 보여 주기만 해도 믿잖아"
			: "사람들은 눈에 보이는 걸 전부 믿곤 하죠";
	case PursuitCue::HostageTaken:
		return copycat ? "그 강도가 뭐라고 했더라 저 사람 두고도 날 쫓을 거냐고"
			: "나 계속 쫓아올 거야? 저 사람 두고?";
	case PursuitCue::RotationLocked:
		return "그거 내가 좀 손봤어 돌려 봐야 소용없어";
	case PursuitCue::FearWarning:
		return FearOpening;
	case PursuitCue::FearRise:
		return "…공포가 차오르기 전까진";
	case PursuitCue::HostageExpired:
		return "구출 시간 초과 추격 점수 감소!";
	case PursuitCue::None:
		return {};
	}
	return {};
}

std::string StoryPresentation::itemNotice(const InBlockEffectResult& effect, InBlockKind kind, bool thief)
{
	using Effect = InBlockEffectType;
	const std::string prefix = kind == InBlockKind::Debuff ? "함정: "
		: thief ? "도주 지원: " : "지원팀: ";
	switch (effect.type)
	{
	case Effect::ItemRefill:
		return prefix + (effect.replenishedItem.empty() ? "장비 가득 찼다" : "장비 보충 " + effect.replenishedItem + " +1");
	case Effect::SlowDrop:
		return prefix + "제동 걸었다 " + describeDropSpeed(effect.blockCount);
	case Effect::RowRemoved:
		return prefix + "아래쪽 장애물 한 줄 치웠다";
	case Effect::NoRemovableRow:
		return prefix + "치울 수 있는 줄이 없다";
	case Effect::AttackLine:
		return prefix + "상대에게 방해 줄 한 줄";
	case Effect::EscapeShield:
		return prefix + "샛길 막았다 다음 도주 감점 1회 차단";
	case Effect::FastDrop:
		return prefix + "낙하 장치 폭주 " + describeDropSpeed(effect.blockCount);
	case Effect::GarbageLine:
		return prefix + "아래에서 잔해 한 줄이 올라왔다";
	case Effect::PursuitPenalty:
		return prefix + "헛길에 들어섰다 추격 거리가 벌어졌다";
	case Effect::RotationLock:
		return prefix + "회전 장치 고장 다음 " + std::to_string(effect.blockCount) + "개 회전 불가";
	case Effect::RepeatShape:
		return prefix + "공급 교란 다음 블록 " + std::to_string(effect.blockCount) + "개가 같은 모양";
	case Effect::None:
		return {};
	}
	return {};
}
