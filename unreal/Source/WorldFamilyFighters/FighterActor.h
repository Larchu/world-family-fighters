#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FighterActor.generated.h"

class UStaticMeshComponent;
class USceneComponent;

/**
 * A fighter built from joint static meshes (Blender GLB import, no armature).
 * Hierarchy mirrors the Blender joint objects:
 *   Root -> Tilt -> pelvis -> torso -> head / armL_upper -> armL_lower -> handL ...
 *                        pelvis -> legL_upper -> legL_lower -> footL ...
 * Poses are joint rotations (same angles as blender/build_fighters.py POSES,
 * converted to UE axes) and are lerped procedurally every tick.
 * Character faces +X locally; yaw 0 = faces +X, yaw 180 = faces -X.
 */
UCLASS()
class WORLDFAMILYFIGHTERS_API AFighterActor : public AActor
{
	GENERATED_BODY()

public:
	AFighterActor();

	/** chema | larry | larry_pink (asset folder under /Game/Fighters/) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighter")
	FString CharacterId = TEXT("chema");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighter")
	int32 PlayerIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighter")
	float HeightM = 1.72f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fighter")
	float BuildScale = 1.20f;

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Switch mesh set at runtime (e.g. Larry -> Pink-Skin). */
	void SetCharacterId(const FString& NewId, float NewHeightM, float NewBuild);

	/** Named poses: Guard, PunchWindup, Punch, KickWindup, Kick, Block, Hit, KO, Win */
	void SetPose(const FString& PoseName, float BlendSpeed = 14.0f);
	void SnapPose(const FString& PoseName);

	/** Walk cycle overlay while moving (Phase advances with distance). */
	void SetWalking(bool bWalking, float MoveDirSign);
	void SetIdleBob(bool bEnabled) { bIdleBob = bEnabled; }

	float GetHealth() const { return Health; }
	void SetHealth(float NewHealth) { Health = FMath::Clamp(NewHealth, 0.0f, 100.0f); }

private:
	void BuildComponents();
	void ApplyPose();
	void ClearJointComponents();
	UStaticMesh* LoadJointMesh(const FString& JointName) const;
	static TMap<FString, FRotator> PoseRotations(const FString& PoseName,
	                                             FVector& OutRootOffsetCm,
	                                             FRotator& OutTilt);

	UPROPERTY()
	USceneComponent* RootScene = nullptr;

	UPROPERTY()
	USceneComponent* Tilt = nullptr;

	UPROPERTY()
	TMap<FString, UStaticMeshComponent*> Joints;

	TMap<FString, FVector> RestPivots;   // UE cm, actor space, baked-geometry pivots
	TMap<FString, FString> ParentOf;
	TArray<FString> JointOrder;
	TMap<FString, FRotator> CurrentRot;
	TMap<FString, FRotator> TargetRot;
	FVector CurrentRootOffset = FVector::ZeroVector;
	FVector TargetRootOffset = FVector::ZeroVector;
	FRotator CurrentTilt = FRotator::ZeroRotator;
	FRotator TargetTilt = FRotator::ZeroRotator;
	float PoseBlendSpeed = 14.0f;
	FString BuiltForId;
	float Health = 100.0f;
	bool bWalking = false;
	float WalkPhase = 0.0f;
	float WalkDir = 1.0f;
	bool bIdleBob = true;
	float BobTime = 0.0f;
};
