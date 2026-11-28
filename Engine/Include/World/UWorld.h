#pragma once

#include "Object/UObject.h"
#include "Object/AActor.h"
#include "Core/Containers/TArray.h"
#include "Core/SmartPointer/TSharedPtr.h"
#include "Core/Templates/TypeTraits.h"
#include "Physics/PhysicsWorld.h"

class FRenderQueue;
class FMapScene;
class APlayerController;
class UEngine;
class ULevel;

class UWorld :
    public UObject
{
	DECLARE_CLASS(UWorld, UObject)
public:
	// 생성 / 소멸
	UWorld();
	virtual ~UWorld() override;
	UWorld(const UWorld&) = delete;
	UWorld& operator=(const UWorld&) = delete;

	// AActor::AddComponent<T>()와 동일한 패턴(Malloc+placement-new)으로
	// 액터를 만들고, 스폰 직후 BeginPlay()까지 자동 호출한다(언리얼 관례) —
	// 호출자가 따로 BeginPlay()를 부를 필요 없음.
	template<typename T>
	T* SpawnActor()
	{
		static_assert(TIsBaseOf<AActor, T>::Value, "SpawnActor<T>: T must derive from AActor");

		void* Mem = FMemory::Malloc(sizeof(T), alignof(T));
		T* NewActor = new (Mem) T();
		m_Actors.Add(static_cast<AActor*>(NewActor));
		NewActor->BeginPlay();

		return NewActor;
	}

	// EndPlay() + 명시적 소멸자 호출 + FMemory::Free, m_Actors에서 제거.
	void DestroyActor(AActor* Actor);

	// 월드 갱신 / 렌더링 — 맵 씬이 있는 경우에만 함께 처리한다.
	virtual void Tick(float DeltaTime) override;
	void Render(FRenderQueue& Queue);

	// 프레임 갱신 밖에서 활성 레벨 하나를 연결한다. 비어 있는 월드 씬에서 시작한다.
	bool LoadLevel(UEngine& Engine, const TSharedPtr<ULevel>& Level);
	void UnloadLevel();
	ULevel* GetActiveLevel();
	const ULevel* GetActiveLevel() const;

	// 선택적 맵 씬 관리 — 일반 월드와 물리 테스트는 맵 씬 없이 사용할 수 있다.
	FMapScene& CreateMapScene();
	void DestroyMapScene();
	FMapScene* GetMapScene();
	const FMapScene* GetMapScene() const;

	// 현재 단일 로컬 플레이어의 컨트롤러 조회. 없으면 nullptr를 반환한다.
	APlayerController* GetFirstPlayerController() const;

	// 나중에 네트워크 리플리케이션을 붙일 때 "메시지로 들어온 ID → 로컬
	// 액터"를 찾는 자리 — 지금은 선형 탐색으로 충분(액터 수가 적음).
	AActor* FindActorById(uint32 ActorId) const;

	const TArray<AActor*>& GetActors() const
	{
		return m_Actors;
	}

	FPhysicsWorld& GetPhysicsWorld()
	{
		return m_PhysicsWorld;
	}

	const FPhysicsWorld& GetPhysicsWorld() const
	{
		return m_PhysicsWorld;
	}

protected:
	// 물리 갱신 이후 현재 맵의 발판 정보로 캐릭터 렌더링 레이어를 갱신한다.
	void UpdateCharacterLayers();

private:
	TArray<AActor*> m_Actors;
	FPhysicsWorld m_PhysicsWorld;
	FMapScene* m_pMapScene = nullptr; // 월드가 소유하며 맵 로드 시에만 생성한다.
	TSharedPtr<ULevel> m_ActiveLevel;
	bool m_bChangingLevel = false;
};

extern UWorld* GWorld;
