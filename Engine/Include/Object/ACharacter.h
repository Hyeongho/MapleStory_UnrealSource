#pragma once
#include "AActor.h"
#include "Animation/UFlipbookComponent.h"
#include "Render/WzTextureLoader.h"

class UBoxCollision;
class URigidbody;

class ACharacter :
    public AActor
{
    DECLARE_CLASS(ACharacter, AActor)
public:
    ACharacter();
    virtual ~ACharacter() override;

	// FWzTextureLoader::LoadAvatarTexture를 감싸서, 결과를 내부 USpriteComponent에
	// 바로 세팅한다. 실패(DLL/노드 없음)해도 조용히 무시 — 호출자는
	// GetSpriteComponent()->HasTexture()로 확인.
	void LoadAvatar(FDXDevice& Device, const char* WzPath, const char* LoadoutSpec, const char* ActionName, int32 FrameIndex, const char* EmotionName = "default", int32 EmotionFrameIndex = 0);

	void SetLocation(const FVector2D& Location);
	FVector2D GetLocation() const;

	// 발을 기준으로 충돌체를 붙인다. 물리를 쓰지 않는 캐릭터는 기존 직접 이동을 유지한다.
	void EnablePhysics(const FVector2D& CollisionHalfExtent);

	// 직접 구성한 강체에 사용할 박스를 지정한다. nullptr이면 기존 루트 박스 선택 규칙을 사용한다.
	bool SetMovementCollision(UBoxCollision* Box);

	UBoxCollision* GetMovementCollision() const;

	// 이번 프레임의 이동 방향을 모은 뒤 Tick에서 강체 속도에 반영한다.
	void AddMovementInput(const FVector2D& Direction);

	// 마지막 Tick에서 소비한 입력. 충돌로 속도가 0이 되어도 조작 방향을 조회할 수 있다.
	const FVector2D& GetLastMovementInputVector() const;

	void SetMoveSpeed(float Speed);

	// 지상·코요테 타임 점프 또는 사다리·로프 점프 이탈. 속도는 게임에서 조절할 수 있다.
	void SetJumpSpeed(float Speed);
	void Jump();

	// 현재 단방향 발판 위에서만 아래로 통과한다.
	void DropThroughFoothold();

	virtual void Tick(float DeltaTime) override;

	void SetFacingRight(bool bFacingRight);

	// 맵의 Life 컨테이너 설정. INDEX_NONE은 발판에 속하지 않는 Sky 컨테이너다.
	void SetMapLayer(int32 LayerIndex, int32 FootholdOrder = 0);
	int32 GetMapLayer() const;

	UFlipbookComponent* GetFlipbookComponent() const
	{
		return m_pFlipbookComponent;
	}

protected:
	virtual bool CanAcceptMovementInput() const;

private:
	UFlipbookComponent* m_pFlipbookComponent = nullptr;
	UBoxCollision* m_pCollisionComponent = nullptr;
	URigidbody* m_pRigidbody = nullptr;
	int32 m_MapLayer = INDEX_NONE;

	FVector2D m_PendingMovementInput = FVector2D::Zero;
	FVector2D m_LastMovementInput = FVector2D::Zero;

	float m_MoveSpeed = 200.0f;
	float m_JumpSpeed = 420.0f;
};

