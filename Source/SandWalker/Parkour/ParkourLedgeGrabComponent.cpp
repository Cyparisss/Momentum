#include "ParkourLedgeGrabComponent.h"
#include "ParkourScoreComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"

UParkourLedgeGrabComponent::UParkourLedgeGrabComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UParkourLedgeGrabComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ACharacter* Char = Cast<ACharacter>(GetOwner());
	if (!Char || !bEnabled || DeltaTime <= 0.f)
	{
		return;
	}

	if (State == EState::Idle)
	{
		Cooldown = FMath::Max(0.f, Cooldown - DeltaTime);
		if (Cooldown <= 0.f)
		{
			TryStartGrab(Char, DeltaTime);
		}
	}
	else
	{
		TickGrab(Char, DeltaTime);
	}
}

bool UParkourLedgeGrabComponent::TryStartGrab(ACharacter* Char, float DeltaTime)
{
	UCharacterMovementComponent* CMC = Char->GetCharacterMovement();
	UWorld* World = GetWorld();
	if (!CMC || !World || !CMC->IsFalling())
	{
		return false;
	}

	// not in the middle of a flip: the player must finish it first
	if (const UParkourScoreComponent* Score = Char->FindComponentByClass<UParkourScoreComponent>())
	{
		if (Score->IsTrickActive())
		{
			return false;
		}
	}

	const FVector Vel = CMC->Velocity;
	const float Speed = Vel.Size2D();
	if ((MinApproachSpeed > 0.f && Speed < MinApproachSpeed) || Vel.Z > MaxRiseSpeed)
	{
		return false;
	}
	// almost no horizontal speed (falling straight down): use where the character is facing
	const FVector Dir = Speed > 20.f ? Vel.GetSafeNormal2D() : Char->GetActorForwardVector().GetSafeNormal2D();

	const UCapsuleComponent* Capsule = Char->GetCapsuleComponent();
	const float R = Capsule->GetScaledCapsuleRadius();
	const float HH = Capsule->GetScaledCapsuleHalfHeight();
	const FVector Loc = Char->GetActorLocation();

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ParkourLedge), false, Char);
	const float Reach = R + WallCheckDistance + Speed * 0.05f;

	// 1) wall in front, at torso height
	FHitResult Wall;
	const FVector TorsoStart = Loc + FVector(0.f, 0.f, HH * 0.2f);
	if (!World->LineTraceSingleByChannel(Wall, TorsoStart, TorsoStart + Dir * Reach, ECC_Visibility, Params))
	{
		return false;
	}
	const FVector N = Wall.ImpactNormal.GetSafeNormal2D();
	if (FMath::Abs(Wall.ImpactNormal.Z) > 0.35f || FVector::DotProduct(Dir, -N) < 0.3f)
	{
		return false;
	}

	// 2) the top of that wall must be within reach of the hands
	const FVector Probe = Wall.ImpactPoint - N * 12.f;
	const float TopStartZ = Loc.Z + HH + MaxLedgeAboveHead;
	const float TopEndZ = Loc.Z + HH - MaxLedgeBelowHead;
	FHitResult Top;
	if (!World->LineTraceSingleByChannel(Top, FVector(Probe.X, Probe.Y, TopStartZ), FVector(Probe.X, Probe.Y, TopEndZ), ECC_Visibility, Params)
		|| Top.bStartPenetrating || Top.ImpactNormal.Z < 0.7f)
	{
		return false;
	}
	const float TopZ = Top.ImpactPoint.Z;

	// 3) room to stand on top
	const FVector Target(Wall.ImpactPoint.X - N.X * (R + 8.f), Wall.ImpactPoint.Y - N.Y * (R + 8.f), TopZ + HH + 4.f);
	if (World->OverlapBlockingTestByChannel(Target, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeCapsule(R, HH - 3.f), Params))
	{
		return false;
	}

	// ---- go ----
	State = EState::Catch;
	Elapsed = 0.f;
	PreSpeed = Speed;
	LaunchDir = Dir;
	StartLoc = Loc;
	HangLoc = FVector(Wall.ImpactPoint.X + N.X * (R + 2.f), Wall.ImpactPoint.Y + N.Y * (R + 2.f), TopZ - HH - 20.f);
	TargetLoc = Target;

	const float SpeedAlpha = FMath::Clamp((Speed - SlowSpeed) / FMath::Max(1.f, FastSpeed - SlowSpeed), 0.f, 1.f);
	CatchDuration = FMath::Lerp(0.12f, 0.04f, SpeedAlpha);
	ClimbDuration = FMath::Lerp(SlowClimbDuration, FastClimbDuration, SpeedAlpha);

	CMC->StopMovementImmediately();
	CMC->SetMovementMode(MOVE_None);
	Char->SetActorRotation(FRotator(0.f, (-N).Rotation().Yaw, 0.f));

	// animation: different montage when fast, and its play rate fits the climb duration
	// The clip is played straight on the mesh (single node mode), so it shows whatever the AnimBP slots are.
	UAnimMontage* Montage = (Speed >= FastAnimSpeedThreshold && FastMontage) ? FastMontage.Get() : SlowMontage.Get();
	if (Montage && Char->GetMesh())
	{
		const float Total = CatchDuration + ClimbDuration;
		UAnimSequenceBase* Seq = nullptr;
		if (Montage->SlotAnimTracks.Num() > 0 && Montage->SlotAnimTracks[0].AnimTrack.AnimSegments.Num() > 0)
		{
			Seq = Montage->SlotAnimTracks[0].AnimTrack.AnimSegments[0].GetAnimReference();
		}
		if (Seq)
		{
			Char->GetMesh()->PlayAnimation(Seq, false);
			Char->GetMesh()->SetPlayRate(FMath::Clamp(Seq->GetPlayLength() / Total, 0.3f, 10.f));
			ActiveMontage = Montage;
		}
	}

	if (UParkourScoreComponent* Score = Char->FindComponentByClass<UParkourScoreComponent>())
	{
		Score->RegisterTrick(FName(TEXT("Ledge Grab")), 100 + FMath::RoundToInt(300.f * SpeedAlpha));
	}

	if (bDebugDraw)
	{
		DrawDebugSphere(World, Target, 12.f, 8, FColor::Green, false, 2.f);
		DrawDebugSphere(World, HangLoc, 12.f, 8, FColor::Yellow, false, 2.f);
	}
	return true;
}

void UParkourLedgeGrabComponent::TickGrab(ACharacter* Char, float DeltaTime)
{
	Elapsed += DeltaTime;
	FVector NewLoc;

	if (Elapsed < CatchDuration)
	{
		const float A = FMath::InterpEaseInOut(0.f, 1.f, Elapsed / FMath::Max(CatchDuration, 0.01f), 2.f);
		NewLoc = FMath::Lerp(StartLoc, HangLoc, A);
	}
	else
	{
		State = EState::Climb;
		const float T = FMath::Clamp((Elapsed - CatchDuration) / FMath::Max(ClimbDuration, 0.05f), 0.f, 1.f);
		// up first, then forward over the edge
		const float Z = FMath::InterpEaseOut(HangLoc.Z, TargetLoc.Z, T, 2.f);
		const FVector2D XY = FMath::Lerp(FVector2D(HangLoc.X, HangLoc.Y), FVector2D(TargetLoc.X, TargetLoc.Y), FMath::InterpEaseIn(0.f, 1.f, T, 2.f));
		NewLoc = FVector(XY.X, XY.Y, Z);
	}

	Char->SetActorLocation(NewLoc, false, nullptr, ETeleportType::TeleportPhysics);

	if (Elapsed >= CatchDuration + ClimbDuration)
	{
		FinishGrab(Char);
	}
}

void UParkourLedgeGrabComponent::FinishGrab(ACharacter* Char)
{
	State = EState::Idle;
	Cooldown = GrabCooldown;

	if (ActiveMontage.IsValid() && Char->GetMesh())
	{
		// back to the Animation Blueprint
		USkeletalMeshComponent* Mesh = Char->GetMesh();
		Mesh->SetPlayRate(1.f);
		Mesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		Mesh->SetAnimInstanceClass(Mesh->GetAnimClass());
	}
	ActiveMontage.Reset();

	if (UCharacterMovementComponent* CMC = Char->GetCharacterMovement())
	{
		CMC->SetMovementMode(MOVE_Falling);
		CMC->Velocity = LaunchDir * FMath::Max(PreSpeed, SlowSpeed) + FVector(0.f, 0.f, LaunchUpSpeed); // same speed as before the grab (at least a step forward)
	}
	Char->SetActorRotation(FRotator(0.f, LaunchDir.Rotation().Yaw, 0.f));
}
