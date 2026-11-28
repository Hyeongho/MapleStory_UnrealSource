#include "EnginePCH.h"
#include "FResourceManager.h"
#include "Animation/UFlipbook.h"
#include "Render/WzTextureLoader.h"

static void StoreUtf8Path(TArray<char>& Path, const char* pSource, int32 Size)
{
	Path.Reserve(Size);

	for (int32 Index = 0; Index < Size; ++Index)
	{
		Path.Add(pSource[Index]);
	}
}

FResourceManager::FResourceManager(FDXDevice& Device) : m_Device(Device)
{
}

TSharedPtr<UFlipbook> FResourceManager::LoadWzFlipbook(const char* pWzPath, const char* pNodePath, int32 FrameCount)
{
	if (!pWzPath || !*pWzPath || !pNodePath || !*pNodePath || FrameCount < 0)
	{
		UE_LOG(LogRenderer, Warning, L"[Resource] invalid WZ flipbook configuration");
		return {};
	}

	for (int32 Index = m_WzFlipbooks.Num() - 1; Index >= 0; --Index)
	{
		const FWzFlipbookEntry& Entry = m_WzFlipbooks[Index];

		if (Entry.m_FrameCount == FrameCount && strcmp(Entry.m_WzPath.GetData(), pWzPath) == 0 && strcmp(Entry.m_NodePath.GetData(), pNodePath) == 0)
		{
			if (TSharedPtr<UFlipbook> Flipbook = Entry.m_Flipbook.Pin())
			{
#ifdef _DEBUG
				UE_LOG(LogRenderer, Log, L"[Resource] WZ flipbook cache hit: node=%hs asset=%p", pNodePath, (void*)Flipbook.Get());
#endif
				return Flipbook;
			}
		}

		if (!Entry.m_Flipbook.IsValid())
		{
			m_WzFlipbooks.RemoveAtSwap(Index);
		}
	}

	const size_t WzPathLength = strlen(pWzPath);
	const size_t NodePathLength = strlen(pNodePath);

	if (WzPathLength >= (size_t)INT32_MAX || NodePathLength >= (size_t)INT32_MAX)
	{
		UE_LOG(LogRenderer, Warning, L"[Resource] WZ flipbook cache path is too long");
		return {};
	}

	TSharedPtr<UFlipbook> Flipbook = LoadWzFlipbookFrames(pWzPath, pNodePath, FrameCount);

	if (!Flipbook)
	{
		return {};
	}

	// UTF-8 경로는 호출자가 전달한 버퍼와 독립적으로 보관한다.
	const int32 NewIndex = m_WzFlipbooks.Emplace();
	FWzFlipbookEntry& Entry = m_WzFlipbooks[NewIndex];

	StoreUtf8Path(Entry.m_WzPath, pWzPath, (int32)(WzPathLength + 1));
	StoreUtf8Path(Entry.m_NodePath, pNodePath, (int32)(NodePathLength + 1));

	Entry.m_FrameCount = FrameCount;
	Entry.m_Flipbook = Flipbook;

#ifdef _DEBUG
	UE_LOG(LogRenderer, Log, L"[Resource] WZ flipbook loaded: node=%hs frames=%d asset=%p", pNodePath, Flipbook->GetNumFrames(), (void*)Flipbook.Get());
#endif

	return Flipbook;
}

TSharedPtr<UFlipbook> FResourceManager::LoadWzFlipbookFrames(const char* pWzPath, const char* pNodePath, int32 FrameCount)
{
	TArray<FFlipbookFrame> Frames;
	const auto TryLoadFrame = [&](const char* pFrameNodePath)
		{
			FCanvasMeta Meta;

			ID3D11ShaderResourceView* pTexture = FWzTextureLoader::LoadCanvasTexture(m_Device, pWzPath, pFrameNodePath, nullptr, nullptr, &Meta);

			if (!pTexture)
			{
				return false;
			}

			Frames.Add(FFlipbookFrame{ pTexture, Meta.m_Origin, Meta.m_DelayMs / 1000.0f });

			return true;
		};

	const bool bAutoFrameCount = FrameCount == 0;
	bool bFramePathValid = true;

	if (!bAutoFrameCount || !TryLoadFrame(pNodePath))
	{
		for (int32 FrameIndex = 0; bAutoFrameCount || FrameIndex < FrameCount; ++FrameIndex)
		{
			char FrameNodePath[512] = {};

			const int32 Length = snprintf(FrameNodePath, sizeof(FrameNodePath), "%s/%d", pNodePath, FrameIndex);

			if (Length < 0 || Length >= (int32)sizeof(FrameNodePath))
			{
				UE_LOG(LogRenderer, Warning, L"[Resource] WZ frame path is too long: %hs", pNodePath);
				bFramePathValid = false;

				break;
			}

			if (!TryLoadFrame(FrameNodePath))
			{
				// 자동 모드에서는 0번부터 읽을 수 있는 연속 프레임까지만 사용한다.
				if (!bAutoFrameCount || Frames.IsEmpty())
				{
					UE_LOG(LogRenderer, Warning, L"[Resource] WZ frame load failed: %hs", FrameNodePath);
				}

				break;
			}
		}
	}

	// 수를 지정한 경우 해당 프레임을 모두 읽어야 한다. 로더에서 받은 참조는 각각 해제한다.
	TSharedPtr<UFlipbook> Flipbook;
	if (bFramePathValid && !Frames.IsEmpty() && (bAutoFrameCount || Frames.Num() == FrameCount))
	{
		Flipbook = UFlipbook::Create(Frames);
	}

	for (const FFlipbookFrame& Frame : Frames)
	{
		Frame.m_pTexture->Release();
	}

	return Flipbook;
}
