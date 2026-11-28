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
		const uint32 ActorId = m_ActorIds.Last();
		m_ActorIds.RemoveAt(m_ActorIds.Num() - 1);
		World.DestroyActor(World.FindActorById(ActorId));
	}
}
