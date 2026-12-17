// Detects parkour "tricks" on a Character and feeds the UParkourScoreSubsystem.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InputCoreTypes.h"
#include "ParkourScoreComponent.generated.h"

class ACharacter;
class UParkourScoreSubsystem;
class USkeletalMeshComponent;

enum class EParkourTrickKind : uint8
{
	None,
	Flip,
	Backflip,
	Spin
};

/**
 * Add this to the player character (ASandWalkerCharacter / BP_ThirdPersonCharacter).
 *
 * Automatic scoring (no Blueprint work needed, all thresholds are tweakable):
 *  - Air tricks triggered by the player: Flip / Backflip / Spin (procedural mesh rotation).
 *    They must be finished before landing or grabbing, otherwise: BAIL (combo lost).
 *  - Landing bonuses: Big Air, Long Jump, Drop.
 *  - Hanging detection (airborne and nearly motionless): Ledge Grab, Shimmy (per distance).
 *  - Montage based tricks (see MontageTricks): Hang Jump, Wall Kick...
 *
 * For anything the heuristics can't see, call RegisterTrick() from Blueprint
 * (e.g. on ledge grab / wall jump events of BP_ThirdPersonCharacter).
 */
UCLASS(ClassGroup=(Parkour), meta=(BlueprintSpawnableComponent))
class SANDWALKER_API UParkourScoreComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UParkourScoreComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Score a trick by name (uses TrickPoints unless PointsOverride >= 0). */
	UFUNCTION(BlueprintCallable, Category="Parkour")
	void RegisterTrick(FName TrickId, int32 PointsOverride = -1);

	/** Force a bail (loses the current combo). */
	/** True while a flip/spin is playing. */
	bool IsTrickActive() const { return ActiveKind != EParkourTrickKind::None; }

	UFUNCTION(BlueprintCallable, Category="Parkour")
	void NotifyBail(const FString& Reason);

	// ---------------- Tuning ----------------

	/** Base points per trick name. Add your own and call RegisterTrick with that name. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Points")
	TMap<FName, int32> TrickPoints;

	/** Montage asset name -> trick name (scored when the montage starts). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Points")
	TMap<FName, FName> MontageTricks;

	/** Repeating the same trick in a row is worth this fraction of its points. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Points")
	float RepeatTrickFactor = 0.5f;

	// Input (polled directly, no Input Action asset needed)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Input") FKey FlipKey;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Input") FKey BackflipKey;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Input") FKey SpinKey;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Input") FKey FlipPadKey;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Input") FKey BackflipPadKey;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Input") FKey SpinPadKey;

	// Air tricks
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Air Tricks") float FlipDuration = 0.65f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Air Tricks") float SpinDuration = 0.5f;
	/** Seconds of air time before a trick can start (avoids tricks on the take-off frame). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Air Tricks") float MinAirTimeBeforeTrick = 0.12f;

	// Landing
	/** Landing faster than this (cm/s downward) without grabbing = bail. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Landing") float BailImpactSpeed = 2200.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Landing") float MinAirTimeForBonuses = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Landing") float BigAirTime = 1.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Landing") float LongJumpDistance = 500.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Landing") float DropHeight = 450.f;

	// Hanging heuristics
	/** Total speed under which an airborne character counts as "still". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Hang") float HangStillSpeed = 20.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Hang") float HangMinTime = 0.2f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Hang") float HangMaxVerticalSpeed = 80.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Hang") float ShimmyMaxSpeed = 350.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Hang") float ShimmyDistancePerScore = 100.f;

	/** Score Double Jump / Wall Jump of APlatformingCharacter (Dash comes from the AM_Dash montage). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Platforming") bool bScorePlatformingMoves = true;

	/** Heuristic ledge-hang detection (airborne + motionless). Off by default: the Platforming character has no grab. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Hang") bool bDetectHanging = false;

	/** Log what the component detects (Output Log, category LogParkour). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Debug") bool bDebugLog = false;

private:

	int32 GetBasePoints(FName TrickId) const;
	void HandleLanding(UParkourScoreSubsystem* Sub, const FVector& Loc, bool bIntoHang);
	void StartTrick(ACharacter* Char, EParkourTrickKind Kind);
	void ApplyTrickPose(float Alpha);
	void FinishTrick();
	void CancelTrick();

	// air / hang state
	bool bWasAirborne = false;
	bool bWasHanging = false;
	float HangStillTime = 0.f;
	float AirTime = 0.f;
	float LastAirVelZ = 0.f;
	float ShimmyAccum = 0.f;
	FVector AirStartLoc = FVector::ZeroVector;
	FVector PrevLoc = FVector::ZeroVector;
	bool bHavePrevLoc = false;

	// active trick
	EParkourTrickKind ActiveKind = EParkourTrickKind::None;
	float TrickElapsed = 0.f;
	float TrickDuration = 0.6f;
	FVector BaseMeshLoc = FVector::ZeroVector;
	FQuat BaseMeshRot = FQuat::Identity;
	TWeakObjectPtr<USkeletalMeshComponent> TrickMesh;

	bool bPrevDoubleJumped = false;
	bool bPrevWallJumped = false;
	FName LastTrickId = NAME_None;
	FName LastMontageName = NAME_None;
};
