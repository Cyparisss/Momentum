// Slide vault: slide feet-first across a low, deep obstacle while keeping the run speed.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ParkourSlideVaultComponent.generated.h"

class ACharacter;
class UAnimSequenceBase;
class USkeletalMeshComponent;

/**
 * Running (on the ground) towards a low obstacle whose top is deep enough, the character
 * automatically slides over it, lying back, feet first, then keeps its speed on the other side.
 * Scores "Slide Vault" (more points when fast) through UParkourScoreComponent.
 * Without an animation asset the pose is purely procedural (the mesh is tilted around the hips).
 */
UCLASS(ClassGroup=(Parkour), meta=(BlueprintSpawnableComponent))
class SANDWALKER_API UParkourSlideVaultComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UParkourSlideVaultComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintPure, Category="Parkour|SlideVault")
	bool IsVaulting() const { return State != EState::Idle && State != EState::Exit; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|SlideVault") bool bEnabled = true;
	/** Ground speed needed to slide (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|SlideVault") float MinSpeed = 350.f;
	/** Obstacle height range (cm above the floor). Below the min the character just steps up. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|SlideVault") float MinObstacleHeight = 55.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|SlideVault") float MaxObstacleHeight = 120.f;
	/** The top of the obstacle must be at least this deep (cm): "deep enough ledge". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|SlideVault") float MinDepth = 70.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|SlideVault") float MaxDepth = 500.f;
	/** Free height needed above the top surface for the body to pass (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|SlideVault") float HeadClearance = 60.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|SlideVault") float Cooldown = 0.4f;
	/** Minimum speed used for the slide and the exit (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|SlideVault") float MinSlideSpeed = 400.f;

	// pose
	/** How far the body leans back, in degrees (90 = lying flat). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|SlideVault|Pose") float LeanAngle = 78.f;
	/** Hip height of the mesh above its feet (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|SlideVault|Pose") float HipHeight = 90.f;
	/** Hip height above the obstacle while sliding (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|SlideVault|Pose") float SlideHipHeight = 28.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|SlideVault|Pose") float ExitDuration = 0.18f;
	/** Optional looping pose/clip played on the mesh while sliding (e.g. a seated / lying pose). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|SlideVault|Pose") TObjectPtr<UAnimSequenceBase> SlideAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Debug") bool bDebugDraw = false;

private:

	enum class EState : uint8 { Idle, Entry, Slide, Exit };

	bool TryStart(ACharacter* Char);
	void ApplyPose(float Lean01);
	void BeginExit(ACharacter* Char);
	void EndExit(ACharacter* Char);

	EState State = EState::Idle;
	float Elapsed = 0.f;
	float EntryDuration = 0.15f;
	float SlideDuration = 0.4f;
	float Cooldown_ = 0.f;
	float Speed = 0.f;
	float HalfHeight = 90.f;
	float TopZ = 0.f;
	FVector Dir = FVector::ForwardVector;
	FVector StartLoc = FVector::ZeroVector;
	FVector EntryLoc = FVector::ZeroVector;
	FVector ExitLoc = FVector::ZeroVector;

	TWeakObjectPtr<USkeletalMeshComponent> Mesh;
	FVector BaseMeshLoc = FVector::ZeroVector;
	FQuat BaseMeshRot = FQuat::Identity;
	bool bPlayingAnim = false;
};
