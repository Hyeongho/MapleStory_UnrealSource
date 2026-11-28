#include "EnginePCH.h"
#include "Physics/UClimbableComponent.h"

UClimbableComponent::UClimbableComponent()
{
#ifdef _DEBUG
	// 같은 액터에 있는 영역도 배치 번호와 무관하게 각각 식별한다.
	static uint32 NextDebugOverlapId = 1;
	m_DebugOverlapId = NextDebugOverlapId++;
#endif
	SetBoxExtent(FVector2D(6.0f, 32.0f));
	SetCollisionObjectType(ECollisionChannel::Trigger);
	SetCollisionMask(CollisionChannelMask(ECollisionChannel::Player));
}

UClimbableComponent::~UClimbableComponent() = default;

void UClimbableComponent::SetClimbableType(EClimbableType Type)
{
	m_Type = Type;
}

EClimbableType UClimbableComponent::GetClimbableType() const
{
	return m_Type;
}

void UClimbableComponent::SetClimbableId(int32 Id)
{
	m_ClimbableId = Id;
}

int32 UClimbableComponent::GetClimbableId() const
{
	return m_ClimbableId;
}

void UClimbableComponent::SetCanExitAtTop(bool bCanExit)
{
	m_bCanExitAtTop = bCanExit;
}

bool UClimbableComponent::CanExitAtTop() const
{
	return m_bCanExitAtTop;
}

#ifdef _DEBUG
uint32 UClimbableComponent::GetDebugOverlapId() const
{
	return m_DebugOverlapId;
}
#endif
