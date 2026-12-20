#include "WFFGameMode.h"
#include "FighterActor.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

static const float kPlatformZ = 12.0f;     // ring platform top (arena GLB)
static const float kArenaHalfX = 295.0f;   // movement clamp on the platform
static const float kMinSeparation = 58.0f;
static const float kMoveSpeed = 265.0f;

AWFFGameMode::AWFFGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	HUDClass = AWFFHUD::StaticClass();
	DefaultPawnClass = nullptr;
}

FString AWFFGameMode::Text(const TCHAR* Key) const
{
	struct FEntry { const TCHAR* Key; const TCHAR* DE; const TCHAR* ES; const TCHAR* EN; };
	static const FEntry Table[] = {
		{TEXT("round"), TEXT("RUNDE"), TEXT("ASALTO"), TEXT("ROUND")},
		{TEXT("fight"), TEXT("KAMPF!"), TEXT("¡LUCHA!"), TEXT("FIGHT!")},
		{TEXT("ko"), TEXT("K.O.!"), TEXT("¡K.O.!"), TEXT("K.O.!")},
		{TEXT("timeup"), TEXT("ZEIT UM!"), TEXT("¡TIEMPO!"), TEXT("TIME UP!")},
		{TEXT("wins"), TEXT("GEWINNT!"), TEXT("¡GANA!"), TEXT("WINS!")},
		{TEXT("rematch"), TEXT("Enter: neuer Kampf"), TEXT("Enter: revancha"),
		 TEXT("Enter: rematch")},
		{TEXT("vsai"), TEXT("gegen KI"), TEXT("contra IA"), TEXT("vs AI")},
		{TEXT("vs2p"), TEXT("2 Spieler lokal"), TEXT("2 jugadores local"),
		 TEXT("2 players local")},
		{TEXT("controls"),
		 TEXT("P1: A/D bewegen · W Sprung · S Block · F Schlag · G Tritt   |   "
		      "P2: Pfeile · ↓ Block · , Schlag · . Tritt   |   "
		      "Enter: KI/2P · P: Pink-Skin · F1 ES · F2 DE · F3 EN · R: Runde neu"),
		 TEXT("J1: A/D mover · W salto · S bloqueo · F puño · G patada   |   "
		      "J2: flechas · ↓ bloqueo · , puño · . patada   |   "
		      "Enter: IA/2J · P: Pink-Skin · F1 ES · F2 DE · F3 EN · R: reiniciar"),
		 TEXT("P1: A/D move · W jump · S block · F punch · G kick   |   "
		      "P2: arrows · ↓ block · , punch · . kick   |   "
		      "Enter: AI/2P · P: Pink-Skin · F1 ES · F2 DE · F3 EN · R: restart round")},
		{TEXT("gamepad"),
		 TEXT("Gamepad: Stick/D-Pad bewegen · A Sprung · B Block · X Schlag · Y Tritt"),
		 TEXT("Mando: stick/D-Pad mover · A salto · B bloqueo · X puño · Y patada"),
		 TEXT("Gamepad: stick/D-Pad move · A jump · B block · X punch · Y kick")},
	};
	for (const FEntry& E : Table)
	{
		if (FCString::Strcmp(E.Key, Key) == 0)
		{
			return Lang == EWFFLang::ES ? E.ES : (Lang == EWFFLang::EN ? E.EN : E.DE);
		}
	}
	return Key;
}

void AWFFGameMode::BeginPlay()
{
	Super::BeginPlay();
	FindOrSpawnFighters();

	// Camera (side view like the target image, follows the midpoint).
	FActorSpawnParameters Params;
	GameCamera = GetWorld()->SpawnActor<ACameraActor>(
		FVector(0, -720, 235), FRotator(-8, 90, 0), Params);
	if (GameCamera)
	{
		GameCamera->GetCameraComponent()->SetFieldOfView(46.0f);
	}
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		PC->SetViewTarget(GameCamera);
		PC->bShowMouseCursor = false;
	}

	FlashLight = GetWorld()->SpawnActor<APointLight>(
		FVector(0, -60, 170), FRotator::ZeroRotator, Params);
	if (FlashLight)
	{
		FlashLight->SetBrightness(0.0f);
		FlashLight->PointLightComponent->SetAttenuationRadius(420.0f);
		FlashLight->SetCastShadows(false);
	}

	// Sounds (imported WAVs under /Game/Sounds).
	for (const TCHAR* Name : {TEXT("punch"), TEXT("kick"), TEXT("block"),
		TEXT("hit"), TEXT("whiff"), TEXT("bell"), TEXT("ko"), TEXT("crowd")})
	{
		const FString Path = FString::Printf(TEXT("/Game/Sounds/%s.%s"), Name, Name);
		if (USoundBase* Sound = LoadObject<USoundBase>(nullptr, *Path))
		{
			Sounds.Add(Name, Sound);
		}
	}
	if (USoundBase* Crowd = Sounds.FindRef(TEXT("crowd")))
	{
		CrowdAudio = UGameplayStatics::SpawnSound2D(this, Crowd, 0.35f);
	}

	ResetRound(true);
	UE_LOG(LogTemp, Display, TEXT("[WFF] match started: Chema #0002 vs Larry #0001"));
}

void AWFFGameMode::FindOrSpawnFighters()
{
	TArray<AActor*> Found;
	UGameplayStatics::GetAllActorsOfClass(this, AFighterActor::StaticClass(), Found);
	for (AActor* A : Found)
	{
		AFighterActor* F = Cast<AFighterActor>(A);
		if (F && F->PlayerIndex >= 0 && F->PlayerIndex < 2)
		{
			Fighters[F->PlayerIndex].Actor = F;
		}
	}
	struct FDef { const TCHAR* Id; float H; float Build; float X; float Yaw; };
	const FDef Defs[2] = {
		{TEXT("chema"), 1.72f, 1.20f, -185.0f, -90.0f},
		{TEXT("larry"), 1.78f, 0.94f, 185.0f, 90.0f},
	};
	for (int32 i = 0; i < 2; ++i)
	{
		if (!Fighters[i].Actor)
		{
			FActorSpawnParameters Params;
			AFighterActor* F = GetWorld()->SpawnActor<AFighterActor>(
				FVector(Defs[i].X, 0, kPlatformZ), FRotator(0, Defs[i].Yaw, 0), Params);
			F->PlayerIndex = i;
			F->SetCharacterId(Defs[i].Id, Defs[i].H, Defs[i].Build);
			Fighters[i].Actor = F;
		}
	}
}

void AWFFGameMode::ResetRound(bool bResetWins)
{
	if (bResetWins)
	{
		Round = 1;
		MatchWinner = -1;
		Fighters[0].Wins = Fighters[1].Wins = 0;
	}
	const float StartX[2] = {-185.0f, 185.0f};
	for (int32 i = 0; i < 2; ++i)
	{
		FWFFFighterState& S = Fighters[i];
		S.Health = 100.0f;
		S.VelZ = 0.0f;
		S.bGrounded = true;
		S.AttackT = 0.0f;
		S.StrikeAt = -1.0f;
		S.StunT = 0.0f;
		S.CooldownT = 0.0f;
		S.bBlocking = false;
		if (S.Actor)
		{
			S.Actor->SetHealth(100.0f);
			S.Actor->SetActorLocation(FVector(StartX[i], 0, kPlatformZ));
			S.Actor->SetActorRotation(FRotator(0, i == 0 ? -90.0f : 90.0f, 0));
			S.Actor->SnapPose(TEXT("Guard"));
			S.Actor->SetWalking(false, 1.0f);
			S.Actor->SetIdleBob(true);
		}
	}
	RoundTimeLeft = 60.0f;
	StartRoundIntro();
}

void AWFFGameMode::StartRoundIntro()
{
	Phase = EWFFPhase::Intro;
	PhaseT = 0.0f;
	BannerText = FString::Printf(TEXT("%s %d"), *Text(TEXT("round")), Round);
	PlaySound(TEXT("bell"), 0.7f);
}

void AWFFGameMode::EndRound(int32 Winner, bool bKO)
{
	if (Winner >= 0)
	{
		Fighters[Winner].Wins++;
	}
	Phase = EWFFPhase::RoundEnd;
	PhaseT = 0.0f;
	BannerText = bKO ? Text(TEXT("ko")) : Text(TEXT("timeup"));
	PlaySound(bKO ? TEXT("ko") : TEXT("bell"), 1.0f);
	CrowdSwellT = 2.5f;
	const int32 Loser = 1 - Winner;
	if (Winner >= 0 && Fighters[Winner].Actor)
	{
		Fighters[Winner].Actor->SetPose(TEXT("Win"), 6.0f);
		Fighters[Winner].Actor->SetIdleBob(false);
	}
	if (bKO && Winner >= 0 && Fighters[Loser].Actor)
	{
		Fighters[Loser].Actor->SetPose(TEXT("KO"), 5.0f);
		Fighters[Loser].Actor->SetIdleBob(false);
	}
	UE_LOG(LogTemp, Display, TEXT("[WFF] round %d end, winner=%d ko=%d wins %d:%d"),
		Round, Winner, bKO ? 1 : 0, Fighters[0].Wins, Fighters[1].Wins);
}

void AWFFGameMode::PlaySound(const TCHAR* Name, float Volume)
{
	if (USoundBase* Sound = Sounds.FindRef(Name))
	{
		UGameplayStatics::PlaySound2D(this, Sound, Volume);
	}
}

void AWFFGameMode::SpawnHitFlash(const FVector& At, const FLinearColor& Color)
{
	if (FlashLight)
	{
		FlashLight->SetActorLocation(At);
		FlashLight->SetLightColor(Color);
		FlashLight->SetBrightness(900.0f);
	}
	FlashT = 0.09f;
	HitFlash = 1.0f;
	ShakeT = 0.16f;
}

void AWFFGameMode::TryAttack(int32 Index, bool bKick)
{
	FWFFFighterState& S = Fighters[Index];
	if (S.AttackT > 0.0f || S.StunT > 0.0f || S.CooldownT > 0.0f || !S.bGrounded)
	{
		return;
	}
	S.bKick = bKick;
	S.AttackT = bKick ? 0.62f : 0.42f;
	S.StrikeAt = bKick ? 0.26f : 0.16f;
	S.CooldownT = bKick ? 0.78f : 0.52f;
	if (S.Actor)
	{
		S.Actor->SetPose(bKick ? TEXT("KickWindup") : TEXT("PunchWindup"), 22.0f);
		S.Actor->SetWalking(false, 1.0f);
	}
	PlaySound(TEXT("whiff"), 0.5f);
}

void AWFFGameMode::ResolveStrike(int32 Attacker)
{
	FWFFFighterState& A = Fighters[Attacker];
	FWFFFighterState& D = Fighters[1 - Attacker];
	if (!A.Actor || !D.Actor)
	{
		return;
	}
	if (A.Actor)
	{
		A.Actor->SetPose(A.bKick ? TEXT("Kick") : TEXT("Punch"), 30.0f);
	}
	const float Dist = FMath::Abs(A.Actor->GetActorLocation().X -
	                              D.Actor->GetActorLocation().X);
	const float Range = A.bKick ? 138.0f : 118.0f;
	const float HeightDiff = FMath::Abs(A.Actor->GetActorLocation().Z -
	                                    D.Actor->GetActorLocation().Z);
	if (Dist <= Range && HeightDiff < 90.0f && D.Health > 0.0f)
	{
		ApplyHit(1 - Attacker, A.bKick ? 9.0f : 6.0f, A.bKick,
			A.Actor->GetActorLocation().X);
	}
}

void AWFFGameMode::ApplyHit(int32 Defender, float Damage, bool bKick, float FromX)
{
	FWFFFighterState& D = Fighters[Defender];
	if (!D.Actor || Phase != EWFFPhase::Fight)
	{
		return;
	}
	const FVector Loc = D.Actor->GetActorLocation();
	const float PushDir = (Loc.X >= FromX) ? 1.0f : -1.0f;
	if (D.bBlocking && D.bGrounded)
	{
		D.Health = FMath::Max(1.0f, D.Health - 1.0f); // chip damage, no KO by block
		D.StunT = FMath::Max(D.StunT, 0.16f);
		D.Actor->SetActorLocation(FVector(
			FMath::Clamp(Loc.X + PushDir * 14.0f, -kArenaHalfX, kArenaHalfX),
			0, Loc.Z));
		PlaySound(TEXT("block"), 0.9f);
		SpawnHitFlash(Loc + FVector(0, -30, 135), FLinearColor(0.2f, 0.8f, 1.0f));
	}
	else
	{
		D.Health = FMath::Max(0.0f, D.Health - Damage);
		D.StunT = bKick ? 0.42f : 0.32f;
		D.AttackT = 0.0f;
		D.StrikeAt = -1.0f;
		D.Actor->SetPose(TEXT("Hit"), 26.0f);
		D.Actor->SetActorLocation(FVector(
			FMath::Clamp(Loc.X + PushDir * (bKick ? 34.0f : 22.0f),
				-kArenaHalfX, kArenaHalfX), 0, Loc.Z));
		PlaySound(bKick ? TEXT("kick") : TEXT("punch"), 1.0f);
		SpawnHitFlash(Loc + FVector(0, -30, 140),
			bKick ? FLinearColor(1.0f, 0.55f, 0.1f) : FLinearColor(1.0f, 0.85f, 0.2f));
	}
	D.Actor->SetHealth(D.Health);
	if (D.Health <= 0.0f)
	{
		EndRound(1 - Defender, true);
	}
}

void AWFFGameMode::UpdateAI(float Dt)
{
	FWFFFighterState& S = Fighters[1];
	FWFFFighterState& Opp = Fighters[0];
	if (!S.Actor || !Opp.Actor)
	{
		return;
	}
	S.AiThinkT -= Dt;
	const float Dist = FMath::Abs(S.Actor->GetActorLocation().X -
	                              Opp.Actor->GetActorLocation().X);
	const float Toward = (Opp.Actor->GetActorLocation().X >
	                      S.Actor->GetActorLocation().X) ? 1.0f : -1.0f;
	if (S.AiThinkT <= 0.0f)
	{
		S.AiThinkT = FMath::FRandRange(0.16f, 0.34f) / (1.0f + 0.18f * (Round - 1));
		S.bAiBlock = false;
		const float Roll = FMath::FRand();
		if (Opp.AttackT > 0.0f && Dist < 170.0f && Roll < 0.45f)
		{
			S.bAiBlock = true;
			S.AiMove = 0.0f;
		}
		else if (Dist > 150.0f)
		{
			S.AiMove = Toward;
			if (Roll < 0.10f) TryAttack(1, true);
		}
		else if (Dist > 105.0f)
		{
			S.AiMove = (Roll < 0.75f) ? Toward : 0.0f;
			if (Roll > 0.82f) TryAttack(1, Roll > 0.92f);
		}
		else
		{
			S.AiMove = (Roll < 0.22f) ? -Toward : 0.0f;
			if (Roll > 0.45f) TryAttack(1, Roll > 0.78f);
			else if (Roll > 0.34f) S.bAiBlock = true;
		}
	}
	UpdateFighter(1, Dt, S.AiMove, false, false, S.bAiBlock, false);
}

void AWFFGameMode::UpdateFighter(int32 Index, float Dt, float MoveInput,
	bool bPunch, bool bKick, bool bBlock, bool bJump)
{
	FWFFFighterState& S = Fighters[Index];
	FWFFFighterState& Opp = Fighters[1 - Index];
	if (!S.Actor)
	{
		return;
	}
	S.CooldownT = FMath::Max(0.0f, S.CooldownT - Dt);
	if (S.StrikeAt >= 0.0f)
	{
		S.StrikeAt -= Dt;
		if (S.StrikeAt < 0.0f)
		{
			ResolveStrike(Index);
		}
	}
	if (S.AttackT > 0.0f)
	{
		S.AttackT -= Dt;
		if (S.AttackT <= 0.0f && Phase == EWFFPhase::Fight && S.StunT <= 0.0f)
		{
			S.Actor->SetPose(TEXT("Guard"), 12.0f);
		}
	}
	if (S.StunT > 0.0f)
	{
		S.StunT -= Dt;
		if (S.StunT <= 0.0f && Phase == EWFFPhase::Fight && S.AttackT <= 0.0f)
		{
			S.Actor->SetPose(TEXT("Guard"), 12.0f);
		}
	}

	const bool bCanAct = Phase == EWFFPhase::Fight && S.StunT <= 0.0f &&
		S.AttackT <= 0.0f;
	S.bBlocking = bCanAct && bBlock && S.bGrounded;
	if (bCanAct && bPunch) TryAttack(Index, false);
	if (bCanAct && bKick) TryAttack(Index, true);
	if (bCanAct && bJump && S.bGrounded)
	{
		S.VelZ = 520.0f;
		S.bGrounded = false;
	}

	FVector Loc = S.Actor->GetActorLocation();
	if (bCanAct && !S.bBlocking && FMath::Abs(MoveInput) > 0.05f)
	{
		Loc.X += MoveInput * kMoveSpeed * Dt;
		const float Facing = (Opp.Actor &&
			Opp.Actor->GetActorLocation().X >= Loc.X) ? 1.0f : -1.0f;
		S.Actor->SetWalking(true, MoveInput * Facing);
	}
	else
	{
		S.Actor->SetWalking(false, 1.0f);
	}
	if (S.bBlocking)
	{
		S.Actor->SetPose(TEXT("Block"), 20.0f);
	}
	else if (bCanAct && S.AttackT <= 0.0f && S.StunT <= 0.0f)
	{
		S.Actor->SetPose(TEXT("Guard"), 10.0f);
	}

	// Simple jump/gravity on the platform.
	if (!S.bGrounded)
	{
		S.VelZ -= 1500.0f * Dt;
		Loc.Z += S.VelZ * Dt;
		if (Loc.Z <= kPlatformZ)
		{
			Loc.Z = kPlatformZ;
			S.VelZ = 0.0f;
			S.bGrounded = true;
		}
	}
	Loc.X = FMath::Clamp(Loc.X, -kArenaHalfX, kArenaHalfX);
	Loc.Y = 0.0f;
	S.Actor->SetActorLocation(Loc);

	// Always face the opponent.
	if (Opp.Actor)
	{
		const float Yaw = (Opp.Actor->GetActorLocation().X >= Loc.X) ? -90.0f : 90.0f;
		S.Actor->SetActorRotation(FRotator(0, Yaw, 0));
	}
}

void AWFFGameMode::UpdateCamera(float Dt)
{
	if (!GameCamera || !Fighters[0].Actor || !Fighters[1].Actor)
	{
		return;
	}
	const float X0 = Fighters[0].Actor->GetActorLocation().X;
	const float X1 = Fighters[1].Actor->GetActorLocation().X;
	const float Mid = (X0 + X1) * 0.5f;
	const float Spread = FMath::Abs(X1 - X0);
	const float Dist = FMath::Clamp(560.0f + Spread * 0.85f, 620.0f, 880.0f);
	FVector Target(Mid * 0.55f, -Dist, 225.0f + Spread * 0.05f);
	if (ShakeT > 0.0f)
	{
		ShakeT -= Dt;
		Target += FVector(FMath::FRandRange(-7.0f, 7.0f), 0, FMath::FRandRange(-5.0f, 5.0f));
	}
	const FVector NewLoc = FMath::Lerp(GameCamera->GetActorLocation(), Target,
		1.0f - FMath::Exp(-4.5f * Dt));
	GameCamera->SetActorLocation(NewLoc);
	const FVector LookAt(Mid * 0.55f, 0, 128.0f);
	GameCamera->SetActorRotation((LookAt - NewLoc).Rotation());
}

void AWFFGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	PhaseT += Dt;
	HitFlash = FMath::Max(0.0f, HitFlash - Dt * 6.0f);
	if (FlashT > 0.0f)
	{
		FlashT -= Dt;
		if (FlashT <= 0.0f && FlashLight)
		{
			FlashLight->SetBrightness(0.0f);
		}
	}
	if (CrowdAudio)
	{
		CrowdSwellT = FMath::Max(0.0f, CrowdSwellT - Dt);
		CrowdAudio->SetVolumeMultiplier(CrowdSwellT > 0.0f ? 0.85f : 0.35f);
	}

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	auto Down = [PC](const FKey& Key) { return PC && PC->IsInputKeyDown(Key); };
	auto Pressed = [PC](const FKey& Key) { return PC && PC->WasInputKeyJustPressed(Key); };

	// Global keys.
	if (Pressed(EKeys::F1)) Lang = EWFFLang::ES;
	if (Pressed(EKeys::F2)) Lang = EWFFLang::DE;
	if (Pressed(EKeys::F3)) Lang = EWFFLang::EN;
	if (Pressed(EKeys::P) && Fighters[1].Actor)
	{
		bPinkSkin = !bPinkSkin;
		Fighters[1].Actor->SetCharacterId(
			bPinkSkin ? TEXT("larry_pink") : TEXT("larry"), 1.78f, 0.94f);
	}
	if (Pressed(EKeys::R) && Phase != EWFFPhase::MatchEnd)
	{
		ResetRound(false);
	}
	if (Pressed(EKeys::Enter))
	{
		if (Phase == EWFFPhase::MatchEnd)
		{
			ResetRound(true);
		}
		else
		{
			bTwoPlayers = !bTwoPlayers;
		}
	}

	switch (Phase)
	{
	case EWFFPhase::Intro:
		if (PhaseT > 1.5f && BannerText != Text(TEXT("fight")))
		{
			BannerText = Text(TEXT("fight"));
			PhaseT = 0.0f;
			PlaySound(TEXT("bell"), 0.9f);
		}
		else if (PhaseT > 0.65f && BannerText == Text(TEXT("fight")))
		{
			Phase = EWFFPhase::Fight;
			PhaseT = 0.0f;
			BannerText.Reset();
		}
		break;
	case EWFFPhase::Fight:
	{
		RoundTimeLeft -= Dt;
		// P1: A/D, W jump, S block, F punch, G kick + gamepad.
		float Move1 = (Down(EKeys::D) ? 1.0f : 0.0f) - (Down(EKeys::A) ? 1.0f : 0.0f);
		if (PC)
		{
			const float Stick = PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
			if (FMath::Abs(Stick) > 0.25f) Move1 = Stick;
		}
		if (Down(EKeys::Gamepad_DPad_Right)) Move1 = 1.0f;
		if (Down(EKeys::Gamepad_DPad_Left)) Move1 = -1.0f;
		UpdateFighter(0, Dt, Move1,
			Pressed(EKeys::F) || Pressed(EKeys::Gamepad_FaceButton_Left),
			Pressed(EKeys::G) || Pressed(EKeys::Gamepad_FaceButton_Top),
			Down(EKeys::S) || Down(EKeys::Gamepad_FaceButton_Right),
			Pressed(EKeys::W) || Pressed(EKeys::Gamepad_FaceButton_Bottom));

		if (bTwoPlayers)
		{
			const float Move2 = (Down(EKeys::Right) ? 1.0f : 0.0f) -
				(Down(EKeys::Left) ? 1.0f : 0.0f);
			UpdateFighter(1, Dt, Move2,
				Pressed(EKeys::Comma) || Pressed(EKeys::NumPadOne),
				Pressed(EKeys::Period) || Pressed(EKeys::NumPadTwo),
				Down(EKeys::Down) || Down(EKeys::NumPadThree),
				Pressed(EKeys::Up));
		}
		else
		{
			UpdateAI(Dt);
		}

		// Keep fighters apart (no walking through each other).
		if (Fighters[0].Actor && Fighters[1].Actor)
		{
			FVector L0 = Fighters[0].Actor->GetActorLocation();
			FVector L1 = Fighters[1].Actor->GetActorLocation();
			const float Dx = L1.X - L0.X;
			if (FMath::Abs(Dx) < kMinSeparation &&
				FMath::Abs(L0.Z - L1.Z) < 60.0f)
			{
				const float Push = (kMinSeparation - FMath::Abs(Dx)) * 0.5f *
					(Dx >= 0 ? 1.0f : -1.0f);
				L0.X = FMath::Clamp(L0.X - Push, -kArenaHalfX, kArenaHalfX);
				L1.X = FMath::Clamp(L1.X + Push, -kArenaHalfX, kArenaHalfX);
				Fighters[0].Actor->SetActorLocation(L0);
				Fighters[1].Actor->SetActorLocation(L1);
			}
		}

		if (RoundTimeLeft <= 0.0f)
		{
			RoundTimeLeft = 0.0f;
			const int32 Winner = Fighters[0].Health == Fighters[1].Health ? -1 :
				(Fighters[0].Health > Fighters[1].Health ? 0 : 1);
			EndRound(Winner, false);
		}
		break;
	}
	case EWFFPhase::RoundEnd:
		if (PhaseT > 2.8f)
		{
			if (Fighters[0].Wins >= 2 || Fighters[1].Wins >= 2 || Round >= 3)
			{
				MatchWinner = Fighters[0].Wins == Fighters[1].Wins ? -1 :
					(Fighters[0].Wins > Fighters[1].Wins ? 0 : 1);
				Phase = EWFFPhase::MatchEnd;
				PhaseT = 0.0f;
				const FString Name = MatchWinner == 0 ? TEXT("CHEMA") :
					(MatchWinner == 1 ? TEXT("LARRY") : TEXT("—"));
				BannerText = FString::Printf(TEXT("%s %s"), *Name,
					*Text(TEXT("wins")));
				CrowdSwellT = 4.0f;
			}
			else
			{
				Round++;
				ResetRound(false);
			}
		}
		break;
	case EWFFPhase::MatchEnd:
		break;
	}

	UpdateCamera(Dt);
}

// ---------------------------------------------------------------------------
// HUD: rainbow health bars, timer 60, ROUND banner (target-image layout)
// ---------------------------------------------------------------------------

static const FLinearColor kRainbow[7] = {
	FLinearColor(0.89f, 0.23f, 0.23f), FLinearColor(0.94f, 0.50f, 0.07f),
	FLinearColor(0.96f, 0.77f, 0.09f), FLinearColor(0.25f, 0.68f, 0.29f),
	FLinearColor(0.18f, 0.50f, 0.85f), FLinearColor(0.36f, 0.29f, 0.77f),
	FLinearColor(0.63f, 0.31f, 0.77f),
};

void AWFFHUD::DrawCenteredText(const FString& Text, float Y, float Scale,
	const FLinearColor& Color)
{
	float TW = 0, TH = 0;
	Canvas->TextSize(GEngine->GetLargeFont(), Text, TW, TH, Scale, Scale);
	// shadow
	DrawText(Text, FLinearColor(0, 0, 0, 0.75f),
		(Canvas->ClipX - TW) * 0.5f + 3, Y + 3, GEngine->GetLargeFont(), Scale);
	DrawText(Text, Color, (Canvas->ClipX - TW) * 0.5f, Y,
		GEngine->GetLargeFont(), Scale);
}

void AWFFHUD::DrawHealthBar(float X, float Y, float W, float H, float Health01,
	bool bRightAligned, const FString& Name, int32 Wins)
{
	// frame + empty track
	DrawRect(FLinearColor(0, 0, 0, 0.72f), X - 4, Y - 4, W + 8, H + 8);
	DrawRect(FLinearColor(0.10f, 0.10f, 0.14f, 0.95f), X, Y, W, H);
	// rainbow segments, drained from the centre side
	const int32 Segments = 28;
	const float SegW = W / Segments;
	const int32 Filled = FMath::RoundToInt(Health01 * Segments);
	for (int32 i = 0; i < Filled; ++i)
	{
		const int32 Idx = bRightAligned ? (Segments - 1 - i) : i;
		const FLinearColor C = kRainbow[(Idx * 7) / Segments];
		DrawRect(C, X + Idx * SegW + 1, Y + 2, SegW - 2, H - 4);
	}
	// name + round-win pips
	const float NameScale = 1.15f;
	float TW = 0, TH = 0;
	Canvas->TextSize(GEngine->GetLargeFont(), Name, TW, TH, NameScale, NameScale);
	const float NameX = bRightAligned ? (X + W - TW) : X;
	DrawText(Name, FLinearColor(0, 0, 0, 0.8f), NameX + 2, Y + H + 8,
		GEngine->GetLargeFont(), NameScale);
	DrawText(Name, FLinearColor::White, NameX, Y + H + 6,
		GEngine->GetLargeFont(), NameScale);
	for (int32 i = 0; i < 2; ++i)
	{
		const float PipX = bRightAligned ? (X + W - 18 - i * 26) : (X + i * 26);
		DrawRect(i < Wins ? FLinearColor(0.96f, 0.77f, 0.09f)
			: FLinearColor(0.25f, 0.25f, 0.30f, 0.9f),
			PipX, Y + H + 42, 18, 10);
	}
}

void AWFFHUD::DrawHUD()
{
	Super::DrawHUD();
	AWFFGameMode* GM = Cast<AWFFGameMode>(GetWorld()->GetAuthGameMode());
	if (!GM || !Canvas)
	{
		return;
	}
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float BarW = W * 0.36f;
	const float BarH = 26.0f;
	const float TopY = 34.0f;

	DrawHealthBar(36.0f, TopY, BarW, BarH, GM->Fighters[0].Health / 100.0f,
		false, TEXT("CHEMA  #0002"), GM->Fighters[0].Wins);
	DrawHealthBar(W - 36.0f - BarW, TopY, BarW, BarH,
		GM->Fighters[1].Health / 100.0f, true,
		GM->bPinkSkin ? TEXT("LARRY  #0001  PINK") : TEXT("LARRY  #0001"),
		GM->Fighters[1].Wins);

	// timer in the centre
	const int32 Seconds = FMath::CeilToInt(GM->RoundTimeLeft);
	DrawRect(FLinearColor(0, 0, 0, 0.72f), W * 0.5f - 52, TopY - 8, 104, 62);
	DrawCenteredText(FString::FromInt(Seconds), TopY - 2, 2.4f,
		Seconds <= 10 && GM->Phase == EWFFPhase::Fight
			? FLinearColor(1.0f, 0.3f, 0.25f) : FLinearColor::White);
	DrawCenteredText(FString::Printf(TEXT("%s %d  ·  %s"),
		*GM->Text(TEXT("round")), GM->Round,
		GM->bTwoPlayers ? *GM->Text(TEXT("vs2p")) : *GM->Text(TEXT("vsai"))),
		TopY + 62, 0.95f, FLinearColor(0.85f, 0.9f, 1.0f));

	// banner (ROUND 1 / FIGHT! / K.O.! / winner)
	if (!GM->BannerText.IsEmpty())
	{
		const float Pulse = 1.0f + 0.05f * FMath::Sin(GetWorld()->GetTimeSeconds() * 6.0f);
		DrawCenteredText(GM->BannerText, H * 0.34f, 4.2f * Pulse,
			FLinearColor(1.0f, 0.84f, 0.25f));
		if (GM->Phase == EWFFPhase::MatchEnd)
		{
			DrawCenteredText(GM->Text(TEXT("rematch")), H * 0.34f + 120, 1.3f,
				FLinearColor::White);
		}
	}

	// hit flash vignette
	if (GM->HitFlash > 0.0f)
	{
		DrawRect(FLinearColor(1.0f, 0.9f, 0.6f, GM->HitFlash * 0.10f), 0, 0, W, H);
	}

	// controls footer
	DrawRect(FLinearColor(0, 0, 0, 0.55f), 0, H - 58, W, 58);
	DrawCenteredText(GM->Text(TEXT("controls")), H - 52, 0.78f,
		FLinearColor(0.9f, 0.92f, 0.97f));
	DrawCenteredText(GM->Text(TEXT("gamepad")), H - 28, 0.78f,
		FLinearColor(0.75f, 0.82f, 0.92f));
}
