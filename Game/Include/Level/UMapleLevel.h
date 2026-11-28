#pragma once

#include "World/ULevel.h"

// 시작 맵과 플레이어·몬스터의 초기 배치를 구성한다.
class UMapleLevel : public ULevel
{
	DECLARE_CLASS(UMapleLevel, ULevel)

public:
	const char* GetWzPath() const;
	const char* GetMapPath() const;

protected:
	virtual bool OnLoad(UEngine& Engine) override;

private:
	void InitPlayer(UEngine& Engine, APlayerController& Controller);
	void InitTestMonsters(UEngine& Engine);
};
