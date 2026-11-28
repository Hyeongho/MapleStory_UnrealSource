#pragma once

#include "Object/ACharacter.h"
#include "Ability/UAttributeSet.h"
#include "Core/Math/FLinearColor.h"

class UAbilitySystemComponent;
class UAnimNotify;
class UAudioComponent;
class USoundWave;
class UWorld;

// MapleStory 전용 체력·피격 규칙과 아바타 애니메이션을 관리한다.
class AMapleCharacter : public ACharacter
{
	DECLARE_CLASS(AMapleCharacter, ACharacter)

public:
	// 생성 / 소멸
	AMapleCharacter();
	virtual ~AMapleCharacter() override;

	// 수명 / 피격 상태 갱신
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay() override;

	// 아바타 준비와 물리 갱신 이후의 애니메이션 선택
	// 공격 액션과 타격 프레임 번호(0부터 시작)는 Game에서 지정한다.
	bool InitializeAvatar(FDXDevice& Device, const char* WzPath, const char* LoadoutSpec,
		const char* AttackActionName = "swingO1", int32 AttackHitFrameIndex = 1);
	void UpdateAnimation(UWorld& World);

	// 공격 모션은 한 번만 재생한다. 사망·공격 중·매달린 상태에서는 시작하지 않는다.
	bool Attack();
	bool IsAttacking() const;

	// Game에서 준비한 효과음을 공격 시작에 연결한다. 빈 에셋이면 소리 없이 공격한다.
	void SetAttackSound(const TSharedPtr<USoundWave>& Sound);

	// 피해 적용. 실제 감소한 체력을 반환하며 무적·사망 상태에서는 0을 반환한다.
	// 기본 Health에 피해를 적용한 뒤 활성 보정 효과로 현재 체력을 계산한다.
	virtual float TakeDamage(float DamageAmount, const AActor* pDamageCauser = nullptr);
	// 기본 체력을 최대값으로 초기화한다. 활성 체력 보정 효과는 유지한다.
	void ResetHealth();
	float GetHealth() const;
	float GetMaxHealth() const;
	bool IsDead() const;
	UAbilitySystemComponent* GetAbilitySystemComponent() const;

	// 최대 체력을 줄이면 현재 체력도 상한 안으로 보정한다.
	void SetMaxHealth(float MaxHealth);

	// 마나는 기존 비용 효과와 같은 MP 속성을 사용한다. 비용은 전액 지불할 수 있을 때만 소모한다.
	float GetMana() const;
	float GetMaxMana() const;
	void SetMaxMana(float MaxMana);
	bool ConsumeMana(float Amount);
	float RestoreMana(float Amount);
	void ResetMana();

	// 다음 피격부터 적용한다. 0이면 피격 후 무적 시간을 사용하지 않는다.
	void SetInvulnerabilityDuration(float Duration);
	void SetDamageBlinkInterval(float Interval);
	bool IsInvulnerable() const;
	float GetInvulnerabilityTimeRemaining() const;

protected:
	virtual bool CanAcceptMovementInput() const override;

	// 게임 캐릭터를 확장할 때 아바타 액션을 추가로 등록할 수 있다.
	bool RegisterAvatarState(FDXDevice& Device, const char* WzPath, const char* LoadoutSpec,
		FName StateName, const char* ActionName, bool bLoop = true,
		UAnimNotify* pNotify = nullptr, int32 NotifyFrameIndex = 0);

private:
	friend class UMapleBasicAttackNotify;
	void QueueBasicAttackHit();
	void ApplyBasicAttackHit(UWorld& World);
	void ClearInvulnerability();
	void UpdateDamageFlash();

	enum class EBasicAttackHitState : uint8
	{
		Waiting,
		Pending,
		Resolved
	};
	EBasicAttackHitState m_BasicAttackHitState = EBasicAttackHitState::Resolved;
	UAudioComponent* m_pAttackAudio = nullptr; // 액터가 소유하는 컴포넌트.

	// 속성은 이 캐릭터가 소유하며 Ability System은 비소유 참조로 연결한다.
	UAttributeSet m_Attributes;
	float m_MaxHealth = 100.0f;
	float m_MaxMana = 100.0f;
	float m_InvulnerabilityDuration = 1.0f;
	double m_InvulnerabilityRemaining = 0.0;
	float m_DamageBlinkInterval = 0.1f;
	double m_DamageFlashTime = 0.0;
	FLinearColor m_TintBeforeDamage = FLinearColor::White;
	bool m_bAttacking = false;
};
