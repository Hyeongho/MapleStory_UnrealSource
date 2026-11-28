#pragma once

#include "World/UWorld.h"

// 월드에 붙어 있는 동안 해당 레벨의 초기화와 배치 액터의 수명을 관리한다.
class ULevel : public UObject
{
	DECLARE_CLASS(ULevel, UObject)

public:
	ULevel() = default;
	virtual ~ULevel() override = default;
	ULevel(const ULevel&) = delete;
	ULevel& operator=(const ULevel&) = delete;

protected:
	// 월드에 연결된 직후 불린다. false면 월드가 이 로드에서 만든 자원을 정리한다.
	virtual bool OnLoad(UEngine& Engine) = 0;
	UWorld& GetWorld() const;

	template<typename T>
	T* SpawnActor()
	{
		T* pActor = GetWorld().SpawnActor<T>();
		m_ActorIds.Add(pActor->GetActorId());
		return pActor;
	}

private:
	friend class UWorld;
	void DestroyLevelActors();

	UEngine* m_pEngine = nullptr;
	// 액터가 먼저 파괴될 수 있으므로 정리 목록에는 주소 대신 ID를 보관한다.
	TArray<uint32> m_ActorIds;
};
