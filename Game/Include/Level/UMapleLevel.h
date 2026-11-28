#pragma once

#include "World/ULevel.h"   

class UMapleLevel :
    public ULevel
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

