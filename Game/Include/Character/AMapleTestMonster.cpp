#include "EnginePCH.h"
#include "Character/AMapleTestMonster.h"
#include "Resource/FResourceManager.h"

bool AMapleTestMonster::InitializeStandAnimation(FResourceManager& Resources, const char* pWzPath,
	const char* pStandNodePath, int32 FrameCount)
{
	const TSharedPtr<UFlipbook> Flipbook = Resources.LoadWzFlipbook(pWzPath, pStandNodePath, FrameCount);
	if (!Flipbook)
	{
		return false;
	}

	UFlipbookComponent* pFlipbookComponent = GetFlipbookComponent();
	pFlipbookComponent->SetFlipbook(Flipbook);
	const bool bLoop = Flipbook->GetNumFrames() > 1;
	pFlipbookComponent->SetLooping(bLoop);
	if (bLoop)
	{
		pFlipbookComponent->PlayFromStart();
	}
	else
	{
		pFlipbookComponent->Stop();
	}
	return true;
}
