#include "EnginePCH.h"
#include "Controller/AMaplePlayerController.h"
#include "Character/AMapleCharacter.h"
#include "Input/UPlayerInput.h"
#include "Input/UInputComponent.h"
#include "Object/ACharacter.h"
#include "Physics/URigidbody.h"

AMaplePlayerController::AMaplePlayerController() = default;

AMaplePlayerController::~AMaplePlayerController() = default;

void AMaplePlayerController::SetupInputMappings()
{
	UPlayerInput& PlayerInput = GetPlayerInput();
	const FName HorizontalAxis(L"MoveHorizontal");
	const FName VerticalAxis(L"MoveVertical");
	const FName JumpAction(L"Jump");
	const FName AttackAction(L"Attack");
	PlayerInput.RemoveAxisMappings(HorizontalAxis);
	PlayerInput.RemoveAxisMappings(VerticalAxis);
	PlayerInput.RemoveActionMappings(JumpAction);
	PlayerInput.RemoveActionMappings(AttackAction);
	// 방향키와 점프 키는 여기서 교체할 수 있다. 월드의 Y는 아래쪽이 양수다.
	PlayerInput.AddAxisMapping(FInputAxisKeyMapping(HorizontalAxis, EKeys::Left, -1.0f));
	PlayerInput.AddAxisMapping(FInputAxisKeyMapping(HorizontalAxis, EKeys::Right, 1.0f));
	PlayerInput.AddAxisMapping(FInputAxisKeyMapping(VerticalAxis, EKeys::Up, -1.0f));
	PlayerInput.AddAxisMapping(FInputAxisKeyMapping(VerticalAxis, EKeys::Down, 1.0f));
	PlayerInput.AddActionMapping(FInputActionKeyMapping(JumpAction, EKeys::Alt));
	PlayerInput.AddActionMapping(FInputActionKeyMapping(AttackAction, FKey(VK_CONTROL)));
#ifdef _DEBUG
	const FName DamageAction(L"DebugDamage");
	const FName ResetAction(L"DebugResetHealth");
	const FName ConsumeManaAction(L"DebugConsumeMana");
	const FName RestoreManaAction(L"DebugRestoreMana");
	const FName ResetManaAction(L"DebugResetMana");
	PlayerInput.RemoveActionMappings(DamageAction);
	PlayerInput.RemoveActionMappings(ResetAction);
	PlayerInput.RemoveActionMappings(ConsumeManaAction);
	PlayerInput.RemoveActionMappings(RestoreManaAction);
	PlayerInput.RemoveActionMappings(ResetManaAction);
	PlayerInput.AddActionMapping(FInputActionKeyMapping(DamageAction, FKey(VK_F1)));
	PlayerInput.AddActionMapping(FInputActionKeyMapping(ResetAction, FKey(VK_F2)));
	PlayerInput.AddActionMapping(FInputActionKeyMapping(ConsumeManaAction, FKey(VK_F3)));
	PlayerInput.AddActionMapping(FInputActionKeyMapping(RestoreManaAction, FKey(VK_F4)));
	PlayerInput.AddActionMapping(FInputActionKeyMapping(ResetManaAction, FKey(VK_F5)));
#endif
}

void AMaplePlayerController::SetupInputComponent()
{
	// 기본 축 바인딩을 유지하고 점프와 공격은 누른 순간에만 실행한다.
	Super::SetupInputComponent();
	// 두 키를 함께 누른 경우 공격을 먼저 처리해 공격 중 점프를 막는다.
	GetInputComponent().BindAction<AMaplePlayerController, &AMaplePlayerController::OnAttackPressed>(FName(L"Attack"), EInputEvent::Pressed, this);
	GetInputComponent().BindAction<AMaplePlayerController, &AMaplePlayerController::OnJumpPressed>(FName(L"Jump"), EInputEvent::Pressed, this);
#ifdef _DEBUG
	GetInputComponent().BindAction<AMaplePlayerController, &AMaplePlayerController::OnDebugDamagePressed>(FName(L"DebugDamage"), EInputEvent::Pressed, this);
	GetInputComponent().BindAction<AMaplePlayerController, &AMaplePlayerController::OnDebugResetHealthPressed>(FName(L"DebugResetHealth"), EInputEvent::Pressed, this);
	GetInputComponent().BindAction<AMaplePlayerController, &AMaplePlayerController::OnDebugConsumeManaPressed>(FName(L"DebugConsumeMana"), EInputEvent::Pressed, this);
	GetInputComponent().BindAction<AMaplePlayerController, &AMaplePlayerController::OnDebugRestoreManaPressed>(FName(L"DebugRestoreMana"), EInputEvent::Pressed, this);
	GetInputComponent().BindAction<AMaplePlayerController, &AMaplePlayerController::OnDebugResetManaPressed>(FName(L"DebugResetMana"), EInputEvent::Pressed, this);
#endif
}

void AMaplePlayerController::OnJumpPressed()
{
	if (ACharacter* pCharacter = GetCharacter())
	{
		// 축 입력은 액션보다 먼저 처리돼 같은 프레임의 아래 방향키를 읽을 수 있다.
		// 매달려 있을 때는 아래 입력도 점프 이탈로 처리하고, 지상에서만 하단 점프한다.
		const URigidbody* pBody = pCharacter->GetComponent<URigidbody>();
		if (m_MoveInput.m_Y > 0.0f && (!pBody || !pBody->IsClimbing()))
		{
			pCharacter->DropThroughFoothold();
		}
		else
		{
			pCharacter->Jump();
		}
	}
}

void AMaplePlayerController::OnAttackPressed()
{
	if (AMapleCharacter* pCharacter = Cast<AMapleCharacter>(GetCharacter()))
	{
		pCharacter->Attack();
	}
}

#ifdef _DEBUG
void AMaplePlayerController::OnDebugDamagePressed()
{
	if (AMapleCharacter* pCharacter = Cast<AMapleCharacter>(GetCharacter()))
	{
		pCharacter->TakeDamage(10.0f);
	}
}

void AMaplePlayerController::OnDebugResetHealthPressed()
{
	if (AMapleCharacter* pCharacter = Cast<AMapleCharacter>(GetCharacter()))
	{
		pCharacter->ResetHealth();
	}
}

void AMaplePlayerController::OnDebugConsumeManaPressed()
{
	if (AMapleCharacter* pCharacter = Cast<AMapleCharacter>(GetCharacter()))
	{
		const bool bConsumed = pCharacter->ConsumeMana(10.0f);
		UE_LOG(LogCore, Log, L"[Mana] consume: amount=10 success=%d mana=%.0f/%.0f",
			bConsumed ? 1 : 0, pCharacter->GetMana(), pCharacter->GetMaxMana());
	}
}

void AMaplePlayerController::OnDebugRestoreManaPressed()
{
	if (AMapleCharacter* pCharacter = Cast<AMapleCharacter>(GetCharacter()))
	{
		const float Restored = pCharacter->RestoreMana(10.0f);
		UE_LOG(LogCore, Log, L"[Mana] restore: amount=%.0f mana=%.0f/%.0f",
			Restored, pCharacter->GetMana(), pCharacter->GetMaxMana());
	}
}

void AMaplePlayerController::OnDebugResetManaPressed()
{
	if (AMapleCharacter* pCharacter = Cast<AMapleCharacter>(GetCharacter()))
	{
		pCharacter->ResetMana();
		UE_LOG(LogCore, Log, L"[Mana] reset: mana=%.0f/%.0f", pCharacter->GetMana(), pCharacter->GetMaxMana());
	}
}
#endif
