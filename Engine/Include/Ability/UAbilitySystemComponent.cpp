#include "EnginePCH.h"
#include "Ability/UAbilitySystemComponent.h"
#include "Ability/UAttributeSet.h"
#include "Ability/UGameplayEffect.h"
#include "Ability/UGameplayAbility.h"
#include "Core/Containers/TMap.h"
#include "Core/Math/FMath.h"

UAbilitySystemComponent::UAbilitySystemComponent() : m_pAttributeSet(nullptr)
{
}

UAbilitySystemComponent::~UAbilitySystemComponent() = default;

// ---------------------------------------------------------------------------
// 속성
// ---------------------------------------------------------------------------

void UAbilitySystemComponent::SetAttributeSet(UAttributeSet* pSet)
{
    m_pAttributeSet = pSet;
}

UAttributeSet* UAbilitySystemComponent::GetAttributeSet() const
{
    return m_pAttributeSet;
}

float UAbilitySystemComponent::GetAttributeCurrentValue(const FName& Name) const
{
    if (!m_pAttributeSet)
    {
        return 0.f;
    }
    return m_pAttributeSet->GetCurrentValue(Name);
}

float UAbilitySystemComponent::GetAttributeBaseValue(const FName& Name) const
{
    if (!m_pAttributeSet)
    {
        return 0.f;
    }
    return m_pAttributeSet->GetBaseValue(Name);
}

bool UAbilitySystemComponent::SetAttributeBaseValue(const FName& Name, float Value)
{
    if (!m_pAttributeSet || !_finite(Value))
    {
        return false;
    }

    FGameplayAttribute* pAttribute = m_pAttributeSet->GetAttribute(Name);
    if (!pAttribute)
    {
        return false;
    }

    pAttribute->SetBaseValue(Value);
    RecalculateAttributes();
    return true;
}

// ---------------------------------------------------------------------------
// 태그
// ---------------------------------------------------------------------------

bool UAbilitySystemComponent::HasTag(const FGameplayTag& Tag) const
{
    return m_ActiveTags.HasTag(Tag);
}

bool UAbilitySystemComponent::HasParentTag(const FGameplayTag& Tag) const
{
    return m_ActiveTags.HasParentTag(Tag);
}

void UAbilitySystemComponent::AddLooseTag(const FGameplayTag& Tag)
{
    m_ActiveTags.AddTag(Tag);
}

void UAbilitySystemComponent::RemoveLooseTag(const FGameplayTag& Tag)
{
    m_ActiveTags.RemoveTag(Tag);
}

// ---------------------------------------------------------------------------
// 효과 적용
// ---------------------------------------------------------------------------

bool UAbilitySystemComponent::ApplyGameplayEffect(UGameplayEffect* pEffect)
{
    if (!pEffect || m_PendingCooldowns.Contains(pEffect))
    {
        return false;
    }

    if (pEffect->m_DurationType == EGameplayEffectDurationType::Instant)
    {
        ApplyModifiersToBase(pEffect->m_Modifiers, 1);
        // 기본값이 바뀌어도 활성 보정 효과가 현재값에 계속 반영되도록 재계산한다.
        RecalculateAttributes();
        return true;
    }

    if (TryStackEffect(pEffect))
    {
        RecalculateAttributes();
        return true;
    }

    AddActiveGameplayEffect(*pEffect);
    return true;
}

void UAbilitySystemComponent::AddActiveGameplayEffect(UGameplayEffect& Effect)
{
    FActiveGameplayEffect Active;
    Active.m_pSpec = &Effect;
    Active.m_Duration = Effect.m_Duration;
    Active.m_PeriodTimer = Effect.m_Period;
    m_ActiveEffects.Add(Active);

    for (const FGameplayTag& Tag : Effect.m_GrantedTags.GetTags())
    {
        m_ActiveTags.AddTag(Tag);
    }
    RecalculateAttributes();
}

bool UAbilitySystemComponent::MeetsTargetTagRequirements(const UGameplayEffect& Effect) const
{
    return m_ActiveTags.HasAllTags(Effect.m_RequiredTargetTags)
        && !m_ActiveTags.HasAnyTag(Effect.m_BlockedTargetTags);
}

bool UAbilitySystemComponent::CanApplyAttributeModifiers(const UGameplayEffect* pCostEffect) const
{
    if (!pCostEffect || pCostEffect->m_DurationType != EGameplayEffectDurationType::Instant
        || pCostEffect->m_Period != 0.0f || !MeetsTargetTagRequirements(*pCostEffect))
    {
        return false;
    }

    // 같은 속성의 비용을 합산하고, 여러 속성 중 하나라도 부족하면 전부 거부한다.
    TMap<FName, FGameplayAttribute> PendingAttributes;
    for (const FGameplayEffectModifier& Modifier : pCostEffect->m_Modifiers)
    {
        if (!m_pAttributeSet || Modifier.m_Operation != EGameplayModifierOperation::Add
            || !_finite(Modifier.m_Magnitude) || Modifier.m_Magnitude > 0.0f)
        {
            return false;
        }

        FGameplayAttribute* pPending = PendingAttributes.Find(Modifier.m_AttributeName);
        if (!pPending)
        {
            const FGameplayAttribute* pAttribute = m_pAttributeSet->GetAttribute(Modifier.m_AttributeName);
            if (!pAttribute || !_finite(pAttribute->m_BaseValue) || !_finite(pAttribute->m_CurrentValue)
                || !_finite(pAttribute->m_MinValue) || !_finite(pAttribute->m_MaxValue)
                || pAttribute->m_MinValue > pAttribute->m_MaxValue)
            {
                return false;
            }
            PendingAttributes.Add(Modifier.m_AttributeName, *pAttribute);
            pPending = PendingAttributes.Find(Modifier.m_AttributeName);
        }

        const float BaseAfterCost = pPending->m_BaseValue + Modifier.m_Magnitude;
        const float CurrentAfterCost = pPending->m_CurrentValue + Modifier.m_Magnitude;
        // 실제 적용은 Base를 변경한다. Base 부족분이 Clamp로 사라지는 부분 지불도 막는다.
        if (!_finite(BaseAfterCost) || !_finite(CurrentAfterCost)
            || BaseAfterCost < pPending->m_MinValue || BaseAfterCost > pPending->m_MaxValue
            || CurrentAfterCost < pPending->m_MinValue || CurrentAfterCost > pPending->m_MaxValue)
        {
            return false;
        }
        pPending->m_BaseValue = BaseAfterCost;
        pPending->m_CurrentValue = CurrentAfterCost;
    }
    return true;
}

bool UAbilitySystemComponent::ApplyCostGameplayEffect(UGameplayEffect* pCostEffect)
{
    if (!CanApplyAttributeModifiers(pCostEffect))
    {
        return false;
    }
    return ApplyGameplayEffect(pCostEffect);
}

bool UAbilitySystemComponent::CanApplyCooldownEffect(const UGameplayEffect& Effect) const
{
    if (Effect.m_DurationType != EGameplayEffectDurationType::Duration
        || !_finite(Effect.m_Duration) || Effect.m_Duration <= 0.0f
        || !_finite(Effect.m_Period) || Effect.m_Period < 0.0f
        || !MeetsTargetTagRequirements(Effect))
    {
        return false;
    }

    for (const FActiveGameplayEffect& Active : m_ActiveEffects)
    {
        if (Active.m_pSpec == &Effect)
        {
            return false;
        }
    }
    return true;
}

bool UAbilitySystemComponent::CommitAbilityEffects(UGameplayAbility& Ability, UGameplayEffect* pCooldownEffect)
{
    if (!pCooldownEffect)
    {
        return Ability.CommitAbilityCost(this);
    }
    if (!CanApplyCooldownEffect(*pCooldownEffect) || m_PendingCooldowns.Contains(pCooldownEffect))
    {
        return false;
    }

    // 쿨다운 등록을 먼저 확보하고, 비용 훅에는 적용 전의 속성과 태그를 제공한다.
    m_PendingCooldowns.Add(pCooldownEffect);
    const bool bPaid = Ability.CommitAbilityCost(this);
    m_PendingCooldowns.Remove(pCooldownEffect);
    if (bPaid)
    {
        AddActiveGameplayEffect(*pCooldownEffect);
    }
    return bPaid;
}

bool UAbilitySystemComponent::TryStackEffect(UGameplayEffect* pEffect)
{
    if (pEffect->m_MaxStacks <= 1)
    {
        return false;
    }

    for (int32 i = 0; i < m_ActiveEffects.Num(); i++)
    {
        if (m_ActiveEffects[i].m_pSpec == pEffect)
        {
            if (m_ActiveEffects[i].m_StackCount < pEffect->m_MaxStacks)
            {
                m_ActiveEffects[i].m_StackCount++;
                m_ActiveEffects[i].m_Duration = pEffect->m_Duration;
            }
            return true;
        }
    }
    return false;
}

void UAbilitySystemComponent::RemoveEffectsWithTag(const FGameplayTag& Tag)
{
    for (int32 i = m_ActiveEffects.Num() - 1; i >= 0; i--)
    {
        UGameplayEffect* pSpec = m_ActiveEffects[i].m_pSpec;
        if (pSpec && pSpec->m_GrantedTags.HasTag(Tag))
        {
            const TArray<FGameplayTag>& GrantedTags = pSpec->m_GrantedTags.GetTags();
            for (int32 t = 0; t < GrantedTags.Num(); t++)
            {
                m_ActiveTags.RemoveTag(GrantedTags[t]);
            }

            m_ActiveEffects.RemoveAtSwap(i);
        }
    }
    RecalculateAttributes();
}

void UAbilitySystemComponent::RemoveEffectsOfClass(UGameplayEffect* pEffect)
{
    for (int32 i = m_ActiveEffects.Num() - 1; i >= 0; i--)
    {
        if (m_ActiveEffects[i].m_pSpec == pEffect)
        {
            const TArray<FGameplayTag>& GrantedTags = pEffect->m_GrantedTags.GetTags();

            for (int32 t = 0; t < GrantedTags.Num(); t++)
            {
                m_ActiveTags.RemoveTag(GrantedTags[t]);
            }

            m_ActiveEffects.RemoveAtSwap(i);
        }
    }

    RecalculateAttributes();
}

// ---------------------------------------------------------------------------
// 스킬
// ---------------------------------------------------------------------------

int32 UAbilitySystemComponent::GrantAbility(UGameplayAbility* pAbility, int32 Level)
{
    FGameplayAbilitySpec Spec;
    Spec.m_pAbility = pAbility;
    Spec.m_Level = Level;
    Spec.m_bIsActive = false;
    m_GrantedAbilities.Add(Spec);
    return m_GrantedAbilities.Num() - 1;
}

bool UAbilitySystemComponent::TryActivateAbility(int32 SpecIndex)
{
    if (SpecIndex < 0 || SpecIndex >= m_GrantedAbilities.Num())
    {
        return false;
    }

    UGameplayAbility* pAbility = m_GrantedAbilities[SpecIndex].m_pAbility;
    if (!pAbility)
    {
        return false;
    }

    // 중첩 활성화가 끝나면 바깥쪽 호출의 스펙으로 돌아간다.
    struct FScopedActivationSpec
    {
        int32& Index;
        int32 PreviousIndex;
        ~FScopedActivationSpec() { Index = PreviousIndex; }
    };
    const FScopedActivationSpec Scope{ m_ActivatingSpecIndex, m_ActivatingSpecIndex };
    m_ActivatingSpecIndex = SpecIndex;
    return pAbility->ActivateAbility(this);
}

bool UAbilitySystemComponent::TryActivateAbilityByTag(const FGameplayTag& AbilityTag)
{
    for (int32 i = 0; i < m_GrantedAbilities.Num(); ++i)
    {
        FGameplayAbilitySpec& Spec = m_GrantedAbilities[i];
        if (Spec.m_pAbility && Spec.m_pAbility->m_AbilityTags.HasTag(AbilityTag))
        {
            return TryActivateAbility(i);
        }
    }
    return false;
}

// ---------------------------------------------------------------------------
// Tick
// ---------------------------------------------------------------------------

void UAbilitySystemComponent::Tick(float DeltaTime)
{
    TickActiveEffects(DeltaTime);
}

void UAbilitySystemComponent::TickActiveEffects(float DeltaTime)
{
    bool bNeedRecalc = false;

    for (int32 i = m_ActiveEffects.Num() - 1; i >= 0; i--)
    {
        FActiveGameplayEffect& Active = m_ActiveEffects[i];
        UGameplayEffect* pSpec = Active.m_pSpec;
        if (!pSpec)
        {
            m_ActiveEffects.RemoveAtSwap(i);
            bNeedRecalc = true;
            continue;
        }

        if (pSpec->m_DurationType == EGameplayEffectDurationType::Infinite)
        {
            if (pSpec->m_Period > 0.f)
            {
                Active.m_PeriodTimer -= DeltaTime;

                while (Active.m_PeriodTimer <= 0.f)
                {
                    ApplyModifiersToBase(pSpec->m_Modifiers, Active.m_StackCount);
                    Active.m_PeriodTimer += pSpec->m_Period;
                    bNeedRecalc = true;
                }
            }

            continue;
        }

        Active.m_Duration -= DeltaTime;

        if (pSpec->m_Period > 0.f)
        {
            Active.m_PeriodTimer -= DeltaTime;
            while (Active.m_PeriodTimer <= 0.f)
            {
                ApplyModifiersToBase(pSpec->m_Modifiers, Active.m_StackCount);
                Active.m_PeriodTimer += pSpec->m_Period;
                bNeedRecalc = true;
            }
        }

        if (Active.m_Duration <= 0.f)
        {
            const TArray<FGameplayTag>& GrantedTags = pSpec->m_GrantedTags.GetTags();

            for (int32 t = 0; t < GrantedTags.Num(); t++)
            {
                m_ActiveTags.RemoveTag(GrantedTags[t]);
            }

            m_ActiveEffects.RemoveAtSwap(i);
            bNeedRecalc = true;
        }
    }

    if (bNeedRecalc)
    {
        RecalculateAttributes();
    }
}

// ---------------------------------------------------------------------------
// 속성 재계산
// RecalculateAttributes: 비Period Duration/Infinite 효과만 다시 적용.
//   1. 관련 속성 CurrentValue = BaseValue 초기화
//   2. Add 적용 → Multiply 적용 → Override 적용
// ---------------------------------------------------------------------------

void UAbilitySystemComponent::RecalculateAttributes()
{
    if (!m_pAttributeSet)
    {
        return;
    }

    m_pAttributeSet->ResetCurrentValues();

    for (int32 pass = 0; pass < 3; ++pass)
    {
        EGameplayModifierOperation OpFilter;

        if (pass == 0) 
        { 
            OpFilter = EGameplayModifierOperation::Add; 
        }

        else if (pass == 1) 
        { 
            OpFilter = EGameplayModifierOperation::Multiply; 
        }

        else 
        { 
            OpFilter = EGameplayModifierOperation::Override; 
        }

        for (int32 i = 0; i < m_ActiveEffects.Num(); i++)
        {
            const FActiveGameplayEffect& Active = m_ActiveEffects[i];
            UGameplayEffect* pSpec = Active.m_pSpec;
            if (!pSpec || pSpec->m_Period > 0.f)
            {
                continue;
            }

            const TArray<FGameplayEffectModifier>& Mods = pSpec->m_Modifiers;
            for (int32 m = 0; m < Mods.Num(); m++)
            {
                const FGameplayEffectModifier& Mod = Mods[m];
                if (Mod.m_Operation != OpFilter)
                {
                    continue;
                }

                FGameplayAttribute* Attr = m_pAttributeSet->GetAttribute(Mod.m_AttributeName);
                if (!Attr)
                {
                    continue;
                }

                float Val = Attr->GetCurrentValue();
                float Mag = Mod.m_Magnitude * Active.m_StackCount;

                if (OpFilter == EGameplayModifierOperation::Add)
                {
                    Val += Mag;
                }

                else if (OpFilter == EGameplayModifierOperation::Multiply)
                {
                    Val += Val * Mag;
                }

                else
                {
                    Val = Mod.m_Magnitude;
                }

                Attr->SetCurrentValue(Val);
            }
        }
    }
}

void UAbilitySystemComponent::ApplyModifiersToBase(const TArray<FGameplayEffectModifier>& Mods, int32 Stacks)
{
    if (!m_pAttributeSet)
    {
        return;
    }

    for (int32 i = 0; i < Mods.Num(); i++)
    {
        const FGameplayEffectModifier& Mod = Mods[i];
        FGameplayAttribute* Attr = m_pAttributeSet->GetAttribute(Mod.m_AttributeName);
        if (!Attr)
        {
            continue;
        }

        float Mag = Mod.m_Magnitude * Stacks;

        if (Mod.m_Operation == EGameplayModifierOperation::Add)
        {
            Attr->SetBaseValue(Attr->GetBaseValue() + Mag);
        }

        else if (Mod.m_Operation == EGameplayModifierOperation::Multiply)
        {
            float Base = Attr->GetBaseValue();

            Attr->SetBaseValue(Base + Base * Mag);
        }

        else
        {
            Attr->SetBaseValue(Mod.m_Magnitude);
        }
        // 현재값은 즉시 효과 적용 후 또는 주기 효과의 Tick 종료 시 일괄 재계산한다.
    }
}
