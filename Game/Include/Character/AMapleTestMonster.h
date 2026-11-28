#pragma once

#include "Object/ACharacter.h"

class FResourceManager;
class UBoxCollision;

// Game에서 지정한 위치에 배치하는 테스트용 몬스터다.
class AMapleTestMonster : public ACharacter
{
	DECLARE_CLASS(AMapleTestMonster, ACharacter)

public:
	// 공용 대기 모션 에셋을 받아 이 몬스터의 재생 상태를 초기화한다.
	bool InitializeStandAnimation(FResourceManager& Resources, const char* pWzPath,
		const char* pStandNodePath, int32 FrameCount = 0);

	// 발 위치에 붙는 피격 박스와 초기 체력을 설정한다.
	bool InitializeCombat(float MaxHealth, const FVector2D& HurtboxHalfExtent);
	const UBoxCollision* GetHurtbox() const;
	float TakeDamage(float DamageAmount);
	float GetHealth() const;
	float GetMaxHealth() const;

private:
	UBoxCollision* m_pHurtbox = nullptr;
	float m_Health = 0.0f;
	float m_MaxHealth = 0.0f;
};
