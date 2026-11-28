#include "EnginePCH.h"
#include "World/ULevel.h"
#include "Engine.h"

UWorld& ULevel::GetWorld() const
{
	check(m_pEngine);
	return m_pEngine->GetWorld();
}

void ULevel::DestroyLevelActors()
{
	UWorld& World = GetWorld();
	while (!m_ActorIds.IsEmpty())
	{
		if (AActor* pActor = World.FindActorById(m_ActorIds.Last()))
		{
			// 월드가 액터를 파괴할 때 레벨의 ID도 함께 제거한다.
			World.DestroyActor(pActor);
		}
		else
		{
			m_ActorIds.RemoveAt(m_ActorIds.Num() - 1);
		}
	}
}
