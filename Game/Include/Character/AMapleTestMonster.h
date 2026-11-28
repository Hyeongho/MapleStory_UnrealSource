#pragma once

#include "Object/ACharacter.h"

class FResourceManager;

// Game에서 지정한 위치에 배치하는 테스트용 몬스터다.
class AMapleTestMonster : public ACharacter
{
	DECLARE_CLASS(AMapleTestMonster, ACharacter)

public:
	// 공용 대기 모션 에셋을 받아 이 몬스터의 재생 상태를 초기화한다.
	bool InitializeStandAnimation(FResourceManager& Resources, const char* pWzPath,
		const char* pStandNodePath, int32 FrameCount = 0);
};
