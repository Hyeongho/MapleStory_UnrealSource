#pragma once

#include "EnginePCH.h"
#include "UGameInstance.h"

class UMapleHUD;

// 시작 레벨 선택과 게임의 HUD·오디오 연결을 담당한다.
class UMapleGameInstance : public UGameInstance
{
	DECLARE_CLASS(UMapleGameInstance, UGameInstance)

public:
	// 생성 / 소멸
	UMapleGameInstance();
	virtual ~UMapleGameInstance() override;

	// 게임 수명
	virtual bool Init(UEngine& Engine) override;
	virtual void Shutdown() override;
	// 물리 갱신 후 게임 캐릭터에 애니메이션 선택을 위임한다.
	virtual void Tick(float DeltaTime) override;

protected:
	// 게임별 키 설정과 동작 바인딩을 담당하는 컨트롤러를 생성한다.
	virtual APlayerController* CreatePlayerController(UWorld& World) override;

	// 파일 경로와 볼륨 같은 오디오 사용 정책은 게임에서 설정한다.
	void InitAudio(const char* pWzPath, const char* pMapPath);
	void InitHUD(const char* pWzPath);

private:
	TSharedPtr<UMapleHUD> m_HUD;
};
