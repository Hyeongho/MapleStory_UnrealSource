#pragma once

#include "Object/ACharacter.h"

class FResourceManager;
class UBoxCollision;

class AMapleTestMonster :
    public ACharacter
{
	DECLARE_CLASS(AMapleTestMonster, ACharacter)

public:
	// 프레임 수가 0이면 단일 이미지 또는 0번부터 이어지는 대기 프레임을 자동으로 읽는다.
	bool InitializeStandAnimation(FResourceManager& Resources, const char* pWzPath, const char* pStandNodePath, int32 FrameCount = 0);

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

