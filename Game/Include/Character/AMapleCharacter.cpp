#include "EnginePCH.h"
#include "AMapleCharacter.h"
#include "AMapleTestMonster.h"

#include "Ability/UAbilitySystemComponent.h"
#include "Ability/UGameplayEffect.h"

#include "Animation/UAnimNotify.h"
#include "Animation/UAnimStateMachine.h"

#include "Physics/UBoxCollision.h"
#include "Physics/URigidbody.h"

#include "Audio/UAudioComponent.h"

#include "World/UWorld.h"

class UMapleBasicAttackNotify final : public UAnimNotify
{
    DECLARE_CLASS(UMapleBasicAttackNotify, UAnimNotify)

public:
    virtual void Notify(AActor* pOwner) override
    {
        if (AMapleCharacter* pCharacter = Cast<AMapleCharacter>(pOwner))
        {
            pCharacter->QueueBasicAttackHit();
        }
    }
};

AMapleCharacter::AMapleCharacter()
{
    m_Attributes.InitAttribute(FName(L"Health"), m_MaxHealth, 0.0f, m_MaxHealth);
    m_Attributes.InitAttribute(FName(L"MP"), m_MaxMana, 0.0f, m_MaxMana);

    AddComponent<UAbilitySystemComponent>()->SetAttributeSet(&m_Attributes);
    AddComponent<UAnimStateMachine>();
}

AMapleCharacter::~AMapleCharacter()
{
    ClearInvulnerability();
    // 멤버 속성이 먼저 소멸하므로 기반 액터가 컴포넌트를 정리하기 전에 분리한다.
    if (UAbilitySystemComponent* pAbilitySystem = GetAbilitySystemComponent())
    {
        pAbilitySystem->SetAttributeSet(nullptr);
    }
}

void AMapleCharacter::Tick(float DeltaTime)
{
    if (IsInvulnerable() && _finite(DeltaTime) && DeltaTime > 0.0f)
    {
        if (DeltaTime >= m_InvulnerabilityRemaining)
        {
            ClearInvulnerability();
            UE_LOG(LogCore, Log, L"[Damage] invulnerability ended: actor=%u", GetActorId());
        }

        else
        {
            m_InvulnerabilityRemaining -= DeltaTime;
            m_DamageFlashTime = fmod(m_DamageFlashTime + (double)DeltaTime, 2.0 * m_DamageBlinkInterval);
            UpdateDamageFlash();
        }
    }

    Super::Tick(DeltaTime);
}

void AMapleCharacter::EndPlay()
{
    ClearInvulnerability();
    Super::EndPlay();
}

bool AMapleCharacter::InitializeAvatar(FDXDevice& Device, const char* WzPath, const char* LoadoutSpec, const char* AttackActionName, int32 AttackHitFrameIndex)
{
    m_bAttacking = false;

    LoadAvatar(Device, WzPath, LoadoutSpec, "stand1", 0);

    const bool bHasMove = RegisterAvatarState(Device, WzPath, LoadoutSpec, FName(L"Move"), "walk1");
    const bool bHasIdle = RegisterAvatarState(Device, WzPath, LoadoutSpec, FName(L"Idle"), "stand1");

    RegisterAvatarState(Device, WzPath, LoadoutSpec, FName(L"Jump"), "jump");
    RegisterAvatarState(Device, WzPath, LoadoutSpec, FName(L"Ladder"), "ladder");
    RegisterAvatarState(Device, WzPath, LoadoutSpec, FName(L"Rope"), "rope");

    // 프레임은 알림을 비소유 참조하므로 상태 없는 알림 하나를 공유한다.
    static UMapleBasicAttackNotify AttackHitNotify;

    RegisterAvatarState(Device, WzPath, LoadoutSpec, FName(L"Attack"), AttackActionName, false, &AttackHitNotify, AttackHitFrameIndex);

    if (bHasIdle || bHasMove)
    {
        GetComponent<UAnimStateMachine>()->SetState(FName(bHasIdle ? L"Idle" : L"Move"));
    }

    return GetFlipbookComponent()->HasTexture();
}

void AMapleCharacter::UpdateAnimation(UWorld& World)
{
    UAnimStateMachine* pStateMachine = GetComponent<UAnimStateMachine>();
    UFlipbookComponent* pFlipbook = GetFlipbookComponent();

    const URigidbody* pBody = GetComponent<URigidbody>();

    if (!pStateMachine || !pFlipbook)
    {
        m_bAttacking = false;
        return;
    }

    if (m_bAttacking)
    {
        // 공격 완료 전에는 Idle/Move/Jump 선택과 Play 호출로 재생을 덮어쓰지 않는다.
        // 매달림·사망 또는 외부 상태 변경은 공격을 중단하고 현재 이동 상태로 복귀한다.
        const bool bAttackActive = !IsDead() && (!pBody || !pBody->IsClimbing()) && pStateMachine->GetCurrentState() == FName(L"Attack");

        // 프레임을 넘긴 알림을 물리 갱신 뒤 소비한다. 같은 Tick에서 모션이 끝나도 판정한다.
        if (bAttackActive && m_BasicAttackHitState == EBasicAttackHitState::Pending)
        {
            m_BasicAttackHitState = EBasicAttackHitState::Resolved;
            ApplyBasicAttackHit(World);
        }

        if (bAttackActive && pFlipbook->IsPlaying())
        {
            return;
        }

        m_bAttacking = false;
        m_BasicAttackHitState = EBasicAttackHitState::Resolved;
    }

    FName StateName(L"Idle");

    if (pBody && pBody->IsClimbing())
    {
        StateName = pBody->GetClimbableType() == EClimbableType::Ladder ? FName(L"Ladder") : FName(L"Rope");
    }

    else if (pBody && !pBody->IsGrounded())
    {
        StateName = FName(L"Jump");
    }

    else if (FMath::Abs(GetLastMovementInputVector().m_X) > FMath::KINDA_SMALL_NUMBER)
    {
        StateName = FName(L"Move");
    }

    if (!pStateMachine->HasState(StateName))
    {
        StateName = pStateMachine->HasState(FName(L"Idle")) ? FName(L"Idle") : FName(L"Move");
    }

    if (pStateMachine->HasState(StateName))
    {
        pStateMachine->SetState(StateName);

        if (pBody && pBody->IsClimbing() && FMath::Abs(pBody->GetVelocity().m_Y) <= FMath::KINDA_SMALL_NUMBER)
        {
            pFlipbook->Stop();
        }

        else
        {
            pFlipbook->Play();
        }
    }
}

float AMapleCharacter::TakeDamage(float DamageAmount, const AActor* pDamageCauser)
{
    if (!_finite(DamageAmount) || DamageAmount <= 0.0f || IsDead())
    {
        return 0.0f;
    }

    if (IsInvulnerable())
    {
        UE_LOG(LogCore, Log, L"[Damage] ignored: actor=%u hp=%.0f/%.0f remaining=%.2fs", GetActorId(), GetHealth(), m_MaxHealth, m_InvulnerabilityRemaining);

        return 0.0f;
    }

    UAbilitySystemComponent* pAbilitySystem = GetAbilitySystemComponent();

    if (!pAbilitySystem)
    {
        return 0.0f;
    }

    const float HealthBefore = GetHealth();
    UGameplayEffect Damage;

    Damage.AddModifier(FName(L"Health"), EGameplayModifierOperation::Add, -DamageAmount);

    pAbilitySystem->ApplyGameplayEffect(&Damage); // 즉시 효과는 활성 효과 목록에 보관되지 않는다.

    const float AppliedDamage = FMath::Max(0.0f, HealthBefore - GetHealth());

    if (AppliedDamage > 0.0f && !IsDead() && m_InvulnerabilityDuration > 0.0f)
    {
        m_TintBeforeDamage = GetFlipbookComponent()->GetTint();

        m_InvulnerabilityRemaining = m_InvulnerabilityDuration;
        m_DamageFlashTime = 0.0;

        UpdateDamageFlash();
    }

    UE_LOG(LogCore, Log, L"[Damage] applied: actor=%u causer=%u damage=%.0f hp=%.0f/%.0f invulnerable=%.2fs", GetActorId(), pDamageCauser ? pDamageCauser->GetActorId() : 0, AppliedDamage, GetHealth(), m_MaxHealth, m_InvulnerabilityRemaining);

    return AppliedDamage;
}

void AMapleCharacter::ResetHealth()
{
    ClearInvulnerability();

    if (UAbilitySystemComponent* pAbilitySystem = GetAbilitySystemComponent())
    {
        pAbilitySystem->SetAttributeBaseValue(FName(L"Health"), m_MaxHealth);
    }

    else
    {
        FGameplayAttribute* pHealth = m_Attributes.GetAttribute(FName(L"Health"));

        pHealth->SetBaseValue(m_MaxHealth);
        pHealth->SetCurrentValue(m_MaxHealth);
    }

    UE_LOG(LogCore, Log, L"[Damage] health reset: actor=%u hp=%.0f/%.0f", GetActorId(), GetHealth(), m_MaxHealth);
}

float AMapleCharacter::GetHealth() const
{
    return m_Attributes.GetCurrentValue(FName(L"Health"));
}

float AMapleCharacter::GetMaxHealth() const
{
    return m_MaxHealth;
}

bool AMapleCharacter::IsDead() const
{
    return GetHealth() <= 0.0f;
}

UAbilitySystemComponent* AMapleCharacter::GetAbilitySystemComponent() const
{
    return GetComponent<UAbilitySystemComponent>();
}

void AMapleCharacter::SetMaxHealth(float MaxHealth)
{
    if (!_finite(MaxHealth) || MaxHealth <= 0.0f)
    {
        return;
    }

    // 보정된 현재값을 새 기본값으로 쓰면 활성 효과가 두 번 적용되므로 기존 기본값을 유지한다.
    const float BaseHealth = FMath::Min(m_Attributes.GetBaseValue(FName(L"Health")), MaxHealth);

    m_MaxHealth = MaxHealth;

    m_Attributes.InitAttribute(FName(L"Health"), BaseHealth, 0.0f, m_MaxHealth);

    if (UAbilitySystemComponent* pAbilitySystem = GetAbilitySystemComponent())
    {
        pAbilitySystem->SetAttributeBaseValue(FName(L"Health"), BaseHealth);
    }
}

float AMapleCharacter::GetMana() const
{
    return m_Attributes.GetCurrentValue(FName(L"MP"));
}

float AMapleCharacter::GetMaxMana() const
{
    return m_MaxMana;
}

void AMapleCharacter::SetMaxMana(float MaxMana)
{
    if (!_finite(MaxMana) || MaxMana < 0.0f)
    {
        return;
    }

    // 현재값을 다시 기본값으로 넣지 않아 활성 마나 보정이 중복 적용되지 않게 한다.
    const float BaseMana = FMath::Clamp(m_Attributes.GetBaseValue(FName(L"MP")), 0.0f, MaxMana);
    m_MaxMana = MaxMana;
    m_Attributes.InitAttribute(FName(L"MP"), BaseMana, 0.0f, m_MaxMana);

    if (UAbilitySystemComponent* pAbilitySystem = GetAbilitySystemComponent())
    {
        pAbilitySystem->SetAttributeBaseValue(FName(L"MP"), BaseMana);
    }
}

bool AMapleCharacter::ConsumeMana(float Amount)
{
    if (!_finite(Amount) || Amount < 0.0f)
    {
        return false;
    }

    if (Amount == 0.0f)
    {
        return true;
    }

    UAbilitySystemComponent* pAbilitySystem = GetAbilitySystemComponent();
    if (!pAbilitySystem)
    {
        return false;
    }

    UGameplayEffect Cost;
    Cost.AddModifier(FName(L"MP"), EGameplayModifierOperation::Add, -Amount);

    // Ability의 CheckCost/CommitAbilityCost와 같은 검사·적용 경로를 사용한다.
    return pAbilitySystem->ApplyCostGameplayEffect(&Cost);
}

float AMapleCharacter::RestoreMana(float Amount)
{
    if (!_finite(Amount) || Amount <= 0.0f)
    {
        return 0.0f;
    }

    UAbilitySystemComponent* pAbilitySystem = GetAbilitySystemComponent();
    if (!pAbilitySystem)
    {
        return 0.0f;
    }

    const float ManaBefore = GetMana();

    UGameplayEffect Recovery;
    Recovery.AddModifier(FName(L"MP"), EGameplayModifierOperation::Add, Amount);

    if (!pAbilitySystem->ApplyGameplayEffect(&Recovery))
    {
        return 0.0f;
    }

    return FMath::Max(0.0f, GetMana() - ManaBefore);
}

void AMapleCharacter::ResetMana()
{
    if (UAbilitySystemComponent* pAbilitySystem = GetAbilitySystemComponent())
    {
        pAbilitySystem->SetAttributeBaseValue(FName(L"MP"), m_MaxMana);
    }

    else if (FGameplayAttribute* pMana = m_Attributes.GetAttribute(FName(L"MP")))
    {
        pMana->SetBaseValue(m_MaxMana);
        pMana->SetCurrentValue(m_MaxMana);
    }
}

void AMapleCharacter::SetInvulnerabilityDuration(float Duration)
{
    if (_finite(Duration) && Duration >= 0.0f)
    {
        m_InvulnerabilityDuration = Duration;
    }
}

void AMapleCharacter::SetDamageBlinkInterval(float Interval)
{
    if (_finite(Interval) && Interval > 0.0f)
    {
        m_DamageBlinkInterval = Interval;
        m_DamageFlashTime = 0.0;

        UpdateDamageFlash();
    }
}

bool AMapleCharacter::IsInvulnerable() const
{
    return m_InvulnerabilityRemaining > 0.0f;
}

float AMapleCharacter::GetInvulnerabilityTimeRemaining() const
{
    return (float)m_InvulnerabilityRemaining;
}

void AMapleCharacter::Attack()
{
    UAnimStateMachine* pStateMachine = GetComponent<UAnimStateMachine>();
    UFlipbookComponent* pFlipbook = GetFlipbookComponent();

    const URigidbody* pBody = GetComponent<URigidbody>();

    if (!pStateMachine || !pFlipbook || IsDead() || m_bAttacking || (pBody && pBody->IsClimbing()))
    {
        return;
    }

    if (!pStateMachine->HasState(FName(L"Attack")))
    {
        UE_LOG(LogRenderer, Warning, L"[PlayerAnimation] attack animation is unavailable");
        return;
    }

    pStateMachine->SetState(FName(L"Attack"));
    
    m_bAttacking = true;
    m_BasicAttackHitState = EBasicAttackHitState::Waiting;

    pFlipbook->PlayFromStart();

    const FFlipbookFrame* pFrame = pFlipbook->GetCurrentFrame();

    if (pFrame && pFrame->m_pNotify)
    {
        pFrame->m_pNotify->Notify(this);
    }
}

bool AMapleCharacter::IsAttacking() const
{
    return m_bAttacking;
}

void AMapleCharacter::SetAttackSound(const TSharedPtr<USoundWave>& Sound)
{
}

bool AMapleCharacter::CanAcceptMovementInput() const
{
    return !IsAttacking();
}

bool AMapleCharacter::RegisterAvatarState(FDXDevice& Device, const char* WzPath, const char* LoadoutSpec, FName StateName, const char* ActionName, bool bLoop, UAnimNotify* pNotify, int32 NotifyFrameIndex)
{
    if (!ActionName || !*ActionName)
    {
        UE_LOG(LogRenderer, Warning, L"[PlayerAnimation] avatar action name is empty");
        return false;
    }

    TArray<FFlipbookFrame> Frames;

    for (int32 i = 0; ; i++)
    {
        FAvatarTexture Frame = FWzTextureLoader::LoadAvatarTexture(Device, WzPath, LoadoutSpec, ActionName, i);

        if (!Frame.m_pTexture)
        {
            break;
        }

        Frames.Add(FFlipbookFrame{ Frame.m_pTexture, Frame.m_Origin, Frame.m_DelayMs / 1000.0f });
    }

    if (Frames.Num() == 0)
    {
        UE_LOG(LogRenderer, Warning, L"[PlayerAnimation] avatar action unavailable: %hs", ActionName);
        return false;
    }

    if (pNotify)
    {
        // 한 프레임뿐인 모션도 0번에서 판정할 수 있다.
        Frames[FMath::Clamp(NotifyFrameIndex, 0, Frames.Num() - 1)].m_pNotify = pNotify;
    }

    TSharedPtr<UFlipbook> Flipbook = UFlipbook::Create(Frames);
    UAnimStateMachine* pStateMachine = GetComponent<UAnimStateMachine>();

    const bool bRegistered = Flipbook && pStateMachine && pStateMachine->RegisterState(StateName, Flipbook, bLoop);
    for (int32 i = 0; i < Frames.Num(); i++)
    {
        Frames[i].m_pTexture->Release();
    }

    return bRegistered;
}

void AMapleCharacter::QueueBasicAttackHit()
{
    if (m_bAttacking && m_BasicAttackHitState == EBasicAttackHitState::Waiting)
    {
        m_BasicAttackHitState = EBasicAttackHitState::Pending;
    }
}

void AMapleCharacter::ApplyBasicAttackHit(UWorld& World)
{
    constexpr float Damage = 10.0f;
    const FVector2D HalfExtent(40.0f, 24.0f);
    const float Direction = GetFlipbookComponent()->IsFlippedHorizontal() ? 1.0f : -1.0f;
    const FVector2D Center = GetLocation() + FVector2D(Direction * HalfExtent.m_X, -HalfExtent.m_Y);

    // 판정에만 쓰는 임시 도형이다. 액터의 물리 컴포넌트 목록에는 추가하지 않는다.
    UBoxCollision AttackBox;
    AttackBox.SetRelativeTransform(FTransform2D(Center, 0.0f, FVector2D(1.0f, 1.0f)));
    AttackBox.SetBoxExtent(HalfExtent);
    AttackBox.SetCollisionObjectType(ECollisionChannel::PlayerAttack);
    AttackBox.SetCollisionMask(CollisionChannelMask(ECollisionChannel::Enemy));

#ifdef _DEBUG
    constexpr float DebugDuration = 0.25f;
    FPhysicsWorld& Physics = World.GetPhysicsWorld();
    int32 HitCount = 0;

#endif
    for (AActor* pActor : World.GetActors())
    {
        AMapleTestMonster* pMonster = Cast<AMapleTestMonster>(pActor);
        const UBoxCollision* pHurtbox = pMonster ? pMonster->GetHurtbox() : nullptr;
        if (!pHurtbox || !AttackBox.Overlaps(*pHurtbox))
        {
            continue;
        }

        const float AppliedDamage = pMonster->TakeDamage(Damage);

#ifdef _DEBUG
        if (AppliedDamage > 0.0f)
        {
            HitCount++;
            Physics.AddDebugBounds(pHurtbox->GetWorldBounds(), true, DebugDuration);
            UE_LOG(LogCore, Log, L"[BasicAttack] hit: attacker=%u target=%u damage=%.0f hp=%.0f/%.0f", GetActorId(), pMonster->GetActorId(), AppliedDamage, pMonster->GetHealth(), pMonster->GetMaxHealth());
        }
#else
        (void)AppliedDamage;
#endif
    }

#ifdef _DEBUG
    Physics.AddDebugBounds(AttackBox.GetWorldBounds(), HitCount > 0, DebugDuration);
    UE_LOG(LogCore, Log, L"[BasicAttack] resolved: attacker=%u hits=%d", GetActorId(), HitCount);
#endif
}

void AMapleCharacter::ClearInvulnerability()
{
    if (IsInvulnerable())
    {
        GetFlipbookComponent()->SetTint(m_TintBeforeDamage);
    }

    m_InvulnerabilityRemaining = 0.0f;
    m_DamageFlashTime = 0.0;
}

void AMapleCharacter::UpdateDamageFlash()
{
    if (IsInvulnerable())
    {
        const bool bGrayTint = m_DamageFlashTime < m_DamageBlinkInterval;

        // 투명도는 유지하고 회색 틴트로 RGB 밝기만 낮춘다.
        const FLinearColor DamageTint = m_TintBeforeDamage * FLinearColor(0.65f, 0.65f, 0.65f, 1.0f);

        GetFlipbookComponent()->SetTint(bGrayTint ? DamageTint : m_TintBeforeDamage);
    }
}
