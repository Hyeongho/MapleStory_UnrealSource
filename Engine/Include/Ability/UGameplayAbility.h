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
    virtual bool CommitAbilityCost(UAbilitySystemComponent* pASC);
    virtual bool CommitAbility(UAbilitySystemComponent* pASC);

    virtual void ActivateAbility(UAbilitySystemComponent* ASC);
    virtual void EndAbility(UAbilitySystemComponent* ASC);
};
