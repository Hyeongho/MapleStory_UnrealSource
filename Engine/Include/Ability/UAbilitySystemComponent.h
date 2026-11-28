#pragma once
#include "EnginePCH.h"
#include "Object/UActorComponent.h"
#include "Ability/AbilityTypes.h"
#include "Ability/FGameplayTag.h"
#include "Ability/FGameplayTagContainer.h"
#include "Core/Containers/TArray.h"

class UAttributeSet;
class UGameplayEffect;
class UGameplayAbility;

class UAbilitySystemComponent : public UActorComponent
{
    DECLARE_CLASS(UAbilitySystemComponent, UActorComponent)
public:
    UAbilitySystemComponent();
    virtual ~UAbilitySystemComponent() override;

    void SetAttributeSet(UAttributeSet* pSet);
    UAttributeSet* GetAttributeSet() const;
    float GetAttributeCurrentValue(const FName& Name) const;
    float GetAttributeBaseValue(const FName& Name) const;
    // 기본값을 변경하고 활성 보정 효과를 반영한 현재값을 계산한다.
    bool SetAttributeBaseValue(const FName& Name, float Value);

    bool HasTag(const FGameplayTag& Tag) const;
    bool HasParentTag(const FGameplayTag& Tag) const;
    void AddLooseTag(const FGameplayTag& Tag);
    void RemoveLooseTag(const FGameplayTag& Tag);

    bool ApplyGameplayEffect(UGameplayEffect* pEffect);
    // 비용은 즉시 적용하는 0 이하의 Add 보정만 허용한다. 검사는 속성을 변경하지 않는다.
    bool CanApplyAttributeModifiers(const UGameplayEffect* pCostEffect) const;
    // 모든 비용을 지불할 수 있을 때만 기존 즉시 효과 경로로 한 번 적용한다.
    bool ApplyCostGameplayEffect(UGameplayEffect* pCostEffect);
    void RemoveEffectsWithTag(const FGameplayTag& Tag);
    void RemoveEffectsOfClass(UGameplayEffect* pEffect);

    int32 GrantAbility(UGameplayAbility* pAbility, int32 Level = 1);
    bool TryActivateAbility(int32 SpecIndex);
    bool TryActivateAbilityByTag(const FGameplayTag& AbilityTag);

    virtual void Tick(float DeltaTime) override;

private:
    friend class UGameplayAbility;

    bool CommitAbilityEffects(UGameplayAbility& Ability, UGameplayEffect* pCooldownEffect);
    bool MeetsTargetTagRequirements(const UGameplayEffect& Effect) const;
    bool CanApplyCooldownEffect(const UGameplayEffect& Effect) const;
    void AddActiveGameplayEffect(UGameplayEffect& Effect);

    UAttributeSet* m_pAttributeSet;
    TArray<FActiveGameplayEffect> m_ActiveEffects;
    TArray<const UGameplayEffect*> m_PendingCooldowns;
    TArray<FGameplayAbilitySpec> m_GrantedAbilities;
    int32 m_ActivatingSpecIndex = INDEX_NONE;
    FGameplayTagContainer m_ActiveTags;

    void ApplyModifiersToBase(const TArray<FGameplayEffectModifier>& Mods, int32 Stacks = 1);
    void RecalculateAttributes();
    void TickActiveEffects(float DeltaTime);
    bool TryStackEffect(UGameplayEffect* pEffect);
};
