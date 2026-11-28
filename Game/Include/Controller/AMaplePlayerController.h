#pragma once

#include "EnginePCH.h"
#include "Object/APlayerController.h"

class AMaplePlayerController :
    public APlayerController
{
    DECLARE_CLASS(AMaplePlayerController, APlayerController)

public:
    AMaplePlayerController();
    virtual ~AMaplePlayerController() override;

protected:
    // 키를 변경할 때는 매핑을, 동작을 변경할 때는 바인딩을 수정한다.
    virtual void SetupInputMappings() override;
    virtual void SetupInputComponent() override;

    void OnJumpPressed();
    void OnAttackPressed();

#ifdef _DEBUG
    // 실제 클라이언트에서 피격·무적 시간을 확인하는 입력이다.
    void OnDebugDamagePressed();
    void OnDebugResetHealthPressed();
    void OnDebugConsumeManaPressed();
    void OnDebugRestoreManaPressed();
    void OnDebugResetManaPressed();
#endif
};

