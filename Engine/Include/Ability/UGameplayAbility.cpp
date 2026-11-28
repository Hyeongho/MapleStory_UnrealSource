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
    if (!CanActivate(pASC) || !CommitAbilityCost(pASC))
    {
        return false;
    }

    if (m_pCooldownEffect)
    {
        pASC->ApplyGameplayEffect(m_pCooldownEffect);
    }

    return true;
}

bool UGameplayAbility::ActivateAbility(UAbilitySystemComponent* ASC)
{
    if (!ASC || !CommitAbility(ASC))
    {
        return false;
    }

    OnActivateAbility(ASC);

    return true;
}

void UGameplayAbility::EndAbility(UAbilitySystemComponent* ASC)
{
    (void)ASC;
}

void UGameplayAbility::OnActivateAbility(UAbilitySystemComponent* ASC)
{
    (void)ASC;
}
