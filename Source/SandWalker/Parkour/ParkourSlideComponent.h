// Ground slide: hold CTRL while running to slide, keeping the momentum.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InputCoreTypes.h"
#include "ParkourSlideComponent.generated.h"

class ACharacter;
class UCharacterMovementComponent;
class USkeletalMeshComponent;

/**
 * Re-uses the existing movement (CharacterMovementComponent) instead of a parallel system:
 *  - while sliding, ground friction / braking / acceleration are temporarily zeroed so the engine
 *    never eats the speed; the speed is driven here (very light drag, slope gain, gentle steering);
 *  - the capsule and the mesh lower progressively (smooth blend in and out, no snap);
 *  - when CTRL is released (or the speed is gone) the movement values fade back in, so the speed
 *    comes back to the normal run speed smoothly instead of being cut.
 * Works from the ground, or by holding CTRL just before landing (landing slide).
 */
UCLASS(ClassGroup=(Parkour), meta=(BlueprintSpawnableComponent))
class SANDWALKER_API UParkourSlideComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UParkourSlideComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** True while the slide itself is running. */
	UFUNCTION(BlueprintPure, Category="Parkour|Slide")
	bool IsSliding() const { return State == EState::Sliding; }

	/** True while sliding AND while the body / movement values are blending back. */
	UFUNCTION(BlueprintPure, Category="Parkour|Slide")
	bool IsSlideActive() const { return State != EState::Idle; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide") bool bEnabled = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide|Input") FKey SlideKey;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide|Input") FKey SlidePadKey;

	// ---- when ----
	/** Minimum ground speed to start a slide (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide") float MinEnterSpeed = 300.f;
	/** The slide ends under this speed (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide") float ExitSpeed = 140.f;
	/** Holding CTRL up to this long after landing starts a slide (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide") float LandingGrace = 0.3f;

	// ---- speed ----
	/** Slight loss of speed: fraction of the speed lost per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide|Speed") float DragRate = 0.12f;
	/** Constant deceleration (cm/s^2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide|Speed") float SlideFriction = 40.f;
	/** How much slopes speed up / slow down the slide (1 = full gravity). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide|Speed") float SlopeGain = 0.8f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide|Speed") float MaxSlideSpeed = 3000.f;
	/** Steering while sliding (degrees per second). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide|Speed") float TurnRate = 70.f;
	/** Speed lost per radian turned. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide|Speed") float TurnSpeedLoss = 0.10f;

	// ---- blending ----
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide|Blend") float EnterTime = 0.28f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide|Blend") float ExitTime = 0.35f;
	/** Time for friction / braking / acceleration to come back to normal after the slide (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide|Blend") float RecoverTime = 0.7f;

	// ---- body ----
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide|Pose") float SlideHalfHeight = 45.f;
	/** How far the body leans back at full slide (degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide|Pose") float LeanAngle = 68.f;
	/** Hip height of the mesh when standing / while sliding, above the floor (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide|Pose") float HipHeight = 90.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide|Pose") float SlideHipHeight = 38.f;
	/** Lean into the turns (degrees, max). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide|Pose") float MaxRoll = 14.f;
	/** Animation play rate while sliding (1 = unchanged): the run cycle fades to a near-frozen pose. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Slide|Pose") float AnimSlowdown = 0.2f;

private:

	enum class EState : uint8 { Idle, Sliding, Recovering };

	void StartSlide(ACharacter* Char, UCharacterMovementComponent* CMC, const FVector& Vel);
	void BeginRecover(ACharacter* Char);
	void Finish(ACharacter* Char, UCharacterMovementComponent* CMC);
	bool ApplyCapsule(ACharacter* Char, float Eased);
	void ApplyPose(ACharacter* Char, float Eased);

	EState State = EState::Idle;
	float Blend = 0.f;
	float Roll = 0.f;
	float Speed = 0.f;
	float Distance = 0.f;
	float RecoverT = 0.f;
	float TimeSinceAir = 10.f;
	float StandHalfHeight = 90.f;
	FVector Dir = FVector::ForwardVector;

	float OrigFriction = 8.f;
	float OrigBraking = 2048.f;
	float OrigAccel = 2048.f;

	TWeakObjectPtr<USkeletalMeshComponent> Mesh;
	FQuat BaseMeshRot = FQuat::Identity;
};
