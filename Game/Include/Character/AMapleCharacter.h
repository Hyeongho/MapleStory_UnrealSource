#pragma once

#include "Object/ACharacter.h"
#include "Ability/UAttributeSet.h"

class UAbilitySystemComponent;
class UAnimNotify;
class UAudioComponent;
class USoundWave;
class UWorld;

class AMapleCharacter :
    public ACharacter
{
    DECLARE_CLASS(AMapleCharacter, ACharacter)

private:
	friend class UMapleBasicAttackNotify;

public:
    AMapleCharacter();
    virtual ~AMapleCharacter();

    virtual void Tick(float DeltaTime) override;
    virtual void EndPlay() override;

	// 아바타 준비와 물리 갱신 이후의 애니메이션 선택
	bool InitializeAvatar(FDXDevice& Device, const char* WzPath, const char* LoadoutSpec, const char* AttackActionName = "swingO1", int32 AttackHitFrameIndex = 1);
	void UpdateAnimation(UWorld& World);

	// 피해 적용. 실제 감소한 체력을 반환하며 무적·사망 상태에서는 0을 반환한다.
	virtual float TakeDamage(float DamageAmount, const AActor* pDamageCauser = nullptr);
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

public:
	void Attack();
	bool IsAttacking() const;

	// Game에서 준비한 효과음을 공격 시작에 연결한다. 빈 에셋이면 소리 없이 공격한다.
	void SetAttackSound(const TSharedPtr<USoundWave>& Sound);

protected:
	virtual bool CanAcceptMovementInput() const override;

	// 게임 캐릭터를 확장할 때 아바타 액션을 추가로 등록할 수 있다.
	bool RegisterAvatarState(FDXDevice& Device, const char* WzPath, const char* LoadoutSpec, FName StateName, const char* ActionName, bool bLoop = true, UAnimNotify* pNotify = nullptr, int32 NotifyFrameIndex = 0);

private:
	void QueueBasicAttackHit();
	void ApplyBasicAttackHit(UWorld& World);
	void ClearInvulnerability();
	void UpdateDamageFlash();

private:
	enum class EBasicAttackHitState : uint8
	{
		Waiting,
		Pending,
		Resolved
	};

	EBasicAttackHitState m_BasicAttackHitState = EBasicAttackHitState::Resolved;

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

