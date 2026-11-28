#include "EnginePCH.h"

#include "Engine.h"
#include "Render/DXDevice.h"
#include "Render/DXSwapChain.h"
#include "Render/SpriteBatch.h"
#include "Render/RenderQueue.h"
#include "Render/FCamera2D.h"
#include "Timer/FTimerManager.h"
#include "World/UWorld.h"
#include "Physics/PhysicsWorld.h"
#include "Object/APlayerController.h"
#include "Audio/FAudioManager.h"
#include "UI/FUIViewport.h"
#include "Resource/FResourceManager.h"
#ifdef _DEBUG
#include "Render/FDebugDraw.h"
#endif

UEngine* GEngine = nullptr;

UEngine::UEngine() = default;

UEngine::~UEngine()
{
	Shutdown();
}

bool UEngine::Init(HWND hWnd, const FEngineInitParams& Params)
{
	if (m_bInitialized || GEngine || GDXDevice || GDXSwapChain || GRenderQueue || GCamera2D || GTimerManager || GWorld)
	{
		return false;
	}
	if (!hWnd || Params.m_WindowWidth == 0 || Params.m_WindowHeight == 0)
	{
		return false;
	}

	FLogger::Init();
	m_bLoggerInitialized = true;
	// 이미지·오디오 디코더가 사용하는 COM은 엔진 초기화 스레드에서 수명 전체에 걸쳐 유지한다.
	const HRESULT ComResult = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	if (FAILED(ComResult) && ComResult != RPC_E_CHANGED_MODE)
	{
		UE_LOG(LogCore, Error, L"[Engine] COM initialization failed: hr=0x%08X", (uint32)ComResult);
		Shutdown();
		return false;
	}
	// S_FALSE도 한 번 해제해야 한다. 다른 apartment가 이미 있으면 기존 초기화를 사용한다.
	m_bComInitialized = SUCCEEDED(ComResult);
	m_ClearColor = Params.m_ClearColor;
	m_SyncInterval = Params.m_SyncInterval;

	m_pDevice = new FDXDevice();
	if (!m_pDevice->Initialize())
	{
		Shutdown();
		return false;
	}
	GDXDevice = m_pDevice;

	m_pSwapChain = new FDXSwapChain();
	if (!m_pSwapChain->Initialize(*m_pDevice, hWnd, Params.m_WindowWidth, Params.m_WindowHeight))
	{
		Shutdown();
		return false;
	}
	GDXSwapChain = m_pSwapChain;

	m_pSpriteBatch = new FSpriteBatch();
	if (!m_pSpriteBatch->Initialize(*m_pDevice))
	{
		Shutdown();
		return false;
	}

	m_pRenderQueue = new FRenderQueue();
	GRenderQueue = m_pRenderQueue;

#ifdef _DEBUG
	if (Params.m_bDrawCollisionDebug)
	{
		m_pDebugDraw = new FDebugDraw();
		if (!m_pDebugDraw->Initialize(*m_pDevice))
		{
			UE_LOG(LogRenderer, Warning, L"[DebugDraw] initialization failed; collision overlay disabled");
			delete m_pDebugDraw;
			m_pDebugDraw = nullptr;
		}
	}
#endif

	m_pUIViewport = new FUIViewport();
	m_pUIViewport->Initialize(*m_pDevice);

	m_pCamera = new FCamera2D();
	m_pCamera->SetViewportSize((float)Params.m_WindowWidth, (float)Params.m_WindowHeight);
	m_pCamera->SetDisplayMode(Params.m_DisplayMode);
	GCamera2D = m_pCamera;

	m_pTimerManager = new FTimerManager();
	GTimerManager = m_pTimerManager;

	m_pWorld = new UWorld();
	GWorld = m_pWorld;

	// 출력 장치가 없어도 게임은 실행한다. 초기화 실패는 오디오 서비스에서 기록한다.
	m_AudioManager = MakeShared<FAudioManager>();
	m_AudioManager->Initialize();
	m_pResourceManager = new FResourceManager(*m_pDevice);

	m_bInitialized = true;
	GEngine = this;
	return true;
}

void UEngine::Shutdown()
{
	m_bInitialized = false;

	// 큐는 텍스처를 소유하지 않으므로 참조 대상을 해제하기 전에 비운다.
	if (m_pRenderQueue)
	{
		m_pRenderQueue->Clear();
	}

	// 월드와 카메라가 유효한 동안 외부에서 보관하는 레벨도 엔진에서 분리한다.
	if (m_pWorld)
	{
		m_pWorld->UnloadLevel();
	}

	// 큐의 비소유 텍스처 참조를 비운 뒤 위젯과 UI 공통 자원을 정리한다.
	delete m_pUIViewport;
	m_pUIViewport = nullptr;

	// 월드가 맵 씬과 액터를 정리한 뒤 마지막에 DirectX 디바이스를 해제한다.
	delete m_pWorld;
	if (GWorld == m_pWorld)
	{
		GWorld = nullptr;
	}
	m_pWorld = nullptr;

	// 액터가 에셋 참조를 놓은 뒤 캐시를 지우고 DirectX 디바이스는 나중에 해제한다.
	delete m_pResourceManager;
	m_pResourceManager = nullptr;

	// 월드의 오디오 컴포넌트를 먼저 중단한 뒤 보이스와 디코더를 COM보다 먼저 정리한다.
	if (m_AudioManager)
	{
		m_AudioManager->Shutdown();
	}
	m_AudioManager.Reset();

	delete m_pTimerManager;
	if (GTimerManager == m_pTimerManager)
	{
		GTimerManager = nullptr;
	}
	m_pTimerManager = nullptr;

	delete m_pCamera;
	if (GCamera2D == m_pCamera)
	{
		GCamera2D = nullptr;
	}
	m_pCamera = nullptr;

	delete m_pRenderQueue;
	if (GRenderQueue == m_pRenderQueue)
	{
		GRenderQueue = nullptr;
	}
	m_pRenderQueue = nullptr;

#ifdef _DEBUG
	delete m_pDebugDraw;
	m_pDebugDraw = nullptr;
#endif
	delete m_pSpriteBatch;
	m_pSpriteBatch = nullptr;

	delete m_pSwapChain;
	if (GDXSwapChain == m_pSwapChain)
	{
		GDXSwapChain = nullptr;
	}
	m_pSwapChain = nullptr;

	delete m_pDevice;
	if (GDXDevice == m_pDevice)
	{
		GDXDevice = nullptr;
	}
	m_pDevice = nullptr;

	if (GEngine == this)
	{
		GEngine = nullptr;
	}
	if (m_bComInitialized)
	{
		CoUninitialize();
		m_bComInitialized = false;
	}
	if (m_bLoggerInitialized)
	{
		FLogger::Shutdown();
		m_bLoggerInitialized = false;
	}
}

bool UEngine::IsInitialized() const
{
	return m_bInitialized;
}

void UEngine::Tick(float DeltaTime)
{
	if (!m_bInitialized)
	{
		return;
	}

	m_pTimerManager->Tick(DeltaTime);
	m_pWorld->Tick(DeltaTime);
	if (m_AudioManager)
	{
		m_AudioManager->Tick(DeltaTime);
	}
}

void UEngine::Render()
{
	if (!m_bInitialized)
	{
		return;
	}

	// 게임의 카메라 갱신이 끝난 뒤 배경 반복 범위와 액터 위치를 제출한다.
	m_pWorld->Render(*m_pRenderQueue);
	m_pUIViewport->SetViewportSize(FVector2D((float)m_pSwapChain->GetWidth(), (float)m_pSwapChain->GetHeight()));
	m_pUIViewport->Render(*m_pRenderQueue);
	m_pSwapChain->Clear(m_ClearColor);
	m_pRenderQueue->Flush(*m_pSpriteBatch);
#ifdef _DEBUG
	// 충돌 도형은 텍스처 없는 전용 배치로 출력하고, HUD는 기존 스프라이트 배치로 그린다.
	if (m_pDebugDraw && m_pDebugDraw->Begin(m_pCamera->GetViewMatrix(),
		(float)m_pSwapChain->GetWidth(), (float)m_pSwapChain->GetHeight()))
	{
		m_pWorld->GetPhysicsWorld().DrawDebug(*m_pDebugDraw, *m_pCamera);
		m_pDebugDraw->End();
	}
#endif
	m_pRenderQueue->FlushUI(*m_pSpriteBatch);
#ifdef _DEBUG
	m_pDevice->LogDebugMessages();
#endif
	m_pSwapChain->Present(m_SyncInterval);
}

FDXDevice& UEngine::GetDevice() const
{
	check(m_pDevice);
	return *m_pDevice;
}

UWorld& UEngine::GetWorld() const
{
	check(m_pWorld);
	return *m_pWorld;
}

FCamera2D& UEngine::GetCamera() const
{
	check(m_pCamera);
	return *m_pCamera;
}

FTimerManager& UEngine::GetTimerManager() const
{
	check(m_pTimerManager);
	return *m_pTimerManager;
}

const TSharedPtr<FAudioManager>& UEngine::GetAudioManager() const
{
	return m_AudioManager;
}

FUIViewport& UEngine::GetUIViewport() const
{
	check(m_pUIViewport);
	return *m_pUIViewport;
}

FResourceManager& UEngine::GetResourceManager() const
{
	check(m_pResourceManager);
	return *m_pResourceManager;
}

UPlayerInput& UEngine::GetPlayerInput() const
{
	// 플랫폼 코드에 조회 경로만 제공한다. 입력의 실제 소유자는 컨트롤러다.
	return GetPlayerController().GetPlayerInput();
}

APlayerController& UEngine::GetPlayerController() const
{
	APlayerController* pController = GetWorld().GetFirstPlayerController();
	check(pController);
	return *pController;
}

