#pragma once

#include "Object/ACharacter.h"

class FResourceManager;

class AMapleTestMonster :
    public ACharacter
{
	DECLARE_CLASS(AMapleTestMonster, ACharacter)

public:
	// 프레임 수가 0이면 단일 이미지 또는 0번부터 이어지는 대기 프레임을 자동으로 읽는다.
	bool InitializeStandAnimation(FResourceManager& Resources, const char* pWzPath, const char* pStandNodePath, int32 FrameCount = 0);
};

