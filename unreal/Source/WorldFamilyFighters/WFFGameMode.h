#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "WFFGameMode.generated.h"

class AFighterActor;
class ACameraActor;
class UAudioComponent;
class USoundBase;
class APointLight;

enum class EWFFPhase : uint8 { Intro, Fight, RoundEnd, MatchEnd };
enum class EWFFLang : uint8 { DE, ES, EN };

struct FWFFFighterState
{
	AFighterActor* Actor = nullptr;
	float Health = 100.0f;
	int32 Wins = 0;
	float VelZ = 0.0f;
	bool bGrounded = true;
	// action timers (seconds remaining)
	float AttackT = 0.0f;      // total attack duration remaining
	float StrikeAt = -1.0f;    // time until strike frame, -1 = done/none
	bool bKick = false;
	float StunT = 0.0f;
	bool bBlocking = false;
	float CooldownT = 0.0f;
	// AI
	float AiThinkT = 0.0f;
	float AiMove = 0.0f;
	bool bAiBlock = false;
};

/**
 * World Family Fighters match logic: best-of-3 rounds, 60 s timer,
 * Chema #0002 (P1) vs Larry #0001 (P2 = AI or local 2nd player),
 * keyboard + gamepad, ES/DE/EN HUD texts, procedural pose animation.
 */
UCLASS()
class WORLDFAMILYFIGHTERS_API AWFFGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AWFFGameMode();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// Read by the HUD.
	FWFFFighterState Fighters[2];
	EWFFPhase Phase = EWFFPhase::Intro;
	EWFFLang Lang = EWFFLang::DE;
	int32 Round = 1;
	float RoundTimeLeft = 60.0f;
	float PhaseT = 0.0f;
	FString BannerText;
	bool bTwoPlayers = false;
	bool bPinkSkin = false;
	float HitFlash = 0.0f;
	int32 MatchWinner = -1;

	FString Text(const TCHAR* Key) const;

private:
	void FindOrSpawnFighters();
	void ResetRound(bool bResetWins);
	void StartRoundIntro();
	void EndRound(int32 Winner, bool bKO);
	void UpdateFighter(int32 Index, float Dt, float MoveInput,
	                   bool bPunch, bool bKick, bool bBlock, bool bJump);
	void TryAttack(int32 Index, bool bKick);
	void ResolveStrike(int32 Attacker);
	void ApplyHit(int32 Defender, float Damage, bool bKick, float FromX);
	void UpdateAI(float Dt);
	void UpdateCamera(float Dt);
	void PlaySound(const TCHAR* Name, float Volume = 1.0f);
	void SpawnHitFlash(const FVector& At, const FLinearColor& Color);

	ACameraActor* GameCamera = nullptr;
	APointLight* FlashLight = nullptr;
	float FlashT = 0.0f;
	float ShakeT = 0.0f;
	UAudioComponent* CrowdAudio = nullptr;
	TMap<FString, USoundBase*> Sounds;
	float CrowdSwellT = 0.0f;
};

UCLASS()
class WORLDFAMILYFIGHTERS_API AWFFHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawHealthBar(float X, float Y, float W, float H, float Health01,
	                   bool bRightAligned, const FString& Name, int32 Wins);
	void DrawCenteredText(const FString& Text, float Y, float Scale,
	                      const FLinearColor& Color);
};
