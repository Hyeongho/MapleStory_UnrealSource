#include "EnginePCH.h"
#include "Character/AMapleTestMonster.h"
#include "Physics/UBoxCollision.h"
#include "Resource/FResourceManager.h"

bool AMapleTestMonster::InitializeStandAnimation(FResourceManager& Resources, const char* pWzPath,
	const char* pStandNodePath, int32 FrameCount)
{
	const TSharedPtr<UFlipbook> Flipbook = Resources.LoadWzFlipbook(pWzPath, pStandNodePath, FrameCount);
	if (!Flipbook)
	{
		return false;
	}

	UFlipbookComponent* pFlipbookComponent = GetFlipbookComponent();
	pFlipbookComponent->SetFlipbook(Flipbook);
	const bool bLoop = Flipbook->GetNumFrames() > 1;
	pFlipbookComponent->SetLooping(bLoop);
	if (bLoop)
	{
		pFlipbookComponent->PlayFromStart();
	}
	else
	{
		pFlipbookComponent->Stop();
	}
	return true;
}

bool AMapleTestMonster::InitializeCombat(float MaxHealth, const FVector2D& HurtboxHalfExtent)
{
	if (m_pHurtbox || !_finite(MaxHealth) || MaxHealth <= 0.0f
		|| !_finite(HurtboxHalfExtent.m_X) || HurtboxHalfExtent.m_X <= 0.0f
		|| !_finite(HurtboxHalfExtent.m_Y) || HurtboxHalfExtent.m_Y <= 0.0f)
	{
		UE_LOG(LogCore, Warning, L"[TestMonster] invalid combat setup: actor=%u", GetActorId());
		return false;
	}

	m_MaxHealth = MaxHealth;
	m_Health = MaxHealth;
	m_pHurtbox = AddComponent<UBoxCollision>();
	m_pHurtbox->SetAttachParent(GetFlipbookComponent());
	m_pHurtbox->SetBoxExtent(HurtboxHalfExtent);
	m_pHurtbox->SetCenterOffset(FVector2D(0.0f, -HurtboxHalfExtent.m_Y));
	m_pHurtbox->SetCollisionObjectType(ECollisionChannel::Enemy);
	m_pHurtbox->SetCollisionMask(CollisionChannelMask(ECollisionChannel::PlayerAttack));
	return true;
}

const UBoxCollision* AMapleTestMonster::GetHurtbox() const
{
	return m_pHurtbox;
}

float AMapleTestMonster::TakeDamage(float DamageAmount)
{
	if (m_Health <= 0.0f || !_finite(DamageAmount) || DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	const float HealthBefore = m_Health;
	m_Health = FMath::Max(0.0f, m_Health - DamageAmount);
	if (m_Health == 0.0f)
	{
		m_pHurtbox->SetCollisionEnabled(false);
		GetFlipbookComponent()->Stop();
		GetFlipbookComponent()->SetTint(FLinearColor(0.5f, 0.5f, 0.5f, 1.0f));
	}
	return HealthBefore - m_Health;
}

float AMapleTestMonster::GetHealth() const
{
	return m_Health;
}

float AMapleTestMonster::GetMaxHealth() const
{
	return m_MaxHealth;
}
