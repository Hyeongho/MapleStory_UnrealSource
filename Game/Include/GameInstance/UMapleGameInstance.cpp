#include "EnginePCH.h"
#include "UMapleGameInstance.h"
#include "Engine.h"

#include "../Controller/AMaplePlayerController.h"

#include "../Character/AMapleCharacter.h"
#include "../Character/AMapleTestMonster.h"

#include "Render/FCamera2D.h"

#include "World/UWorld.h"
#include "World/FMapLoader.h"
#include "World/FMapScene.h"

#include "Physics/PhysicsWorld.h"
#include "Physics/URigidbody.h"

#include "Audio/FAudioManager.h"
#include "Audio/WzSoundLoader.h"

#include "UI/FUIViewport.h"
#include "../UI/UMapleHUD.h"

#include "../Level/UMapleLevel.h"

// 사용할 오디오 파일의 절대 경로 또는 실행 작업 폴더 기준 경로를 지정한다.
// 예: LR"(D:\MapleAssets\Audio\BGM.mp3)". nullptr이면 해당 사운드를 사용하지 않는다.
// WZ 사운드 선택은 Game에서 한다. BGM 노드를 지정하지 않으면 현재 맵의 info/bgm을 사용한다.
static constexpr bool MAPLE_USE_MAP_BGM = true;
static const char* MAPLE_BGM_WZ_NODE = nullptr;
static const char* MAPLE_ATTACK_SOUND_WZ_NODE = nullptr;

static const wchar_t* MAPLE_BGM_FILE = nullptr;
static const wchar_t* MAPLE_ATTACK_SOUND_FILE = nullptr;

// 제공된 StatusBar3 XML의 기본 스킨. false면 기존 단색 HP바를 사용한다.
static constexpr bool MAPLE_USE_WZ_HUD = true;
static const char* MAPLE_HUD_BACKGROUND_NODE = R"(UI\StatusBar3.img\mainBar\status\backgrnd)";
static const char* MAPLE_HUD_HEALTH_NODE = R"(UI\StatusBar3.img\mainBar\status\gauge\hp\layer:0)";
static const char* MAPLE_HUD_MANA_NODE = R"(UI\StatusBar3.img\mainBar\status\gauge\mp\layer:0)";
static const char* MAPLE_HUD_FRAME_NODE = R"(UI\StatusBar3.img\mainBar\status\layer:cover)";

// nullptr로 바꾸면 HUD 숫자를 Windows 글꼴로 표시한다.
static const char* MAPLE_HUD_NUMBER_FOLDER = R"(UI/StatusBar3.img/mainBar/status/gauge/number)";
// 마지막 역슬래시는 경로 구분자가 아니라 WZ Canvas의 실제 이름이다.
static const char* MAPLE_HUD_NUMBER_SEPARATOR = R"(UI/StatusBar3.img/mainBar/status/gauge/number/\)";

struct FMapleTestMonsterPlacement
{
	const char* m_StandNodePath;
	FVector2D m_Location;
	int32 m_FrameCount = 0;
	bool m_bFlipHorizontal = false;
};

static const FMapleTestMonsterPlacement MAPLE_TEST_MONSTERS[] =
{
	{ R"(Mob/8882001.img/stand)", FVector2D(-250.0f, 100.0f) }, // 경로를 지정하면 이 위치에 배치한다.
	{ R"(Mob/8882001.img/stand)", FVector2D(-200.0f, 100.0f) }, // 경로를 지정하면 이 위치에 배치한다.
};


UMapleGameInstance::UMapleGameInstance() = default;

UMapleGameInstance::~UMapleGameInstance()
{
	Shutdown();
}

bool UMapleGameInstance::Init(UEngine& Engine)
{
	if (!Super::Init(Engine))
	{
		return false;
	}

	const TSharedPtr<UMapleLevel> StartLevel = MakeShared<UMapleLevel>();

	if (!Engine.GetWorld().LoadLevel(Engine, StartLevel))
	{
		UE_LOG(LogCore, Error, L"[MapleGameInstance] start level initialization failed");
		return false;
	}

	InitAudio(StartLevel->GetWzPath(), StartLevel->GetMapPath());
	InitHUD(StartLevel->GetWzPath());

	return true;
}

void UMapleGameInstance::Shutdown()
{
	if (m_HUD && GEngine && GEngine->IsInitialized())
	{
		GEngine->GetUIViewport().RemoveWidget(m_HUD.Get());
	}

	m_HUD.Reset();

	Super::Shutdown();
}

void UMapleGameInstance::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const APlayerController* pController = GetEngine().GetWorld().GetFirstPlayerController();

	AMapleCharacter* pCharacter = pController ? Cast<AMapleCharacter>(pController->GetCharacter()) : nullptr;

	if (pCharacter)
	{
		pCharacter->UpdateAnimation();

		if (m_HUD)
		{
#ifdef _DEBUG
			if (m_HUD->GetVisibility() != ESlateVisibility::Visible)
			{
				UE_LOG(LogUI, Log, L"[MapleHUD] visible: controller=%p character=%p", (void*)pController, (void*)pCharacter);
			}
#endif

			m_HUD->SetVisibility(ESlateVisibility::Visible);
			m_HUD->UpdateHealth(pCharacter->GetHealth(), pCharacter->GetMaxHealth());
			m_HUD->UpdateMana(pCharacter->GetMana(), pCharacter->GetMaxMana());
		}
	}

	else if (m_HUD)
	{
#ifdef _DEBUG
		if (m_HUD->GetVisibility() != ESlateVisibility::Hidden)
		{
			UE_LOG(LogUI, Warning, L"[MapleHUD] hidden: player unavailable; controller=%p controlledCharacter=%p", (void*)pController, pController ? (void*)pController->GetCharacter() : nullptr);
		}
#endif

		m_HUD->SetVisibility(ESlateVisibility::Hidden);
	}
}

APlayerController* UMapleGameInstance::CreatePlayerController(UWorld& World)
{
	return World.SpawnActor<AMaplePlayerController>();
}

void UMapleGameInstance::InitAudio(const char* pWzPath, const char* pMapPath)
{
	const TSharedPtr<FAudioManager>& Audio = GetEngine().GetAudioManager();

	if (!Audio || !Audio->IsInitialized())
	{
		return;
	}

	Audio->SetBGMVolume(0.5f);
	Audio->SetSFXVolume(1.0f);

	const APlayerController* pController = GetEngine().GetWorld().GetFirstPlayerController();
	AMapleCharacter* pCharacter = pController ? Cast<AMapleCharacter>(pController->GetCharacter()) : nullptr;

	if (pCharacter)
	{
		Audio->SetListenerLocation(pCharacter->GetLocation());
	}

	TSharedPtr<USoundWave> BGM;

	if (MAPLE_BGM_FILE)
	{
		BGM = USoundWave::LoadFromFile(MAPLE_BGM_FILE);
	}

	else if (MAPLE_BGM_WZ_NODE)
	{
		BGM = FWzSoundLoader::LoadSound(pWzPath, MAPLE_BGM_WZ_NODE);
	}

	else if (MAPLE_USE_MAP_BGM)
	{
		BGM = FWzSoundLoader::LoadMapBGM(pWzPath, pMapPath);
	}

	if (BGM)
	{
		Audio->PlayBGM(BGM, 1.0f, 0.5f);
	}

	if (pCharacter)
	{
		if (MAPLE_ATTACK_SOUND_FILE)
		{
			pCharacter->SetAttackSound(USoundWave::LoadFromFile(MAPLE_ATTACK_SOUND_FILE));
		}

		else if (MAPLE_ATTACK_SOUND_WZ_NODE)
		{
			pCharacter->SetAttackSound(FWzSoundLoader::LoadSound(pWzPath, MAPLE_ATTACK_SOUND_WZ_NODE));
		}
	}
}

void UMapleGameInstance::InitHUD(const char* pWzPath)
{
	FUIViewport& Viewport = GetEngine().GetUIViewport();

	if (!Viewport.IsInitialized())
	{
		return;
	}

	m_HUD = MakeShared<UMapleHUD>();

	bool bInitialized = false;

	if (MAPLE_USE_WZ_HUD)
	{
		FMapleHUDWzStyle Style;

		Style.m_BackgroundPath = MAPLE_HUD_BACKGROUND_NODE;
		Style.m_HealthFillPath = MAPLE_HUD_HEALTH_NODE;
		Style.m_ManaFillPath = MAPLE_HUD_MANA_NODE;
		Style.m_FramePath = MAPLE_HUD_FRAME_NODE;
		Style.m_NumberFontPath = MAPLE_HUD_NUMBER_FOLDER;
		Style.m_NumberSeparatorPath = MAPLE_HUD_NUMBER_SEPARATOR;

		bInitialized = m_HUD->InitializeFromWz(GetEngine().GetDevice(), pWzPath, Style);

		if (!bInitialized)
		{
			UE_LOG(LogUI, Warning, L"[MapleHUD] WZ skin unavailable; using solid-color HP/MP bars");
		}
	}

	if (!bInitialized)
	{
		bInitialized = m_HUD->Initialize();
	}

	if (!bInitialized || !Viewport.AddWidget(m_HUD))
	{
		UE_LOG(LogUI, Warning, L"[MapleHUD] initialization failed");
		m_HUD.Reset();
		return;
	}

	const APlayerController* pController = GetEngine().GetWorld().GetFirstPlayerController();
	const AMapleCharacter* pCharacter = pController ? Cast<AMapleCharacter>(pController->GetCharacter()) : nullptr;

	if (pCharacter)
	{
		m_HUD->UpdateHealth(pCharacter->GetHealth(), pCharacter->GetMaxHealth());
		m_HUD->UpdateMana(pCharacter->GetMana(), pCharacter->GetMaxMana());
	}

	else
	{
		m_HUD->SetVisibility(ESlateVisibility::Hidden);
	}
}
