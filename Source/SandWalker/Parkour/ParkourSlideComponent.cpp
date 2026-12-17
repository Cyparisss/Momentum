#include "ParkourSlideComponent.h"
#include "ParkourSettings.h"
#include "ParkourScoreComponent.h"
#include "ParkourSlideVaultComponent.h"
#include "ParkourWallRunComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"

static float SmoothBlend(float B) { return B * B * (3.f - 2.f * B); }

UParkourSlideComponent::UParkourSlideComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
	SlideKey = EKeys::LeftControl;
	SlidePadKey = EKeys::Gamepad_LeftShoulder;
}

void UParkourSlideComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ACharacter* Char = Cast<ACharacter>(GetOwner());
	UCharacterMovementComponent* CMC = Char ? Char->GetCharacterMovement() : nullptr;
	if (!Char || !CMC || DeltaTime <= 0.f)
	{
		return;
	}

	const bool bGrounded = CMC->IsMovingOnGround();
	TimeSinceAir = bGrounded ? TimeSinceAir + DeltaTime : 0.f;
	const FVector Vel = CMC->Velocity;
	const float V = Vel.Size2D();

	const APlayerController* PC = Cast<APlayerController>(Char->GetController());
	const bool bLocal = PC && Char->IsLocallyControlled();
	const bool bHeld = bLocal && (PC->IsInputKeyDown(ParkourKey(this, EParkourAction::Slide, SlideKey)) || PC->IsInputKeyDown(SlidePadKey));
	const bool bPressed = bLocal && (PC->WasInputKeyJustPressed(ParkourKey(this, EParkourAction::Slide, SlideKey)) || PC->WasInputKeyJustPressed(SlidePadKey));

	// ---------- start (also chains again while the previous slide is still blending out) ----------
	if (State != EState::Sliding && bEnabled && bHeld && bGrounded && V >= MinEnterSpeed && (bPressed || TimeSinceAir < LandingGrace))
	{
		const UParkourSlideVaultComponent* Vault = Char->FindComponentByClass<UParkourSlideVaultComponent>();
		const UParkourWallRunComponent* Wall = Char->FindComponentByClass<UParkourWallRunComponent>();
		if (!(Vault && Vault->IsVaulting()) && !(Wall && Wall->IsWallRunning()))
		{
			StartSlide(Char, CMC, Vel);
		}
	}

	if (State == EState::Idle)
	{
		return;
	}

	float PrevBlend = Blend;

	if (State == EState::Sliding)
	{
		// something else pushed us faster (dash, ramp...): follow it instead of overwriting it
		if (V > Speed + 150.f)
		{
			Speed = V;
			Dir = Vel.GetSafeNormal2D();
		}

		if (!bHeld || !bGrounded || Speed < ExitSpeed)
		{
			BeginRecover(Char);
		}
		else
		{
			// gentle steering
			float TurnDelta = 0.f;
			const FVector In = Char->GetLastMovementInputVector();
			if (!In.IsNearlyZero() && FVector::DotProduct(In.GetSafeNormal2D(), Dir) > -0.2f)
			{
				const float Cur = Dir.Rotation().Yaw;
				const float New = FMath::FixedTurn(Cur, In.Rotation().Yaw, TurnRate * DeltaTime);
				TurnDelta = FMath::FindDeltaAngleDegrees(Cur, New);
				Dir = FRotator(0.f, New, 0.f).Vector();
			}
			Speed *= 1.f - TurnSpeedLoss * FMath::Abs(FMath::DegreesToRadians(TurnDelta));

			// very light drag: weight, but no brutal loss
			Speed = FMath::Max(0.f, Speed - (SlideFriction + DragRate * Speed) * DeltaTime);

			// slopes: downhill speeds up, uphill slows down
			const FFindFloorResult& Floor = CMC->CurrentFloor;
			if (Floor.IsWalkableFloor())
			{
				const FVector N = Floor.HitResult.ImpactNormal;
				const FVector G(0.f, 0.f, CMC->GetGravityZ());
				const FVector Along = G - N * FVector::DotProduct(G, N);
				Speed += FVector::DotProduct(Along, Dir) * SlopeGain * DeltaTime;
			}
			Speed = FMath::Clamp(Speed, 0.f, MaxSlideSpeed);

			FVector NewV = CMC->Velocity;
			NewV.X = Dir.X * Speed;
			NewV.Y = Dir.Y * Speed;
			CMC->Velocity = NewV;
			Char->SetActorRotation(FMath::RInterpTo(Char->GetActorRotation(), FRotator(0.f, Dir.Rotation().Yaw, 0.f), DeltaTime, 12.f));

			Distance += Speed * DeltaTime;
			Roll = FMath::FInterpTo(Roll, FMath::Clamp(-TurnDelta / DeltaTime * 0.2f, -MaxRoll, MaxRoll), DeltaTime, 8.f);
			Blend = FMath::Min(1.f, Blend + DeltaTime / FMath::Max(EnterTime, 0.05f));
		}
	}

	if (State == EState::Recovering)
	{
		RecoverT += DeltaTime;
		const float A = FMath::Clamp(RecoverT / FMath::Max(RecoverTime, 0.05f), 0.f, 1.f);
		CMC->GroundFriction = FMath::Lerp(0.f, OrigFriction, A);
		CMC->BrakingDecelerationWalking = FMath::Lerp(0.f, OrigBraking, A);
		CMC->MaxAcceleration = FMath::Lerp(0.f, OrigAccel, FMath::Clamp(RecoverT / 0.25f, 0.f, 1.f));
		Roll = FMath::FInterpTo(Roll, 0.f, DeltaTime, 8.f);
		Blend = FMath::Max(0.f, Blend - DeltaTime / FMath::Max(ExitTime, 0.05f));
	}

	// capsule + body follow the blend; if there is no room to stand up, stay low
	if (!ApplyCapsule(Char, SmoothBlend(Blend)))
	{
		Blend = PrevBlend;
	}
	ApplyPose(Char, SmoothBlend(Blend));

	if (State == EState::Recovering && Blend <= 0.f && RecoverT >= RecoverTime)
	{
		Finish(Char, CMC);
	}
}

void UParkourSlideComponent::StartSlide(ACharacter* Char, UCharacterMovementComponent* CMC, const FVector& Vel)
{
	const bool bFromIdle = (State == EState::Idle);
	if (bFromIdle)
	{
		OrigFriction = CMC->GroundFriction;
		OrigBraking = CMC->BrakingDecelerationWalking;
		OrigAccel = CMC->MaxAcceleration;
		Mesh = Char->GetMesh();
		if (Mesh.IsValid())
		{
			BaseMeshRot = Mesh->GetRelativeRotation().Quaternion();
		}
		StandHalfHeight = Char->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
		Blend = 0.f;
		Roll = 0.f;
		Distance = 0.f;
	}

	State = EState::Sliding;
	RecoverT = 0.f;
	Speed = Vel.Size2D();
	Dir = Vel.GetSafeNormal2D();

	// the engine must not eat the speed any more: we drive it (see Tick)
	CMC->GroundFriction = 0.f;
	CMC->BrakingDecelerationWalking = 0.f;
	CMC->MaxAcceleration = 0.f;

	if (bFromIdle)
	{
		if (UParkourScoreComponent* Score = Char->FindComponentByClass<UParkourScoreComponent>())
		{
			Score->RegisterTrick(FName(TEXT("Slide")), 100);
		}
	}
}

void UParkourSlideComponent::BeginRecover(ACharacter* Char)
{
	State = EState::Recovering;
	RecoverT = 0.f;
	if (UParkourScoreComponent* Score = Char->FindComponentByClass<UParkourScoreComponent>())
	{
		if (const int32 Bonus = FMath::FloorToInt(Distance / 400.f))
		{
			Score->RegisterTrick(FName(TEXT("Slide Distance")), 50 * Bonus);
		}
	}
	Distance = 0.f;
}

void UParkourSlideComponent::Finish(ACharacter* Char, UCharacterMovementComponent* CMC)
{
	CMC->GroundFriction = OrigFriction;
	CMC->BrakingDecelerationWalking = OrigBraking;
	CMC->MaxAcceleration = OrigAccel;
	if (USkeletalMeshComponent* M = Mesh.Get())
	{
		M->GlobalAnimRateScale = 1.f;
	}
	State = EState::Idle;
	Blend = 0.f;
}

bool UParkourSlideComponent::ApplyCapsule(ACharacter* Char, float Eased)
{
	UCapsuleComponent* Cap = Char->GetCapsuleComponent();
	const float Target = FMath::Lerp(StandHalfHeight, SlideHalfHeight, Eased);
	const float Cur = Cap->GetUnscaledCapsuleHalfHeight();
	const float Delta = Target - Cur;
	if (FMath::Abs(Delta) < 0.05f)
	{
		return true;
	}
	if (Delta > 0.f) // standing up: only if there is room above
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(ParkourSlideStand), false, Char);
		const FVector C = Char->GetActorLocation() + FVector(0.f, 0.f, Delta);
		if (GetWorld()->OverlapBlockingTestByChannel(C, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Cap->GetUnscaledCapsuleRadius(), FMath::Max(Target - 3.f, 1.f)), Params))
		{
			return false;
		}
	}
	Cap->SetCapsuleHalfHeight(Target, false);
	// keep the feet on the floor: the centre moves by the same amount
	Char->AddActorWorldOffset(FVector(0.f, 0.f, Delta), false, nullptr, ETeleportType::TeleportPhysics);
	return true;
}

void UParkourSlideComponent::ApplyPose(ACharacter* Char, float Eased)
{
	USkeletalMeshComponent* M = Mesh.Get();
	if (!M)
	{
		return;
	}
	const float HH = Char->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
	// a bit more lean when fast
	const float Lean = LeanAngle * Eased * (0.85f + 0.15f * FMath::Clamp(Speed / 1200.f, 0.f, 1.f));
	const FQuat Q = FQuat(FVector::RightVector, -FMath::DegreesToRadians(Lean)) * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Roll * Eased));

	// the mesh rotates around its hips, and the hips come down towards the floor
	const FVector Feet(0.f, 0.f, -HH);
	const FVector HipOld = Feet + FVector(0.f, 0.f, HipHeight);
	const FVector HipNew = Feet + FVector(0.f, 0.f, FMath::Lerp(HipHeight, SlideHipHeight, Eased));
	M->SetRelativeLocationAndRotation(HipNew + Q.RotateVector(Feet - HipOld), Q * BaseMeshRot);
	M->GlobalAnimRateScale = FMath::Lerp(1.f, AnimSlowdown, Eased);
}
