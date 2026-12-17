// Wall run: run along a vertical wall for a short time, then jump off it.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ParkourWallRunComponent.generated.h"

class ACharacter;
class USkeletalMeshComponent;

/**
 * While airborne and moving fast alongside a tall vertical wall (and pushing forward),
 * the character sticks to it and runs along it, gravity suspended, then slowly sinks.
 * Jump (Space / pad A) = wall jump off the wall, keeping the run speed.
 * Scores "Wall Run" (+ distance bonus) and "Wall Run Jump" through UParkourScoreComponent.
 */
UCLASS(ClassGroup=(Parkour), meta=(BlueprintSpawnableComponent))
class SANDWALKER_API UParkourWallRunComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UParkourWallRunComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintPure, Category="Parkour|WallRun")
	bool IsWallRunning() const { return bRunning; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|WallRun") bool bEnabled = true;
	/** Horizontal speed needed to start (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|WallRun") float MinSpeed = 400.f;
	/** Longest possible wall run (s). Gravity fades back in during the run. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|WallRun") float MaxTime = 1.8f;
	/** Wall detection distance beyond the capsule radius (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|WallRun") float WallCheckDistance = 45.f;
	/** Small upward push at the start of the run (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|WallRun") float InitialUpSpeed = 220.f;
	/** Wall jump: speed away from the wall and upwards (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|WallRun") float JumpOffSpeed = 450.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|WallRun") float JumpOffUpSpeed = 550.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|WallRun") float Cooldown = 0.5f;
	/** Body lean towards the wall while running (degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|WallRun") float LeanAngle = 22.f;
	/** Require the player to push a direction to start (avoids accidental wall runs). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|WallRun") bool bRequireInput = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Debug") bool bDebugDraw = false;

private:

	bool TryStart(ACharacter* Char);
	void StopRun(ACharacter* Char, bool bJumped);
	void ApplyLean(float Alpha);
	bool FindWall(ACharacter* Char, const FVector& SideDir, FHitResult& OutHit) const;

	bool bRunning = false;
	float Elapsed = 0.f;
	float CooldownLeft = 0.f;
	float Speed = 0.f;
	float Distance = 0.f;
	float SavedGravityScale = 1.f;
	float LeanSign = 1.f;
	float CurLean = 0.f;
	FVector WallNormal = FVector::RightVector;
	FVector Tangent = FVector::ForwardVector;
	FVector LastLoc = FVector::ZeroVector;

	TWeakObjectPtr<USkeletalMeshComponent> Mesh;
	FVector BaseMeshLoc = FVector::ZeroVector;
	FQuat BaseMeshRot = FQuat::Identity;
};
