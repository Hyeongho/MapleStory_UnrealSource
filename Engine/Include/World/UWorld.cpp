#include "EnginePCH.h"
#include "Engine.h"

#include "World/UWorld.h"
#include "World/FMapScene.h"
#include "World/ULevel.h"

#include "Object/ACharacter.h"
#include "Object/APlayerController.h"

#include "Physics/URigidbody.h"

#include "Render/FCamera2D.h"

UWorld* GWorld = nullptr;

UWorld::UWorld() : m_PhysicsWorld(*this)
{
}

UWorld::~UWorld()
{
	// 맵 액터와 배경·타일 자원을 정리한 뒤 나머지 액터를 해제한다.
	UnloadLevel();
	DestroyMapScene();

	// 아직 DestroyActor()로 정리되지 않은 액터가 남아있으면 여기서 전부
	// 정리한다 — AActor::~AActor()가 자기 컴포넌트를 정리하는 것과 같은
	// 패턴을 한 단계 위(월드→액터)에서 반복.
	for (int32 i = 0; i < m_Actors.Num(); i++)
	{
		AActor* Actor = m_Actors[i];
		Actor->EndPlay();
		Actor->~AActor();
		FMemory::Free(Actor);
	}

	m_Actors.Empty();
}

void UWorld::DestroyActor(AActor* Actor)
{
	if (!Actor)
	{
		return;
	}

	int32 Index = m_Actors.Find(Actor);
	if (Index == INDEX_NONE)
	{
		return;
	}

	m_Actors.RemoveAtSwap(Index);

	if (m_ActiveLevel)
	{
		m_ActiveLevel->m_ActorIds.Remove(Actor->GetActorId());
	}

	if (ACharacter* pCharacter = Cast<ACharacter>(Actor))
	{
		if (APlayerController* pController = GetFirstPlayerController())
		{
			if (pController->GetCharacter() == pCharacter)
			{
				pController->UnPossess();
			}
		}
	}

	Actor->EndPlay();
	Actor->~AActor();
	FMemory::Free(Actor);
}

void UWorld::Tick(float DeltaTime)
{
	for (int32 i = 0; i < m_Actors.Num(); i++)
	{
		m_Actors[i]->Tick(DeltaTime);
	}

	m_PhysicsWorld.Tick(DeltaTime);

	if (m_pMapScene)
	{
		m_pMapScene->Tick(DeltaTime);
		UpdateCharacterLayers();
	}
}

void UWorld::Render(FRenderQueue& Queue)
{
	// 맵과 액터는 같은 큐에 제출하고 최종 앞뒤 순서는 큐에서 정렬한다.
	if (m_pMapScene)
	{
		m_pMapScene->Render(Queue);
	}

	for (int32 i = 0; i < m_Actors.Num(); i++)
	{
		m_Actors[i]->Render(Queue);
	}
}

bool UWorld::LoadLevel(UEngine& Engine, const TSharedPtr<ULevel>& Level)
{
	if (m_bChangingLevel || m_ActiveLevel || m_pMapScene || !Level || Level->m_pEngine || !Engine.IsInitialized() || &Engine.GetWorld() != this)
	{
		return false;
	}

	m_bChangingLevel = true;

	m_ActiveLevel = Level;
	m_ActiveLevel->m_pEngine = &Engine;

	const bool bLoaded = m_ActiveLevel->OnLoad(Engine);

	m_bChangingLevel = false;

	if (!bLoaded)
	{
		UnloadLevel();
	}

	return bLoaded;
}

void UWorld::UnloadLevel()
{
	if (m_bChangingLevel || !m_ActiveLevel)
	{
		return;
	}

	m_bChangingLevel = true;
	m_ActiveLevel->DestroyLevelActors();

	DestroyMapScene();

	m_ActiveLevel->m_pEngine->GetCamera().ClearWorldBounds();
	m_ActiveLevel->m_pEngine = nullptr;

	m_ActiveLevel.Reset();

	m_bChangingLevel = false;
}

ULevel* UWorld::GetActiveLevel()
{
	return m_ActiveLevel.Get();
}

const ULevel* UWorld::GetActiveLevel() const
{
	return m_ActiveLevel.Get();
}

AActor* UWorld::FindActorById(uint32 ActorId) const
{
	for (int32 i = 0; i < m_Actors.Num(); i++)
	{
		if (m_Actors[i]->GetActorId() == ActorId)
		{
			return m_Actors[i];
		}
	}

	return nullptr;
}

FMapScene& UWorld::CreateMapScene()
{
	if (!m_pMapScene)
	{
		m_pMapScene = new FMapScene(*this);
	}

	return *m_pMapScene;
}

void UWorld::DestroyMapScene()
{
	if (!m_pMapScene)
	{
		return;
	}

	// 맵 액터의 EndPlay 중에는 이미 분리된 씬을 다시 조회하지 않도록 한다.
	FMapScene* pMapScene = m_pMapScene;
	m_pMapScene = nullptr;
	pMapScene->Clear();
	delete pMapScene;
}

FMapScene* UWorld::GetMapScene()
{
	return m_pMapScene;
}

const FMapScene* UWorld::GetMapScene() const
{
	return m_pMapScene;
}

void UWorld::UpdateCharacterLayers()
{
	if (!m_pMapScene)
	{
		return;
	}

	APlayerController* pController = GetFirstPlayerController();

	for (int32 i = 0; i < m_Actors.Num(); i++)
	{
		ACharacter* pCharacter = Cast<ACharacter>(m_Actors[i]);

		if (pCharacter)
		{
			if (const FRect* Bounds = m_pMapScene->GetWorldBounds())
			{
				// 물리 비활성 캐릭터와 직접 이동도 같은 맵 경계를 적용한다.
				m_PhysicsWorld.ConstrainCharacterToBounds(*pCharacter, *Bounds);
			}

			m_pMapScene->UpdateCharacterLayer(*pCharacter);

			if (pController && pController->GetCharacter() == pCharacter && !pCharacter->GetComponent<URigidbody>())
			{
				// 물리 몸체가 없는 플레이어만 위치 아래의 발판으로 그리기 순서를 갱신한다.
				const int32 FootholdId = m_pMapScene->FindFootholdBelow(pCharacter->GetLocation());
				if (FootholdId != INDEX_NONE)
				{
					m_pMapScene->SetCharacterFoothold(*pCharacter, FootholdId);
				}
			}
		}
	}
}


APlayerController* UWorld::GetFirstPlayerController() const
{
	// 액터 배열에서 조회하므로 컨트롤러를 파괴한 뒤 별도 포인터가 남지 않는다.
	for (int32 i = 0; i < m_Actors.Num(); i++)
	{
		if (APlayerController* pController = Cast<APlayerController>(m_Actors[i]))
		{
			return pController;
		}
	}

	return nullptr;
}