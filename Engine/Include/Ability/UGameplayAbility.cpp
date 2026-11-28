#include "EnginePCH.h"
#include "Ability/UGameplayAbility.h"
#include "Ability/UAbilitySystemComponent.h"

UGameplayAbility::UGameplayAbility() : m_pCostEffect(nullptr) , m_pCooldownEffect(nullptr)
{
}

bool UGameplayAbility::CanActivate(UAbilitySystemComponent* ASC) const
{
    if (!ASC)
    {
        return false;
    }

    if (!m_ActivationBlockedTags.IsEmpty())
    {
        const TArray<FGameplayTag>& BlockedTags = m_ActivationBlockedTags.GetTags();

        for (int32 i = 0; i < BlockedTags.Num(); i++)
        {
            if (ASC->HasTag(BlockedTags[i]))
            {
                return false;
            }
        }
    }

    if (!m_ActivationRequiredTags.IsEmpty())
    {
        const TArray<FGameplayTag>& RequiredTags = m_ActivationRequiredTags.GetTags();
        for (int32 i = 0; i < RequiredTags.Num(); i++)
        {
            if (!ASC->HasTag(RequiredTags[i]))
            {
                return false;
            }
        }
    }

    return CheckCost(ASC);
}

bool UGameplayAbility::CheckCost(UAbilitySystemComponent* pASC) const
{
    return pASC && (!m_pCostEffect || pASC->CanApplyAttributeModifiers(m_pCostEffect));
}

bool UGameplayAbility::CommitAbilityCost(UAbilitySystemComponent* pASC)
{
    if (!pASC || !CheckCost(pASC))
    {
        return false;
    }
    return !m_pCostEffect || pASC->ApplyCostGameplayEffect(m_pCostEffect);
}

bool UGameplayAbility::CommitAbility(UAbilitySystemComponent* pASC)
{
    return pASC && CanActivate(pASC) && pASC->CommitAbilityEffects(*this, m_pCooldownEffect);
}

bool UGameplayAbility::ActivateAbility(UAbilitySystemComponent* pASC)
{
    return ActivateAbility(pASC, INDEX_NONE);
}

bool UGameplayAbility::ActivateAbility(UAbilitySystemComponent* pASC, int32 SpecIndex)
{
    if (!pASC || !CanActivate(pASC) || !CommitAbility(pASC))
    {
        return false;
    }

    if (SpecIndex != INDEX_NONE)
    {
        if (SpecIndex < 0 || SpecIndex >= pASC->m_GrantedAbilities.Num()
            || pASC->m_GrantedAbilities[SpecIndex].m_pAbility != this)
        {
            return false;
        }
        pASC->m_GrantedAbilities[SpecIndex].m_bIsActive = true;
    }

    OnActivateAbility(pASC);
    return true;
}

void UGameplayAbility::OnActivateAbility(UAbilitySystemComponent* pASC)
{
    (void)pASC;
}

void UGameplayAbility::EndAbility(UAbilitySystemComponent* ASC)
{
    if (ASC)
    {
        for (FGameplayAbilitySpec& Spec : ASC->m_GrantedAbilities)
        {
            if (Spec.m_pAbility == this)
            {
                Spec.m_bIsActive = false;
            }
        }
    }
}
