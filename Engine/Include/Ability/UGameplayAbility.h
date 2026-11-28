#pragma once
#include "EnginePCH.h"
#include "Object/UObject.h"
#include "Ability/FGameplayTagContainer.h"

class UAbilitySystemComponent;
class UGameplayEffect;

class UGameplayAbility : public UObject
{
    DECLARE_CLASS(UGameplayAbility, UObject)
public:
    UGameplayAbility();
    virtual ~UGameplayAbility() override = default;

    UGameplayEffect* m_pCostEffect;
    UGameplayEffect* m_pCooldownEffect;

    FGameplayTagContainer m_AbilityTags;
    FGameplayTagContainer m_ActivationRequiredTags;
    FGameplayTagContainer m_ActivationBlockedTags;

    virtual bool CanActivate(UAbilitySystemComponent* ASC) const;
    // 비용 확인과 실제 지불을 구분한다. 실제 스킬 처리는 CommitAbility 성공 뒤에 시작한다.
    virtual bool CheckCost(UAbilitySystemComponent* pASC) const;
    // 쿨다운 적용 없이 비용만 지불할 때 사용한다.
    virtual bool CommitAbilityCost(UAbilitySystemComponent* pASC);
    virtual bool CommitAbility(UAbilitySystemComponent* pASC);
    virtual bool ActivateAbility(UAbilitySystemComponent* pASC) final;
    virtual void EndAbility(UAbilitySystemComponent* ASC);

protected:
    // 비용과 쿨다운이 모두 커밋된 뒤 실제 스킬 처리를 시작한다.
    virtual void OnActivateAbility(UAbilitySystemComponent* pASC);
};
