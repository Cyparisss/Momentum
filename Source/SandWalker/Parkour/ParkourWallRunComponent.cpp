#include "ParkourWallRunComponent.h"
#include "ParkourSettings.h"
#include "ParkourScoreComponent.h"
#include "ParkourSlideComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "InputCoreTypes.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"

UParkourWallRunComponent::UParkourWallRunComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

bool UParkourWallRunComponent::FindWall(ACharacter* Char, const FVector& SideDir, FHitResult& OutHit) const
{
	UWorld* World = GetWorld();
	const UCapsuleComponent* Capsule = Char->GetCapsuleComponent();
	const float R = Capsule->GetScaledCapsuleRadius();
	const float Reach = R + WallCheckDistance;
	const FVector Loc = Char->GetActorLocation();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ParkourWallRun), false, Char);

	// three traces (low / mid / high): the wall must be tall enough and flat
	FHitResult Hits[3];
	const float Heights[3] = { -60.f, 0.f, 60.f };
	for (int32 i = 0; i < 3; ++i)
	{
		const FVector S = Loc + FVector(0.f, 0.f, Heights[i]);
		if (!World->LineTraceSingleByChannel(Hits[i], S, S + SideDir * Reach, ECC_Visibility, Params))
		{
			return false;
		}
		if (FMath::Abs(Hits[i].ImpactNormal.Z) > 0.25f)
		{
			return false;
		}
	}
	OutHit = Hits[1];
	return true;
}

bool UParkourWallRunComponent::TryStart(ACharacter* Char)
{
	UCharacterMovementComponent* CMC = Char->GetCharacterMovement();
	if (!CMC || !CMC->IsFalling())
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
	if (const UParkourScoreComponent* Score = Char->FindComponentByClass<UParkourScoreComponent>())
	{
		if (Score->IsTrickActive())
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
	const FVector Dir = Vel.GetSafeNormal2D();
	if (bRequireInput && FVector::DotProduct(CMC->GetCurrentAcceleration().GetSafeNormal2D(), Dir) < 0.3f)
	{
		return false;
	}

	const FVector RightSide = FVector::CrossProduct(FVector::UpVector, Dir); // +1 = right of the movement
	for (const float Sign : { 1.f, -1.f })
	{
		FHitResult Hit;
		if (!FindWall(Char, RightSide * Sign, Hit))
		{
			continue;
		}
		const FVector N = Hit.ImpactNormal.GetSafeNormal2D();
		// moving along the wall, not straight into it
		if (FMath::Abs(FVector::DotProduct(Dir, N)) > 0.55f)
		{
			continue;
		}

		// already blocked ahead: no wall run
		{
			const FVector T0 = FVector::VectorPlaneProject(Dir, N).GetSafeNormal();
			const float R0 = Char->GetCapsuleComponent()->GetScaledCapsuleRadius();
			FCollisionQueryParams P(SCENE_QUERY_STAT(ParkourWallRunStart), false, Char);
			FHitResult Front;
			if (GetWorld()->LineTraceSingleByChannel(Front, Char->GetActorLocation(), Char->GetActorLocation() + T0 * (R0 + 60.f), ECC_Visibility, P)
				&& FVector::DotProduct(Front.ImpactNormal, T0) < -0.3f)
			{
				continue;
			}
		}

		bRunning = true;
		Elapsed = 0.f;
		Distance = 0.f;
		Speed = FMath::Max(V, MinSpeed);
		WallNormal = N;
		Tangent = FVector::VectorPlaneProject(Dir, N).GetSafeNormal();
		LeanSign = Sign;
		CurLean = 0.f;
		LastLoc = Char->GetActorLocation();
		SavedGravityScale = CMC->GravityScale;
		CMC->GravityScale = 0.f;
		CMC->Velocity = Tangent * Speed + FVector(0.f, 0.f, InitialUpSpeed);

		Mesh = Char->GetMesh();
		if (Mesh.IsValid())
		{
			BaseMeshLoc = Mesh->GetRelativeLocation();
			BaseMeshRot = Mesh->GetRelativeRotation().Quaternion();
		}
		if (UParkourScoreComponent* Score = Char->FindComponentByClass<UParkourScoreComponent>())
		{
			Score->RegisterTrick(FName(TEXT("Wall Run")), 200);
		}
		return true;
	}
	return false;
}

void UParkourWallRunComponent::ApplyLean(float Alpha)
{
	USkeletalMeshComponent* M = Mesh.Get();
	if (!M)
	{
		return;
	}
	// roll around the forward axis, around the capsule centre: head away from the wall, feet towards it
	const FQuat Q(FVector::ForwardVector, FMath::DegreesToRadians(LeanAngle * LeanSign * Alpha));
	M->SetRelativeLocationAndRotation(Q.RotateVector(BaseMeshLoc), Q * BaseMeshRot);
}

void UParkourWallRunComponent::StopRun(ACharacter* Char, bool bJumped)
{
	UCharacterMovementComponent* CMC = Char->GetCharacterMovement();
	bRunning = false;
	CooldownLeft = Cooldown;
	if (CMC)
	{
		CMC->GravityScale = SavedGravityScale;
		if (bJumped)
		{
			CMC->Velocity = Tangent * Speed + WallNormal * JumpOffSpeed + FVector(0.f, 0.f, JumpOffUpSpeed);
		}
	}
	if (USkeletalMeshComponent* M = Mesh.Get())
	{
		M->SetRelativeLocationAndRotation(BaseMeshLoc, BaseMeshRot);
	}
	if (UParkourScoreComponent* Score = Char->FindComponentByClass<UParkourScoreComponent>())
	{
		if (const int32 Bonus = FMath::FloorToInt(Distance / 150.f))
		{
			Score->RegisterTrick(FName(TEXT("Wall Run Distance")), 50 * Bonus);
		}
		if (bJumped)
		{
			Score->RegisterTrick(FName(TEXT("Wall Run Jump")), 150);
		}
	}
}

void UParkourWallRunComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ACharacter* Char = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* CMC = Char ? Char->GetCharacterMovement() : nullptr;
	if (!Char || !CMC || DeltaTime <= 0.f)
	{
		return;
	}

	if (!bRunning)
	{
		CooldownLeft = FMath::Max(0.f, CooldownLeft - DeltaTime);
		if (bEnabled && CooldownLeft <= 0.f)
		{
			TryStart(Char);
		}
		return;
	}

	Elapsed += DeltaTime;
	const FVector Loc = Char->GetActorLocation();
	Distance += FVector::Dist2D(Loc, LastLoc);
	LastLoc = Loc;

	// ---- jump off the wall ----
	if (const APlayerController* PC = Cast<APlayerController>(Char->GetController()))
	{
		if (PC->WasInputKeyJustPressed(ParkourKey(this, EParkourAction::Jump, EKeys::SpaceBar)) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom))
		{
			StopRun(Char, true);
			return;
		}
	}

	// ---- is the wall still there ? ----
	FHitResult Hit;
	const bool bWall = FindWall(Char, -WallNormal, Hit);
	const UParkourScoreComponent* Score = Char->FindComponentByClass<UParkourScoreComponent>();
	if (!bWall || Elapsed >= MaxTime || CMC->IsMovingOnGround() || (Score && Score->IsTrickActive()) || Speed < 200.f)
	{
		StopRun(Char, false);
		return;
	}

	// something blocks the way ahead (corner, other wall...): the player drops
	{
		const float R0 = Char->GetCapsuleComponent()->GetScaledCapsuleRadius();
		const float Ahead = R0 + 25.f + Speed * 0.08f;
		FCollisionQueryParams P(SCENE_QUERY_STAT(ParkourWallRunAhead), false, Char);
		bool bBlocked = false;
		for (const float H : { -50.f, 0.f, 60.f })
		{
			FHitResult Front;
			const FVector S = Loc + FVector(0.f, 0.f, H);
			if (GetWorld()->LineTraceSingleByChannel(Front, S, S + Tangent * Ahead, ECC_Visibility, P)
				&& FVector::DotProduct(Front.ImpactNormal, Tangent) < -0.3f)
			{
				bBlocked = true;
				break;
			}
		}
		if (bBlocked)
		{
			StopRun(Char, false);
			CMC->Velocity = WallNormal * 120.f; // lose the run, slide off the wall and fall
			return;
		}
	}

	// follow the wall (works on slightly curved walls)
	WallNormal = Hit.ImpactNormal.GetSafeNormal2D();
	Tangent = FVector::VectorPlaneProject(Tangent, WallNormal).GetSafeNormal();
	Speed = FMath::Max(250.f, Speed * (1.f - 0.12f * DeltaTime)); // slight energy loss

	const float R = Char->GetCapsuleComponent()->GetScaledCapsuleRadius();
	const float Gap = Hit.Distance - (R + 3.f);                   // >0 : too far from the wall
	const float StickSpeed = FMath::Clamp(Gap * 10.f, -80.f, 200.f);
	const float Fade = FMath::Clamp(Elapsed / MaxTime, 0.f, 1.f);
	const float UpSpeed = FMath::Lerp(InitialUpSpeed * 0.6f, -140.f, Fade * Fade);

	CMC->Velocity = Tangent * Speed - WallNormal * StickSpeed + FVector(0.f, 0.f, UpSpeed);
	Char->SetActorRotation(FMath::RInterpTo(Char->GetActorRotation(), FRotator(0.f, Tangent.Rotation().Yaw, 0.f), DeltaTime, 14.f));

	CurLean = FMath::FInterpTo(CurLean, 1.f, DeltaTime, 10.f);
	ApplyLean(CurLean);

	if (bDebugDraw)
	{
		DrawDebugLine(GetWorld(), Loc, Loc - WallNormal * 100.f, FColor::Cyan, false, 0.05f);
	}
}
