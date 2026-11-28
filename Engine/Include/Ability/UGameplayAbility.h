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
    // 비용 지불에 실패하면 자원을 변경하지 않고 false를 반환한다.
    virtual bool CommitAbilityCost(UAbilitySystemComponent* pASC);
    virtual bool CommitAbility(UAbilitySystemComponent* pASC);
    virtual bool ActivateAbility(UAbilitySystemComponent* pASC) final;
    virtual void EndAbility(UAbilitySystemComponent* ASC);

protected:
    // 비용과 쿨다운이 모두 커밋된 뒤 실제 스킬 처리를 시작한다.
    virtual void OnActivateAbility(UAbilitySystemComponent* pASC);

private:
    friend class UAbilitySystemComponent;
    bool ActivateAbility(UAbilitySystemComponent* pASC, int32 SpecIndex);
};
