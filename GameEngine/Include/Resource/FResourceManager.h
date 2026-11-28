#pragma once

#include "Core/Containers/TArray.h"
#include "Core/SmartPointer/TWeakPtr.h"

class FDXDevice;
class UFlipbook;

// 엔진이 소유하며, 게임 스레드에서 에셋을 로드하고 재사용한다.
class FResourceManager
{
public:
	explicit FResourceManager(FDXDevice& Device);
	FResourceManager(const FResourceManager&) = delete;
	FResourceManager& operator=(const FResourceManager&) = delete;

	// 프레임 수가 0이면 단일 이미지 또는 0번부터 이어지는 프레임을 읽는다.
	TSharedPtr<UFlipbook> LoadWzFlipbook(const char* pWzPath, const char* pNodePath, int32 FrameCount = 0);

private:
	struct FWzFlipbookEntry
	{
		TArray<char> m_WzPath;
		TArray<char> m_NodePath;
		int32 m_FrameCount = 0;
		TWeakPtr<UFlipbook> m_Flipbook;
	};

	TSharedPtr<UFlipbook> LoadWzFlipbookFrames(const char* pWzPath, const char* pNodePath, int32 FrameCount);

	FDXDevice& m_Device;
	TArray<FWzFlipbookEntry> m_WzFlipbooks;
};
