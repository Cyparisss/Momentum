// Automatic ledge grab that keeps the player's speed.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ParkourLedgeGrabComponent.generated.h"

class UAnimMontage;
class ACharacter;

/**
 * While falling towards a ledge, the character grabs it automatically, climbs it, and is
 * launched forward with the horizontal speed it had before the grab.
 * The faster the approach, the shorter the climb (animation play rate follows) and,
 * above FastAnimSpeedThreshold, a different montage is used.
 * Scores a "Ledge Grab" trick (more points when fast) through UParkourScoreComponent.
 */
UCLASS(ClassGroup=(Parkour), meta=(BlueprintSpawnableComponent))
class SANDWALKER_API UParkourLedgeGrabComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UParkourLedgeGrabComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintPure, Category="Parkour|Ledge")
	bool IsGrabbing() const { return State != EState::Idle; }

	// ---- detection ----
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Ledge") bool bEnabled = true;
	/** Minimum horizontal speed (cm/s) to auto grab. 0 = always grab, whatever the speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Ledge") float MinApproachSpeed = 0.f;
	/** Wall look-ahead beyond the capsule radius (cm). It also grows with speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Ledge") float WallCheckDistance = 60.f;
	/** The ledge top may be this high above the top of the capsule (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Ledge") float MaxLedgeAboveHead = 70.f;
	/** ...or this far below it (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Ledge") float MaxLedgeBelowHead = 60.f;
	/** No grab while rising faster than this (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Ledge") float MaxRiseSpeed = 250.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Ledge") float GrabCooldown = 0.5f;

	// ---- speed scaling ----
	/** At or below this approach speed the climb is slow and relaxed (cm/s). Also the minimum speed the player is launched with after the climb. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Ledge") float SlowSpeed = 300.f;
	/** At or above this approach speed the climb is as fast as it gets (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Ledge") float FastSpeed = 1800.f;
	/** Above this speed FastMontage replaces SlowMontage (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Ledge") float FastAnimSpeedThreshold = 900.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Ledge") float SlowClimbDuration = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Ledge") float FastClimbDuration = 0.2f;
	/** Small hop when launching so the speed isn't eaten by ground friction (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Ledge") float LaunchUpSpeed = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Ledge") TObjectPtr<UAnimMontage> SlowMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Ledge") TObjectPtr<UAnimMontage> FastMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Debug") bool bDebugDraw = false;

private:

	enum class EState : uint8 { Idle, Catch, Climb };

	bool TryStartGrab(ACharacter* Char, float DeltaTime);
	void TickGrab(ACharacter* Char, float DeltaTime);
	void FinishGrab(ACharacter* Char);

	EState State = EState::Idle;
	float Elapsed = 0.f;
	float CatchDuration = 0.1f;
	float ClimbDuration = 0.5f;
	float Cooldown = 0.f;
	float PreSpeed = 0.f;
	FVector LaunchDir = FVector::ForwardVector;
	FVector StartLoc = FVector::ZeroVector;
	FVector HangLoc = FVector::ZeroVector;
	FVector TargetLoc = FVector::ZeroVector;
	TWeakObjectPtr<UAnimMontage> ActiveMontage;
};
