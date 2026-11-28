#include "EnginePCH.h"
#include "Level/UMapleLevel.h"
#include "Engine.h"
#include "Character/AMapleCharacter.h"
#include "Character/AMapleTestMonster.h"
#include "Object/APlayerController.h"
#include "Physics/URigidbody.h"
#include "World/FMapLoader.h"
#include "World/FMapScene.h"

static const char* MAPLE_WZ_PATH = R"(C:\Nexon\Maple\Data\Base\Base.wz)";
static const char* MAPLE_MAP_PATH = R"(Map\Map\Map2\240020210.img)";
static const FVector2D MAPLE_PLAYER_START(-300.0f, 100.0f);
// 실제 클라이언트에서 확인할 ladderRope 배치 번호. INDEX_NONE이면 기본 시작점을 쓴다.
static constexpr int32 MAPLE_START_LADDER_ROPE_INDEX = 7;
// 사다리·로프 점프 직후 다시 매달릴 수 있을 때까지의 시간(초).
static constexpr float MAPLE_CLIMB_REENTRY_DELAY = 0.2f;
// 지면에서 떨어진 직후 첫 점프를 허용하는 시간(초).
static constexpr float MAPLE_COYOTE_TIME = 0.1f;
static const char* MAPLE_LOADOUT_SPEC = "2015,12015,53003,65007,,,1054087,,1073816,,,,1703431,,,,,,,,,,,,,,,,";

struct FMapleTestMonsterPlacement
{
	const char* m_StandNodePath;
	FVector2D m_Location;
	int32 m_FrameCount = 0;
	bool m_bFlipHorizontal = false;
	float m_MaxHealth = 100.0f;
	FVector2D m_HurtboxHalfExtent = FVector2D(18.0f, 24.0f);
};

static const FMapleTestMonsterPlacement MAPLE_TEST_MONSTERS[] =
{
	{ R"(Mob/8882001.img/stand)", FVector2D(-250.0f, 100.0f) }, // 경로를 지정하면 이 위치에 배치한다.
	{ R"(Mob/8882001.img/stand)", FVector2D(-200.0f, 100.0f) }, // 경로를 지정하면 이 위치에 배치한다.
};

const char* UMapleLevel::GetWzPath() const
{
	return MAPLE_WZ_PATH;
}

const char* UMapleLevel::GetMapPath() const
{
	return MAPLE_MAP_PATH;
}

bool UMapleLevel::OnLoad(UEngine& Engine)
{
	UWorld& World = GetWorld();
	APlayerController* pController = World.GetFirstPlayerController();
	if (!pController)
	{
		UE_LOG(LogCore, Warning, L"[MapleLevel] local player controller unavailable");
		return false;
	}

	// 맵 로더가 레벨 설정을 기존 월드의 맵 씬에 연결한다.
	FMapLoadOptions MapOptions;
	// 이 맵에서 표시하지 않을 obj 리소스를 Game에서 선택한다.
	// Emplace("guide", "tutorial")은 그 아래의 모든 오브젝트를 제외한다.
	// Emplace("guide", "tutorial", "key")는 key 아래의 모든 오브젝트를 제외한다.
	// 동일한 리소스의 특정 배치만 제외하려면 뒤에 레이어와 슬롯 번호를 추가한다.
	MapOptions.m_ExcludedObjects.Emplace("guide", "tutorial", "key", "4");
	if (!FMapLoader::LoadMap(Engine.GetDevice(), World, Engine.GetCamera(), MAPLE_WZ_PATH, MAPLE_MAP_PATH, MapOptions))
	{
		return false;
	}

	InitPlayer(Engine, *pController);
	InitTestMonsters(Engine);
	UE_LOG(LogCore, Log, L"[MapleLevel] initialized: map=%hs", MAPLE_MAP_PATH);
	return true;
}

void UMapleLevel::InitPlayer(UEngine& Engine, APlayerController& Controller)
{
	UWorld& World = GetWorld();
	AMapleCharacter* pPlayerCharacter = SpawnActor<AMapleCharacter>();
	pPlayerCharacter->InitializeAvatar(Engine.GetDevice(), MAPLE_WZ_PATH, MAPLE_LOADOUT_SPEC);
	pPlayerCharacter->SetLocation(MAPLE_PLAYER_START);

	// 시작점 아래의 실제 맵 발판에 발을 놓고, 같은 발판의 렌더링 레이어를 쓴다.
	if (FMapScene* pMapScene = World.GetMapScene())
	{
		// 선택한 사다리의 하단 발판에서 시작해 위 입력으로 바로 올라갈 수 있게 한다.
		if (MAPLE_START_LADDER_ROPE_INDEX != INDEX_NONE)
		{
			const TArray<FMapLadderRopeItem>& LadderRopes = pMapScene->GetLadderRopes();
			bool bFoundStart = false;
			for (int32 i = 0; i < LadderRopes.Num(); i++)
			{
				const FMapLadderRopeItem& LadderRope = LadderRopes[i];
				if (LadderRope.m_Index == MAPLE_START_LADDER_ROPE_INDEX)
				{
					// 실제 시작 높이는 하단 아래에서 가장 가까운 발판을 찾아 보정한다.
					const float BottomY = (float)FMath::Max(LadderRope.m_Y1, LadderRope.m_Y2);
					pPlayerCharacter->SetLocation(FVector2D((float)LadderRope.m_X, BottomY));
					bFoundStart = true;
					break;
				}
			}
			if (!bFoundStart)
			{
				UE_LOG(LogCore, Warning, L"[MapLadderRope] start slot %d not found; using default start", MAPLE_START_LADDER_ROPE_INDEX);
			}
		}
		const int32 InitialFootholdId = pMapScene->FindFootholdBelow(pPlayerCharacter->GetLocation());
		if (const FFoothold* Foothold = World.GetPhysicsWorld().FindFoothold(InitialFootholdId))
		{
			const FVector2D Location = pPlayerCharacter->GetLocation();
			pPlayerCharacter->SetLocation(FVector2D(Location.m_X, Foothold->GetHeightAtX(Location.m_X)));
			pMapScene->SetCharacterFoothold(*pPlayerCharacter, InitialFootholdId);
		}
	}
	pPlayerCharacter->EnablePhysics(FVector2D(12.0f, 24.0f));
	if (URigidbody* pBody = pPlayerCharacter->GetComponent<URigidbody>())
	{
		pBody->SetClimbReentryDelay(MAPLE_CLIMB_REENTRY_DELAY);
		pBody->SetCoyoteTime(MAPLE_COYOTE_TIME);
	}

	// 카메라는 캐릭터를 화면 중심에 두고 맵의 VR 경계 안에서 따라간다.
	Controller.Possess(pPlayerCharacter);
}

void UMapleLevel::InitTestMonsters(UEngine& Engine)
{
	UWorld& World = GetWorld();
	const FMapScene* pMapScene = World.GetMapScene();
	const FRect* pBounds = pMapScene ? pMapScene->GetWorldBounds() : nullptr;
	for (const FMapleTestMonsterPlacement& Placement : MAPLE_TEST_MONSTERS)
	{
		if (!Placement.m_StandNodePath)
		{
			continue;
		}
		if (!_finite(Placement.m_Location.m_X) || !_finite(Placement.m_Location.m_Y))
		{
			UE_LOG(LogCore, Warning, L"[TestMonster] invalid location: %hs", Placement.m_StandNodePath);
			continue;
		}
		if (pBounds && !pBounds->Contains(Placement.m_Location))
		{
			UE_LOG(LogCore, Warning, L"[TestMonster] location outside map bounds: %hs x=%.1f y=%.1f",
				Placement.m_StandNodePath, Placement.m_Location.m_X, Placement.m_Location.m_Y);
			continue;
		}

		AMapleTestMonster* pMonster = SpawnActor<AMapleTestMonster>();
		if (!pMonster->InitializeCombat(Placement.m_MaxHealth, Placement.m_HurtboxHalfExtent)
			|| !pMonster->InitializeStandAnimation(Engine.GetResourceManager(), MAPLE_WZ_PATH,
				Placement.m_StandNodePath, Placement.m_FrameCount))
		{
			World.DestroyActor(pMonster);
			continue;
		}
		pMonster->SetLocation(Placement.m_Location);
		pMonster->GetFlipbookComponent()->SetFlipHorizontal(Placement.m_bFlipHorizontal);
		if (pMapScene)
		{
			// 배치 좌표는 그대로 두고, 아래 발판은 렌더링 순서를 정하는 데만 쓴다.
			pMapScene->SetCharacterFoothold(*pMonster, pMapScene->FindFootholdBelow(Placement.m_Location));
		}
	}
}
