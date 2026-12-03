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
	constexpr std::array<DialogueLine, 11> kFirstBriefing{{
		{ Speaker::TeamLeader, "첫 출동이지?\n상가 뒤 골목이야\n신고 받고 갔더니 길을 블록으로 막아 놓고 튀었대" },
		{ Speaker::Detective, "막힌 길은 어떻게 엽니까?" },
		{ Speaker::TeamLeader, "가로 한 줄을 빈칸 없이 채워\n줄이 지워지면 위에 추격 점수가 올라\n목표까지 채우면 잡을 수 있어" },
		{ Speaker::TeamLeader, "가만있으면 놈이 계속 멀어져\n추격 점수가 0까지 떨어지면 놓치는 거야" },
		{ Speaker::TeamLeader, "[←] [→]로 옮겨\n[↑]로 시계 방향 [Z]로 반시계 방향으로 돌려" },
		{ Speaker::TeamLeader, "[↓]로 조금씩 내려\n자리가 맞으면 [SPACE]로 바로 떨어뜨려" },
		{ Speaker::TeamLeader, "당장 놓기 아까운 블록은 왼쪽 [SHIFT]로 빼 둬\n홀드 칸에 블록이 있으면 같은 키로 지금 블록이랑 바꿀 수 있어" },
		{ Speaker::TeamLeader, "보드 아래에 장비 세 개 보이지?\n[M]은 낙하 감속 [,]는 다음 블록 교체\n[.]은 아래쪽 장애물 한 줄 제거야" },
		{ Speaker::TeamLeader, "파란 B+는 지원팀 표식이야\n기한 안에 표식을 줄 삭제로 지우면 지원이 들어와" },
		{ Speaker::Detective, "빨간 표식도 있던데요?" },
		{ Speaker::TeamLeader, "누가 중간에 손을 댄 모양이야\n빨간 D!는 기한 안에 지워\n놔두면 함정이 작동한다" }
	}};

	constexpr auto kFirstBriefingAllCells = [] {
		auto lines = kFirstBriefing;
		lines[8].text = "파란 B+는 지원팀 표식이야\n기한 안에 표시된 네 칸을 전부 지우면 지원이 들어와";
		lines[10].text = "누가 중간에 손을 댄 모양이야\n기한 안에 빨간 D! 네 칸을 전부 지워\n놔두면 함정이 작동한다";
		return lines;
	}();

	constexpr std::array<DialogueLine, 5> kDuelBriefing{{
		{ Speaker::Police, "이번엔 놓치지 않는다" },
		{ Speaker::Thief, "따라올 수 있으면 와 봐" },
		{ Speaker::Guide, "추격 점수는 1500점에서 시작\n경찰이 줄을 지우면 올라가고 도둑이 지우면 내려감\n3000점이면 경찰 체포 성공   0점이면 도둑 도주 성공" },
		{ Speaker::Guide, "[A] [D] 이동   [W] [Q] 회전\n[S] 천천히 내리기   [SPACE] 바로 떨어뜨리기   왼쪽 [SHIFT] 홀드\n아이템   [Z] 감속   [X] 다음 블록 교체   [C] 한 줄 제거", "1P 경찰 조작" },
		{ Speaker::Guide, "[←] [→] 이동   [↑] [/] 회전\n[↓] 천천히 내리기   오른쪽 [SHIFT] 바로 떨어뜨리기   [ENTER] 홀드\n아이템   [M] 감속   [,] 다음 블록 교체   [.] 한 줄 제거", "2P 도둑 조작" }
	}};

	template<std::size_t Count>
	constexpr auto withOpening(std::array<DialogueLine, Count> lines, std::string_view opening)
	{
		lines.front().text = opening;
		return lines;
	}

	constexpr std::array<DialogueLine, 3> kPickpocketBriefing{{
		{ Speaker::TeamLeader, "첫 건은 순찰팀에 넘겼어\n이번엔 시장이야\n손님들이 지갑을 잃어버렸다는 신고가 계속 들어와" },
		{ Speaker::TeamLeader, "왼쪽 홀드 칸에 빼 둔 블록 있지?\n놈이 그걸 훔쳐 가기도 해\n훔쳐 가면 홀드 칸이 비어" },
		{ Speaker::TeamLeader, "앞서 나간 순찰도 자기 물건을 털렸어\n쫓는 동안 네 것에도 눈 떼지 마" }
	}};
	constexpr auto kPickpocketOpening = withOpening(kPickpocketBriefing,
		"시장 쪽에서 소매치기 신고가 계속 들어와\n손님들이 지갑을 잃어버렸대");

	constexpr std::array<DialogueLine, 3> kFraudBriefing{{
		{ Speaker::TeamLeader, "시장 건은 끝났어\n이번엔 사기야\n진술서가 세 장인데 피해자들이 기억하는 이름이 다 달라" },
		{ Speaker::TeamLeader, "사기꾼은 다음 블록의 모양도 속인다고 했어\n오른쪽 다음 칸 맨 위를 봐\n거기 보이는 것과 다른 블록이 내려올 수 있어" },
		{ Speaker::TeamLeader, "다음에 뭐가 올지 뻔해 보일 때 조심해\n그렇게 보이게 해 둔 걸 수도 있어" }
	}};
	constexpr auto kFraudOpening = withOpening(kFraudBriefing,
		"사기 신고가 들어왔어\n진술서가 세 장인데 피해자들이 기억하는 이름이 다 달라");

	constexpr std::array<DialogueLine, 4> kRobberyBriefing{{
		{ Speaker::TeamLeader, "강도 신고가 들어왔어\n안에 아직 사람이 있어" },
		{ Speaker::TeamLeader, "보드에 H!가 뜨면 거기에 인질이 있는 거야\n15초 안에 그 칸이 있는 줄을 지워" },
		{ Speaker::TeamLeader, "인질을 빼내야 줄을 지운 만큼 다시 따라붙을 수 있어\n시간을 넘기면 추격 점수도 깎여" },
		{ Speaker::TeamLeader, "놈이 사람을 붙잡으면\n그때부턴 쫓는 것보다 빼내는 게 먼저야" }
	}};

	constexpr std::array<DialogueLine, 7> kFinalBriefing{{
		{ Speaker::TeamLeader, "강도 용의자는 인계했어\n이번엔 살인 사건이야\n먼저 현장 사진부터 봐" },
		{ Speaker::TeamLeader, "현장에 낯익은 수법이 몇 개 나왔어\n전에 우리가 잡아넣은 놈들이 쓰던 거야" },
		{ Speaker::Detective, "이번 용의자가 그 수법을 따라 한 겁니까?" },
		{ Speaker::TeamLeader, "그럴 수도 있지\n애초에 그놈들한테 가르쳐 준 게 이 용의자였을 수도 있고" },
		{ Speaker::TeamLeader, "추격 중에 블록이 갑자기 안 돌아갈 수 있어\n맨 아래 지울 수 없는 줄이 올라왔다는 보고도 있었어" },
		{ Speaker::TeamLeader, "먼저 쫓던 팀은 뒤쪽 길이 막힌 줄도 모르고 들어갔다가 당했어" },
		{ Speaker::TeamLeader, "앞만 보고 뛰지 마\n네가 놈을 쫓는 동안 놈도 널 노리고 있으니까" }
	}};
	constexpr auto kFinalOpening = withOpening(kFinalBriefing, "살인 사건 현장 사진이야\n먼저 이것부터 봐");

	struct CaseBriefing
	{
		std::span<const DialogueLine> opening;
		std::span<const DialogueLine> handoff;
	};

	constexpr std::array<CaseBriefing, StoryCaseCount - 1> kLaterBriefings{{
		{ kPickpocketOpening, kPickpocketBriefing },
		{ kFraudOpening, kFraudBriefing },
		{ kRobberyBriefing, kRobberyBriefing },
		{ kFinalOpening, kFinalBriefing }
	}};

	constexpr std::array<DialogueLine, 2> kPromotion{{
		{ Speaker::TeamLeader, "쿠형사\n살인 사건 검거 공로를 인정해 오늘부로 진급을 명한다" },
		{ Speaker::TeamLeader, "수고했다\n오늘은 무전기 꺼도 돼" }
	}};

	std::string describeDropSpeed(int blocks)
	{
		if (blocks == 0)
		{
			return "낙하 속도 정상";
		}
		return blocks < 0 ? "낙하 감속 · " + std::to_string(-blocks) + "개 남음"
			: "낙하 가속 · " + std::to_string(blocks) + "개 남음";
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
	case Speaker::Detective: return "쿠형사";
	case Speaker::Police: return "경찰";
	case Speaker::Thief: return "도둑";
	case Speaker::Guide: return "경기 안내";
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

std::span<const StoryPresentation::DialogueLine> StoryPresentation::briefing(int caseNumber, bool handoff,
	InBlockClearRule rule)
{
	const int number = std::clamp(caseNumber, 1, StoryCaseCount);
	if (number == 1)
	{
		return rule == InBlockClearRule::AllCells ? kFirstBriefingAllCells : kFirstBriefing;
	}
	const auto& brief = kLaterBriefings[number - 2];
	return handoff ? brief.handoff : brief.opening;
}

std::span<const StoryPresentation::DialogueLine> StoryPresentation::duelBriefing()
{
	return kDuelBriefing;
}

std::span<const StoryPresentation::DialogueLine> StoryPresentation::promotion()
{
	return kPromotion;
}

std::string_view StoryPresentation::dialogue(PursuitCue cue, int caseNumber)
{
	const bool copycat = caseNumber == StoryCaseCount;
	switch (cue)
	{
	case PursuitCue::HoldStolen:
		return copycat ? "그 소매치기도 이렇게 했던가  이거 가져갈게"
			: "아까 빼 둔 거? 내가 챙겼어";
	case PursuitCue::FalsePreview:
		return copycat ? "그 사기꾼 말이 맞네  보여 주기만 해도 믿잖아"
			: "사람들은 눈에 보이는 걸 전부 믿곤 하죠";
	case PursuitCue::HostageTaken:
		return copycat ? "그 강도가 뭐라고 했더라  저 사람 두고도 날 쫓을 거냐고"
			: "나 계속 쫓아올 거야? 저 사람 두고?";
	case PursuitCue::RotationLocked:
		return "그거 내가 좀 손봤어  돌려 봐야 소용없어";
	case PursuitCue::FearWarning:
		return FearOpening;
	case PursuitCue::FearRise:
		return "…공포가 차오르기 전까진";
	case PursuitCue::HostageExpired:
		return "구출 시간 초과 · 추격 점수 감소";
	case PursuitCue::None:
		return {};
	}
	return {};
}

std::string StoryPresentation::itemNotice(const InBlockEffectResult& effect, InBlockKind kind, bool thief)
{
	using Effect = InBlockEffectType;
	const std::string prefix = kind == InBlockKind::Debuff ? "함정 · "
		: thief ? "도주 지원 · " : "지원팀 · ";
	switch (effect.type)
	{
	case Effect::ItemRefill:
		return prefix + (effect.replenishedItem.empty() ? "장비 가득 참" : effect.replenishedItem + " +1");
	case Effect::SlowDrop:
	case Effect::FastDrop:
		return prefix + describeDropSpeed(effect.blockCount);
	case Effect::RowRemoved:
		return prefix + "아래쪽 장애물 한 줄 제거";
	case Effect::NoRemovableRow:
		return prefix + "제거할 수 있는 줄 없음";
	case Effect::AttackLine:
		return prefix + "상대 보드에 방해 줄 한 줄 전송";
	case Effect::EscapeShield:
		return prefix + "다음 도주 감점 1회 차단";
	case Effect::GarbageLine:
		return prefix + "내 보드에 방해 줄 한 줄 추가";
	case Effect::PursuitPenalty:
		return "함정 발동 · 추격 점수 감소";
	case Effect::RotationLock:
		return prefix + "다음 블록 " + std::to_string(effect.blockCount) + "개 회전 불가";
	case Effect::RepeatShape:
		return prefix + "다음 블록 " + std::to_string(effect.blockCount) + "개가 같은 모양으로 등장";
	case Effect::None:
		return {};
	}
	return {};
}
