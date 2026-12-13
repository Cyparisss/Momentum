#include "ParkourSlideVaultComponent.h"
#include "ParkourScoreComponent.h"
#include "ParkourSlideComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"

UParkourSlideVaultComponent::UParkourSlideVaultComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UParkourSlideVaultComponent::ApplyPose(float Lean01)
{
	USkeletalMeshComponent* M = Mesh.Get();
	if (!M)
	{
		return;
	}
	// rotate the mesh backwards around the hips (capsule space): head back, feet forward
	const FQuat Q(FVector::RightVector, -FMath::DegreesToRadians(LeanAngle * FMath::Clamp(Lean01, 0.f, 1.f)));
	const FVector Pivot(0.f, 0.f, -HalfHeight + HipHeight);
	M->SetRelativeLocationAndRotation(Pivot + Q.RotateVector(BaseMeshLoc - Pivot), Q * BaseMeshRot);
}

void UParkourSlideVaultComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ACharacter* Char = Cast<ACharacter>(GetOwner());
	if (!Char || DeltaTime <= 0.f)
	{
		return;
	}

	switch (State)
	{
	case EState::Idle:
		Cooldown_ = FMath::Max(0.f, Cooldown_ - DeltaTime);
		if (bEnabled && Cooldown_ <= 0.f)
		{
			TryStart(Char);
		}
		break;

	case EState::Entry:
	{
		Elapsed += DeltaTime;
		const float T = FMath::Clamp(Elapsed / FMath::Max(EntryDuration, 0.02f), 0.f, 1.f);
		const float E = FMath::InterpEaseInOut(0.f, 1.f, T, 2.f);
		Char->SetActorLocation(FMath::Lerp(StartLoc, EntryLoc, E), false, nullptr, ETeleportType::TeleportPhysics);
		ApplyPose(E);
		if (T >= 1.f)
		{
			State = EState::Slide;
			Elapsed = 0.f;
		}
		break;
	}

	case EState::Slide:
	{
		Elapsed += DeltaTime;
		const float T = FMath::Clamp(Elapsed / FMath::Max(SlideDuration, 0.05f), 0.f, 1.f);
		Char->SetActorLocation(FMath::Lerp(EntryLoc, ExitLoc, T), false, nullptr, ETeleportType::TeleportPhysics);
		ApplyPose(1.f);
		if (T >= 1.f)
		{
			BeginExit(Char);
		}
		break;
	}

	case EState::Exit:
	{
		// MOMENTUM: for a short while after the slide the horizontal speed is not allowed to drop
		// (ground friction / braking would otherwise stop the player dead). It fades out slowly.
		const float MomentumTime = 1.0f;
		const float MomentumFade = 0.85f; // keeps this fraction of the speed at the end of the window

		Elapsed += DeltaTime;
		const float T = FMath::Clamp(Elapsed / FMath::Max(ExitDuration, 0.02f), 0.f, 1.f);
		ApplyPose(1.f - FMath::InterpEaseOut(0.f, 1.f, T, 2.f));

		if (UCharacterMovementComponent* CMC = Char->GetCharacterMovement())
		{
			const float Target = FMath::Max(Speed, MinSlideSpeed) * FMath::Lerp(1.f, MomentumFade, FMath::Clamp(Elapsed / MomentumTime, 0.f, 1.f));
			// Momentum only applies in the air or while the player is pushing a direction. Standing still on the
			// ground (no input) = normal friction, so the character never "skates" on the spot.
			const bool bHasInput = !CMC->GetCurrentAcceleration().IsNearlyZero();
			if (!CMC->IsFalling() && !bHasInput)
			{
				if (Elapsed > ExitDuration)
				{
					EndExit(Char);
				}
				break;
			}
			const FVector2D Horiz(CMC->Velocity.X, CMC->Velocity.Y);
			const float Cur = Horiz.Size();
			// follow the player's steering if there is any, otherwise keep going straight
			const FVector2D Heading = Cur > 50.f ? Horiz / Cur : FVector2D(Dir.X, Dir.Y);
			if (Cur < Target)
			{
				CMC->Velocity.X = Heading.X * Target;
				CMC->Velocity.Y = Heading.Y * Target;
			}
		}

		if (Elapsed >= FMath::Max(ExitDuration, MomentumTime))
		{
			EndExit(Char);
		}
		break;
	}
	}
}

bool UParkourSlideVaultComponent::TryStart(ACharacter* Char)
{
	UCharacterMovementComponent* CMC = Char->GetCharacterMovement();
	UWorld* World = GetWorld();
	if (!CMC || !World || !CMC->IsMovingOnGround())
	{
		return false;
	}
	if (const UParkourSlideComponent* Slide = Char->FindComponentByClass<UParkourSlideComponent>())
	{
		if (Slide->IsSlideActive())
		{
			return false;
		}
	}

	const FVector Vel = CMC->Velocity;
	const float V = Vel.Size2D();
	if (V < MinSpeed)
	{
		return false;
	}
	const FVector D = Vel.GetSafeNormal2D();

	const UCapsuleComponent* Capsule = Char->GetCapsuleComponent();
	const float R = Capsule->GetScaledCapsuleRadius();
	const float HH = Capsule->GetScaledCapsuleHalfHeight();
	const FVector Loc = Char->GetActorLocation();
	const float FloorZ = Loc.Z - HH;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ParkourSlide), false, Char);

	// 1) obstacle in front, at knee height
	const float Reach = R + 45.f + V * 0.10f;
	const FVector KneeStart(Loc.X, Loc.Y, FloorZ + MinObstacleHeight * 0.5f);
	FHitResult Wall;
	if (!World->LineTraceSingleByChannel(Wall, KneeStart, KneeStart + D * Reach, ECC_Visibility, Params))
	{
		return false;
	}
	const FVector N = Wall.ImpactNormal.GetSafeNormal2D();
	if (FMath::Abs(Wall.ImpactNormal.Z) > 0.35f || FVector::DotProduct(D, -N) < 0.5f)
	{
		return false;
	}

	// 2) its top must be in the allowed height range
	const FVector Probe = Wall.ImpactPoint - N * 12.f;
	FHitResult Top;
	if (!World->LineTraceSingleByChannel(Top, FVector(Probe.X, Probe.Y, FloorZ + MaxObstacleHeight + 20.f), FVector(Probe.X, Probe.Y, FloorZ + MinObstacleHeight - 10.f), ECC_Visibility, Params)
		|| Top.bStartPenetrating || Top.ImpactNormal.Z < 0.7f)
	{
		return false;
	}
	const float TZ = Top.ImpactPoint.Z;
	if (TZ - FloorZ < MinObstacleHeight || TZ - FloorZ > MaxObstacleHeight)
	{
		return false;
	}

	// 3) depth of the flat top, with room above it for the body
	const float Step = 25.f;
	float Depth = 0.f;
	FVector Prev = FVector(Probe.X, Probe.Y, TZ);
	for (int32 i = 1; i * Step <= MaxDepth; ++i)
	{
		const FVector P = Probe - N * (i * Step);
		FHitResult Ground;
		const bool bGround = World->LineTraceSingleByChannel(Ground, FVector(P.X, P.Y, TZ + 30.f), FVector(P.X, P.Y, TZ - 25.f), ECC_Visibility, Params);
		if (!bGround || Ground.bStartPenetrating || Ground.ImpactNormal.Z < 0.7f || FMath::Abs(Ground.ImpactPoint.Z - TZ) > 12.f)
		{
			break;
		}
		FHitResult Ceil;
		if (World->LineTraceSingleByChannel(Ceil, FVector(Prev.X, Prev.Y, TZ + HeadClearance), FVector(P.X, P.Y, TZ + HeadClearance), ECC_Visibility, Params))
		{
			break;
		}
		Depth = i * Step;
		Prev = P;
	}
	if (Depth < MinDepth)
	{
		return false;
	}

	// ---- go ----
	Mesh = Char->GetMesh();
	if (!Mesh.IsValid())
	{
		return false;
	}
	Dir = D;
	Speed = V;
	HalfHeight = HH;
	TopZ = TZ;
	StartLoc = Loc;
	const float SlideZ = TZ + SlideHipHeight + HH - HipHeight;
	const FVector Edge(Probe.X, Probe.Y, 0.f);
	EntryLoc = FVector(Edge.X - N.X * 8.f, Edge.Y - N.Y * 8.f, SlideZ);
	const FVector Far = Probe - N * (Depth - 5.f);
	ExitLoc = FVector(Far.X, Far.Y, SlideZ);

	const float SlideSpeed = FMath::Max(V, MinSlideSpeed);
	EntryDuration = FMath::Clamp(FVector::Dist2D(StartLoc, EntryLoc) / SlideSpeed, 0.08f, 0.4f);
	SlideDuration = FMath::Clamp(FVector::Dist2D(EntryLoc, ExitLoc) / SlideSpeed, 0.15f, 1.5f);
	Elapsed = 0.f;

	BaseMeshLoc = Mesh->GetRelativeLocation();
	BaseMeshRot = Mesh->GetRelativeRotation().Quaternion();

	CMC->StopMovementImmediately();
	CMC->SetMovementMode(MOVE_None);
	Char->SetActorRotation(FRotator(0.f, (-N).Rotation().Yaw, 0.f));

	if (SlideAnim)
	{
		Mesh->PlayAnimation(SlideAnim, true);
		bPlayingAnim = true;
	}

	if (UParkourScoreComponent* Score = Char->FindComponentByClass<UParkourScoreComponent>())
	{
		Score->RegisterTrick(FName(TEXT("Slide Vault")), 150 + FMath::RoundToInt(250.f * FMath::Clamp((V - 350.f) / 1200.f, 0.f, 1.f)));
	}

	State = EState::Entry;
	if (bDebugDraw)
	{
		DrawDebugSphere(World, EntryLoc, 12.f, 8, FColor::Yellow, false, 2.f);
		DrawDebugSphere(World, ExitLoc, 12.f, 8, FColor::Green, false, 2.f);
	}
	return true;
}

void UParkourSlideVaultComponent::BeginExit(ACharacter* Char)
{
	// stand up above the far end of the obstacle and keep the speed
	Char->SetActorLocation(FVector(ExitLoc.X, ExitLoc.Y, TopZ + HalfHeight + 3.f), false, nullptr, ETeleportType::TeleportPhysics);
	Char->SetActorRotation(FRotator(0.f, Dir.Rotation().Yaw, 0.f));
	if (UCharacterMovementComponent* CMC = Char->GetCharacterMovement())
	{
		CMC->SetMovementMode(MOVE_Falling);
		CMC->Velocity = Dir * FMath::Max(Speed, MinSlideSpeed);
	}
	if (bPlayingAnim && Mesh.IsValid())
	{
		Mesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		Mesh->SetAnimInstanceClass(Mesh->GetAnimClass());
		bPlayingAnim = false;
	}
	State = EState::Exit;
	Elapsed = 0.f;
}

void UParkourSlideVaultComponent::EndExit(ACharacter* Char)
{
	if (USkeletalMeshComponent* M = Mesh.Get())
	{
		M->SetRelativeLocationAndRotation(BaseMeshLoc, BaseMeshRot);
	}
	State = EState::Idle;
	Cooldown_ = Cooldown;
}
