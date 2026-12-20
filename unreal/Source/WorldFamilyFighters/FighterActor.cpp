#include "FighterActor.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

// Imported geometry is baked in actor space with mapping
// UE = (BlenderX, -BlenderY, BlenderZ) * 100 (verified from mesh bounds:
// torso origin z=117cm). Character faces +Y locally, L side is +X.
// Pose conversion Blender degrees -> UE FRotator(Pitch, Yaw, Roll):
//   Pitch = -BlenderY, Yaw = -BlenderZ, Roll = -BlenderX
// (forward arm swing Blender -X becomes Roll +, torso lean +X becomes
// Roll -, elbow bend -X becomes Roll +.)
static FRotator B2UE(float Bx, float By, float Bz)
{
	return FRotator(-By, -Bz, -Bx);
}

AFighterActor::AFighterActor()
{
	PrimaryActorTick.bCanEverTick = true;
	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);
	Tilt = CreateDefaultSubobject<USceneComponent>(TEXT("Tilt"));
	Tilt->SetupAttachment(RootScene);
}

void AFighterActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	BuildComponents();
}

void AFighterActor::BeginPlay()
{
	Super::BeginPlay();
	BuildComponents();
	SnapPose(TEXT("Guard"));
}

void AFighterActor::SetCharacterId(const FString& NewId, float NewHeightM, float NewBuild)
{
	CharacterId = NewId;
	HeightM = NewHeightM;
	BuildScale = NewBuild;
	BuiltForId.Reset();
	BuildComponents();
	SnapPose(TEXT("Guard"));
}

void AFighterActor::ClearJointComponents()
{
	for (auto& Pair : Joints)
	{
		if (Pair.Value)
		{
			Pair.Value->DestroyComponent();
		}
	}
	Joints.Reset();
}

UStaticMesh* AFighterActor::LoadJointMesh(const FString& JointName) const
{
	// Interchange GLB import layout can vary; try the known candidates.
	const FString Candidates[] = {
		FString::Printf(TEXT("/Game/Fighters/%s/%s/StaticMeshes/%s.%s"),
			*CharacterId, *CharacterId, *JointName, *JointName),
		FString::Printf(TEXT("/Game/Fighters/%s/StaticMeshes/%s.%s"),
			*CharacterId, *JointName, *JointName),
		FString::Printf(TEXT("/Game/Fighters/%s/%s.%s"),
			*CharacterId, *JointName, *JointName),
	};
	for (const FString& Path : Candidates)
	{
		if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Path))
		{
			return Mesh;
		}
	}
	UE_LOG(LogTemp, Warning, TEXT("[WFF] joint mesh not found: %s/%s"),
		*CharacterId, *JointName);
	return nullptr;
}

void AFighterActor::BuildComponents()
{
	if (BuiltForId == CharacterId && Joints.Num() > 0)
	{
		return;
	}
	ClearJointComponents();
	RestPivots.Reset();
	ParentOf.Reset();
	JointOrder.Reset();

	// Joint pivots from the same proportions() formulas as the Blender
	// builder. Blender (x=L+, y=back+, z=up) metres -> UE cm actor space:
	// (x, -y, z) * 100. Mesh geometry is baked in actor space, so every
	// component hangs flat under Tilt and ApplyPose() does FK with
	// pivot compensation (location = pivotWorld - worldRot * restPivot).
	const float H = HeightM;
	const float HipZ = 0.52f * H, KneeZ = 0.275f * H, AnkleZ = 0.052f * H;
	const float ShoulderZ = 0.825f * H, NeckZ = 0.855f * H;
	const float ShoulderX = 0.198f * BuildScale, HipX = 0.092f * BuildScale;
	const float UpperArm = 0.166f * H, Forearm = 0.150f * H;

	struct FJointDef { FString Name; FString Parent; FVector BlenderWorld; };
	TArray<FJointDef> Defs;
	Defs.Add({TEXT("pelvis"), FString(), FVector(0, 0, HipZ)});
	Defs.Add({TEXT("torso"), TEXT("pelvis"), FVector(0, 0, HipZ)});
	Defs.Add({TEXT("head"), TEXT("torso"), FVector(0, 0, NeckZ)});
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const float S = (Side == 0) ? 1.0f : -1.0f; // L = +X in Blender
		const FString T = (Side == 0) ? TEXT("L") : TEXT("R");
		Defs.Add({FString::Printf(TEXT("arm%s_upper"), *T), TEXT("torso"),
			FVector(S * ShoulderX, 0, ShoulderZ)});
		Defs.Add({FString::Printf(TEXT("arm%s_lower"), *T),
			FString::Printf(TEXT("arm%s_upper"), *T),
			FVector(S * (ShoulderX + 0.038f), -0.008f, ShoulderZ - UpperArm)});
		Defs.Add({FString::Printf(TEXT("hand%s"), *T),
			FString::Printf(TEXT("arm%s_lower"), *T),
			FVector(S * (ShoulderX + 0.050f), -0.046f,
				ShoulderZ - UpperArm - Forearm)});
		Defs.Add({FString::Printf(TEXT("leg%s_upper"), *T), TEXT("pelvis"),
			FVector(S * HipX, 0, HipZ)});
		Defs.Add({FString::Printf(TEXT("leg%s_lower"), *T),
			FString::Printf(TEXT("leg%s_upper"), *T),
			FVector(S * (HipX + 0.006f), -0.006f, KneeZ)});
		Defs.Add({FString::Printf(TEXT("foot%s"), *T),
			FString::Printf(TEXT("leg%s_lower"), *T),
			FVector(S * (HipX + 0.018f), 0.008f, AnkleZ)});
	}

	for (const FJointDef& Def : Defs)
	{
		UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this,
			FName(*FString::Printf(TEXT("Joint_%s"), *Def.Name)));
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetCastShadow(true);
		if (UStaticMesh* Mesh = LoadJointMesh(Def.Name))
		{
			Comp->SetStaticMesh(Mesh);
		}
		Comp->SetupAttachment(Tilt);
		const FVector B = Def.BlenderWorld;
		RestPivots.Add(Def.Name, FVector(B.X, -B.Y, B.Z) * 100.0f);
		ParentOf.Add(Def.Name, Def.Parent);
		JointOrder.Add(Def.Name);
		Comp->RegisterComponent();
		AddInstanceComponent(Comp);
		Joints.Add(Def.Name, Comp);
	}
	BuiltForId = CharacterId;
	SnapPose(TEXT("Guard"));
}

TMap<FString, FRotator> AFighterActor::PoseRotations(const FString& PoseName,
	FVector& OutRootOffsetCm, FRotator& OutTilt)
{
	// Guard base (Blender degrees), other poses override single joints.
	TMap<FString, FRotator> P;
	auto Set = [&P](const TCHAR* Joint, float Bx, float By, float Bz)
	{
		P.Add(Joint, B2UE(Bx, By, Bz));
	};
	Set(TEXT("pelvis"), 4, 0, -8);
	Set(TEXT("torso"), 10, 0, 14);
	Set(TEXT("head"), -6, 0, -10);
	Set(TEXT("armL_upper"), -52, 14, 0);
	Set(TEXT("armL_lower"), -108, 0, 0);
	Set(TEXT("handL"), -10, 0, 0);
	Set(TEXT("armR_upper"), -38, -16, 0);
	Set(TEXT("armR_lower"), -122, 0, 0);
	Set(TEXT("handR"), -10, 0, 0);
	Set(TEXT("legL_upper"), -16, 4, 0);
	Set(TEXT("legL_lower"), 24, 0, 0);
	Set(TEXT("footL"), -8, 0, 0);
	Set(TEXT("legR_upper"), 18, -5, 0);
	Set(TEXT("legR_lower"), 28, 0, 0);
	Set(TEXT("footR"), 14, 0, 0);
	OutRootOffsetCm = FVector(0, 0, -5.5f);
	OutTilt = FRotator::ZeroRotator;

	if (PoseName == TEXT("PunchWindup"))
	{
		Set(TEXT("torso"), 8, 0, 34); Set(TEXT("armR_upper"), -18, -34, 0);
		Set(TEXT("armR_lower"), -132, 0, 0); Set(TEXT("head"), -4, 0, -22);
	}
	else if (PoseName == TEXT("Punch"))
	{
		Set(TEXT("torso"), 14, 0, -26); Set(TEXT("head"), -8, 0, 14);
		Set(TEXT("armR_upper"), -88, 6, 0); Set(TEXT("armR_lower"), -4, 0, 0);
		Set(TEXT("armL_upper"), -58, 20, 0); Set(TEXT("armL_lower"), -118, 0, 0);
		Set(TEXT("legR_upper"), 26, -4, 0); Set(TEXT("footR"), 26, 0, 0);
		OutRootOffsetCm = FVector(0, 10, -4.5f); // lunge forward (+Y local)
	}
	else if (PoseName == TEXT("KickWindup"))
	{
		Set(TEXT("legR_upper"), -38, -8, 0); Set(TEXT("legR_lower"), 96, 0, 0);
		Set(TEXT("torso"), 4, 0, 22); Set(TEXT("armL_upper"), -64, 26, 0);
	}
	else if (PoseName == TEXT("Kick"))
	{
		Set(TEXT("legR_upper"), -82, -4, 0); Set(TEXT("legR_lower"), 6, 0, 0);
		Set(TEXT("footR"), -24, 0, 0); Set(TEXT("torso"), -12, 0, -18);
		Set(TEXT("head"), 4, 0, 10);
		Set(TEXT("armL_upper"), -30, -38, 0); Set(TEXT("armL_lower"), -40, 0, 0);
		Set(TEXT("armR_upper"), -24, 34, 0); Set(TEXT("armR_lower"), -52, 0, 0);
		Set(TEXT("legL_upper"), -6, 3, 0); Set(TEXT("legL_lower"), 10, 0, 0);
		OutRootOffsetCm = FVector(0, 6, 1.0f);
	}
	else if (PoseName == TEXT("Block"))
	{
		Set(TEXT("torso"), 18, 0, 6); Set(TEXT("head"), 14, 0, -4);
		Set(TEXT("armL_upper"), -62, 24, 0); Set(TEXT("armL_lower"), -138, 0, 0);
		Set(TEXT("armR_upper"), -58, -26, 0); Set(TEXT("armR_lower"), -142, 0, 0);
		OutRootOffsetCm = FVector(0, -3, -8.5f);
	}
	else if (PoseName == TEXT("Hit"))
	{
		Set(TEXT("torso"), -24, 0, -12); Set(TEXT("head"), -30, 0, 8);
		Set(TEXT("armL_upper"), -16, -52, 0); Set(TEXT("armL_lower"), -36, 0, 0);
		Set(TEXT("armR_upper"), -8, 58, 0); Set(TEXT("armR_lower"), -30, 0, 0);
		Set(TEXT("legL_upper"), -24, 6, 0); Set(TEXT("legR_upper"), 30, -8, 0);
		OutRootOffsetCm = FVector(0, -14, -3.0f);
	}
	else if (PoseName == TEXT("KO"))
	{
		Set(TEXT("pelvis"), 0, 0, 0); Set(TEXT("torso"), 4, 0, 6);
		Set(TEXT("head"), 10, 0, -14);
		Set(TEXT("armL_upper"), -24, -68, 0); Set(TEXT("armL_lower"), -18, 0, 0);
		Set(TEXT("armR_upper"), -30, 72, 0); Set(TEXT("armR_lower"), -24, 0, 0);
		Set(TEXT("legL_upper"), -10, 10, 0); Set(TEXT("legL_lower"), 14, 0, 0);
		Set(TEXT("legR_upper"), -4, -12, 0); Set(TEXT("legR_lower"), 22, 0, 0);
		OutRootOffsetCm = FVector(0, -55, 16.0f);
		OutTilt = FRotator(0, 0, 88.0f); // fall backward onto the platform
	}
	else if (PoseName == TEXT("Win"))
	{
		Set(TEXT("torso"), -6, 0, 0); Set(TEXT("head"), -14, 0, 0);
		Set(TEXT("armL_upper"), -168, -18, 0); Set(TEXT("armL_lower"), -8, 0, 0);
		Set(TEXT("armR_upper"), -168, 18, 0); Set(TEXT("armR_lower"), -8, 0, 0);
		Set(TEXT("legL_upper"), -8, 6, 0); Set(TEXT("legR_upper"), 10, -6, 0);
		OutRootOffsetCm = FVector(0, 0, -2.0f);
	}
	return P;
}

void AFighterActor::SetPose(const FString& PoseName, float BlendSpeed)
{
	PoseBlendSpeed = BlendSpeed;
	TargetRot = PoseRotations(PoseName, TargetRootOffset, TargetTilt);
}

void AFighterActor::SnapPose(const FString& PoseName)
{
	SetPose(PoseName, PoseBlendSpeed);
	CurrentRot = TargetRot;
	CurrentRootOffset = TargetRootOffset;
	CurrentTilt = TargetTilt;
	ApplyPose();
}

void AFighterActor::SetWalking(bool bInWalking, float MoveDirSign)
{
	bWalking = bInWalking;
	if (MoveDirSign != 0.0f)
	{
		WalkDir = FMath::Sign(MoveDirSign);
	}
}

void AFighterActor::ApplyPose()
{
	// FK over the joint tree; geometry is baked in actor space, so each
	// component gets world rotation + pivot-compensated location.
	TMap<FString, FQuat> WorldRot;
	TMap<FString, FVector> PivotWorld;
	for (const FString& Name : JointOrder)
	{
		UStaticMeshComponent* Comp = Joints.FindRef(Name);
		if (!Comp || !RestPivots.Contains(Name))
		{
			continue;
		}
		const FRotator Local = CurrentRot.Contains(Name)
			? CurrentRot[Name] : FRotator::ZeroRotator;
		const FString Parent = ParentOf.FindRef(Name);
		FQuat WRot = Local.Quaternion();
		FVector WPivot = RestPivots[Name];
		if (!Parent.IsEmpty() && WorldRot.Contains(Parent))
		{
			WRot = WorldRot[Parent] * WRot;
			WPivot = PivotWorld[Parent] + WorldRot[Parent].RotateVector(
				RestPivots[Name] - RestPivots[Parent]);
		}
		WorldRot.Add(Name, WRot);
		PivotWorld.Add(Name, WPivot);
		Comp->SetRelativeRotation(WRot);
		Comp->SetRelativeLocation(WPivot - WRot.RotateVector(RestPivots[Name]));
	}
}

void AFighterActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	BobTime += DeltaSeconds;
	if (bWalking)
	{
		WalkPhase += DeltaSeconds * 9.0f;
	}

	const float Alpha = 1.0f - FMath::Exp(-PoseBlendSpeed * DeltaSeconds);
	for (auto& Pair : Joints)
	{
		const FString& Name = Pair.Key;
		FRotator Target = TargetRot.Contains(Name) ? TargetRot[Name] : FRotator::ZeroRotator;
		// Walk overlay on legs while in Guard locomotion.
		if (bWalking)
		{
			const float Swing = FMath::Sin(WalkPhase) * 26.0f * WalkDir;
			if (Name == TEXT("legL_upper")) Target.Roll += Swing;
			if (Name == TEXT("legR_upper")) Target.Roll -= Swing;
			if (Name == TEXT("legL_lower")) Target.Roll -= FMath::Max(0.0f, -Swing) * 0.9f;
			if (Name == TEXT("legR_lower")) Target.Roll -= FMath::Max(0.0f, Swing) * 0.9f;
		}
		FRotator& Current = CurrentRot.FindOrAdd(Name);
		Current = FMath::Lerp(Current, Target, Alpha);
		// Idle breathing on torso/arms.
		FRotator Applied = Current;
		if (bIdleBob && !bWalking)
		{
			const float Breath = FMath::Sin(BobTime * 2.6f) * 2.2f;
			if (Name == TEXT("armL_upper") || Name == TEXT("armR_upper"))
			{
				Applied.Roll += Breath;
			}
			if (Name == TEXT("torso"))
			{
				Applied.Roll += Breath * 0.35f;
			}
		}
		CurrentRot[Name] = Applied;
	}
	ApplyPose();
	CurrentRootOffset = FMath::Lerp(CurrentRootOffset, TargetRootOffset, Alpha);
	CurrentTilt = FMath::Lerp(CurrentTilt, TargetTilt, Alpha);
	FVector Offset = CurrentRootOffset;
	if (bIdleBob && !bWalking && FMath::Abs(CurrentTilt.Roll) < 10.0f)
	{
		Offset.Z += FMath::Sin(BobTime * 5.2f) * 1.6f; // guard bounce
	}
	if (Tilt)
	{
		Tilt->SetRelativeLocation(Offset);
		Tilt->SetRelativeRotation(CurrentTilt);
	}
}
