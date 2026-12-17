#include "ParkourScoreComponent.h"
#include "ParkourSettings.h"
#include "ParkourScoreSubsystem.h"
#include "ParkourSlideComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Engine/World.h"
#include "PlatformingCharacter.h"

DEFINE_LOG_CATEGORY_STATIC(LogParkour, Log, All);

namespace ParkourTricks
{
	static const FName Flip(TEXT("Flip"));
	static const FName Backflip(TEXT("Backflip"));
	static const FName Spin(TEXT("Spin 360"));
	static const FName LedgeGrab(TEXT("Ledge Grab"));
	static const FName Shimmy(TEXT("Shimmy"));
	static const FName BigAir(TEXT("Big Air"));
	static const FName LongJump(TEXT("Long Jump"));
	static const FName Drop(TEXT("Drop"));
}

UParkourScoreComponent::UParkourScoreComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;

	FlipKey = EKeys::E;
	BackflipKey = EKeys::Q;
	SpinKey = EKeys::R;
	FlipPadKey = EKeys::Gamepad_FaceButton_Top;
	BackflipPadKey = EKeys::Gamepad_RightShoulder; // B is Dash in IMC_Platforming
	SpinPadKey = EKeys::Gamepad_FaceButton_Left;

	TrickPoints.Add(ParkourTricks::Flip, 300);
	TrickPoints.Add(ParkourTricks::Backflip, 350);
	TrickPoints.Add(ParkourTricks::Spin, 250);
	TrickPoints.Add(ParkourTricks::LedgeGrab, 100);
	TrickPoints.Add(ParkourTricks::Shimmy, 50);
	TrickPoints.Add(ParkourTricks::BigAir, 150);
	TrickPoints.Add(ParkourTricks::LongJump, 200);
	TrickPoints.Add(ParkourTricks::Drop, 150);
	TrickPoints.Add(FName(TEXT("Double Jump")), 100);
	TrickPoints.Add(FName(TEXT("Wall Jump")), 250);
	TrickPoints.Add(FName(TEXT("Dash")), 150);
	TrickPoints.Add(FName(TEXT("Hang Jump")), 250);
	TrickPoints.Add(FName(TEXT("Wall Kick")), 250);

	// Names of the montage assets in /Game/Animations
	MontageTricks.Add(FName(TEXT("AM_Dash")), FName(TEXT("Dash")));
	MontageTricks.Add(FName(TEXT("JumpFromHang")), FName(TEXT("Hang Jump")));
	MontageTricks.Add(FName(TEXT("JumpUpFromWall_Montage")), FName(TEXT("Wall Kick")));
}

int32 UParkourScoreComponent::GetBasePoints(FName TrickId) const
{
	const int32* Found = TrickPoints.Find(TrickId);
	return Found ? *Found : 100;
}

void UParkourScoreComponent::RegisterTrick(FName TrickId, int32 PointsOverride)
{
	UWorld* World = GetWorld();
	UParkourScoreSubsystem* Sub = World ? World->GetSubsystem<UParkourScoreSubsystem>() : nullptr;
	if (!Sub)
	{
		return;
	}

	int32 Points = PointsOverride >= 0 ? PointsOverride : GetBasePoints(TrickId);
	if (Sub->GetComboTrickCount() > 0 && TrickId == LastTrickId)
	{
		Points = FMath::RoundToInt(Points * RepeatTrickFactor);
	}
	LastTrickId = TrickId;

	if (bDebugLog)
	{
		UE_LOG(LogParkour, Log, TEXT("Trick '%s' +%d"), *TrickId.ToString(), Points);
	}
	Sub->RegisterTrick(TrickId, Points);
}

void UParkourScoreComponent::NotifyBail(const FString& Reason)
{
	CancelTrick();
	if (UWorld* World = GetWorld())
	{
		if (UParkourScoreSubsystem* Sub = World->GetSubsystem<UParkourScoreSubsystem>())
		{
			Sub->FailCombo(Reason);
		}
	}
}

void UParkourScoreComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ACharacter* Char = Cast<ACharacter>(GetOwner());
	UWorld* World = GetWorld();
	if (!Char || !World || DeltaTime <= 0.f)
	{
		return;
	}
	UParkourScoreSubsystem* Sub = World->GetSubsystem<UParkourScoreSubsystem>();
	UCharacterMovementComponent* CMC = Char->GetCharacterMovement();
	if (!Sub || !CMC)
	{
		return;
	}

	const FVector Loc = Char->GetActorLocation();
	const FVector Vel = Char->GetVelocity();
	const float HorizSpeed = Vel.Size2D();
	const bool bGrounded = CMC->IsMovingOnGround();

	// ---------- hang detection (airborne + almost still) ----------
	bool bHangingNow = false;
	if (bDetectHanging && !bGrounded)
	{
		if (bWasHanging)
		{
			bHangingNow = FMath::Abs(Vel.Z) < HangMaxVerticalSpeed && HorizSpeed < ShimmyMaxSpeed;
		}
		else
		{
			HangStillTime = (Vel.SizeSquared() < FMath::Square(HangStillSpeed)) ? HangStillTime + DeltaTime : 0.f;
			bHangingNow = HangStillTime >= HangMinTime;
		}
	}
	else
	{
		HangStillTime = 0.f;
	}

	const bool bAirborneNow = !bGrounded && !bHangingNow;
	const bool bCameFromAir = bWasAirborne;

	// ---------- take-off / air tracking ----------
	if (bAirborneNow && !bWasAirborne)
	{
		AirTime = 0.f;
		AirStartLoc = Loc;
		LastAirVelZ = 0.f;
	}
	if (bAirborneNow)
	{
		AirTime += DeltaTime;
		LastAirVelZ = Vel.Z;
	}

	// ---------- Platforming character moves ----------
	if (bScorePlatformingMoves)
	{
		if (const APlatformingCharacter* Plat = Cast<APlatformingCharacter>(Char))
		{
			const bool bDJ = Plat->HasDoubleJumped();
			const bool bWJ = Plat->HasWallJumped();
			if (bDJ && !bPrevDoubleJumped) { RegisterTrick(FName(TEXT("Double Jump"))); }
			if (bWJ && !bPrevWallJumped) { RegisterTrick(FName(TEXT("Wall Jump"))); }
			bPrevDoubleJumped = bDJ;
			bPrevWallJumped = bWJ;
		}
	}

	// ---------- landing / grab ----------
	if (!bAirborneNow && bWasAirborne)
	{
		HandleLanding(Sub, Loc, bHangingNow);
		if (bGrounded)
		{
			Sub->BankCombo(); // touching the ground ends the combo (no-op if it was just lost in a bail)
		}
	}
	if (bHangingNow && !bWasHanging)
	{
		ShimmyAccum = 0.f;
		if (bCameFromAir)
		{
			RegisterTrick(ParkourTricks::LedgeGrab);
		}
	}

	// ---------- shimmy: score every X cm moved while hanging ----------
	if (bHangingNow && bWasHanging && bHavePrevLoc)
	{
		const float Moved = FVector::Dist2D(Loc, PrevLoc);
		if (Moved < 60.f)
		{
			ShimmyAccum += Moved;
			while (ShimmyAccum >= ShimmyDistancePerScore)
			{
				ShimmyAccum -= ShimmyDistancePerScore;
				RegisterTrick(ParkourTricks::Shimmy);
			}
		}
	}

	// ---------- player-triggered air tricks ----------
	const UParkourSlideComponent* SlideComp = Char->FindComponentByClass<UParkourSlideComponent>();
	const bool bSlideBusy = SlideComp && SlideComp->IsSlideActive();
	if (ActiveKind == EParkourTrickKind::None && bAirborneNow && !bSlideBusy && AirTime >= MinAirTimeBeforeTrick && Char->IsLocallyControlled())
	{
		if (const APlayerController* PC = Cast<APlayerController>(Char->GetController()))
		{
			if (PC->WasInputKeyJustPressed(ParkourKey(this, EParkourAction::Flip, FlipKey)) || PC->WasInputKeyJustPressed(FlipPadKey))
			{
				StartTrick(Char, EParkourTrickKind::Flip);
			}
			else if (PC->WasInputKeyJustPressed(ParkourKey(this, EParkourAction::Backflip, BackflipKey)) || PC->WasInputKeyJustPressed(BackflipPadKey))
			{
				StartTrick(Char, EParkourTrickKind::Backflip);
			}
			else if (PC->WasInputKeyJustPressed(ParkourKey(this, EParkourAction::Spin, SpinKey)) || PC->WasInputKeyJustPressed(SpinPadKey))
			{
				StartTrick(Char, EParkourTrickKind::Spin);
			}
		}
	}

	if (ActiveKind != EParkourTrickKind::None)
	{
		TrickElapsed += DeltaTime;
		const float Alpha = FMath::Clamp(TrickElapsed / FMath::Max(TrickDuration, 0.05f), 0.f, 1.f);
		ApplyTrickPose(Alpha);
		if (Alpha >= 1.f)
		{
			FinishTrick();
		}
	}

	// ---------- montage based tricks (hang jump, wall kick...) ----------
	if (USkeletalMeshComponent* Mesh = Char->GetMesh())
	{
		const UAnimInstance* Anim = Mesh->GetAnimInstance();
		const UAnimMontage* Montage = Anim ? Anim->GetCurrentActiveMontage() : nullptr;
		const FName MontageName = Montage ? Montage->GetFName() : NAME_None;
		if (MontageName != LastMontageName)
		{
			if (MontageName != NAME_None)
			{
				if (const FName* TrickName = MontageTricks.Find(MontageName))
				{
					RegisterTrick(*TrickName);
				}
			}
			LastMontageName = MontageName;
		}
	}

	// ---------- combo timer: frozen while the player is up in the air ----------
	Sub->SetComboHeld(bAirborneNow || bHangingNow || ActiveKind != EParkourTrickKind::None);

	bWasAirborne = bAirborneNow;
	bWasHanging = bHangingNow;
	PrevLoc = Loc;
	bHavePrevLoc = true;
}

void UParkourScoreComponent::HandleLanding(UParkourScoreSubsystem* Sub, const FVector& Loc, bool bIntoHang)
{
	const float Air = AirTime;
	const float Dist = FVector::Dist2D(AirStartLoc, Loc);
	const float Drop = AirStartLoc.Z - Loc.Z;
	const float ImpactSpeed = -LastAirVelZ;
	AirTime = 0.f;

	if (bDebugLog)
	{
		UE_LOG(LogParkour, Log, TEXT("Landing: air=%.2fs dist=%.0f drop=%.0f impact=%.0f hang=%d trick=%d"),
			Air, Dist, Drop, ImpactSpeed, bIntoHang ? 1 : 0, (int32)ActiveKind);
	}

	// landed (or grabbed) in the middle of a flip: bail
	if (ActiveKind != EParkourTrickKind::None)
	{
		CancelTrick();
		Sub->FailCombo(TEXT("BAIL!"));
		return;
	}

	if (!bIntoHang && ImpactSpeed > BailImpactSpeed)
	{
		Sub->FailCombo(TEXT("HARD LANDING"));
		return;
	}

	if (Air < MinAirTimeForBonuses)
	{
		return;
	}

	if (Air >= BigAirTime)
	{
		RegisterTrick(ParkourTricks::BigAir, GetBasePoints(ParkourTricks::BigAir) * FMath::FloorToInt(Air / BigAirTime));
	}
	if (Dist >= LongJumpDistance)
	{
		RegisterTrick(ParkourTricks::LongJump, GetBasePoints(ParkourTricks::LongJump) * (1 + FMath::FloorToInt((Dist - LongJumpDistance) / 300.f)));
	}
	if (Drop >= DropHeight)
	{
		RegisterTrick(ParkourTricks::Drop, GetBasePoints(ParkourTricks::Drop) * (1 + FMath::FloorToInt((Drop - DropHeight) / 400.f)));
	}
}

void UParkourScoreComponent::StartTrick(ACharacter* Char, EParkourTrickKind Kind)
{
	USkeletalMeshComponent* Mesh = Char ? Char->GetMesh() : nullptr;
	if (!Mesh)
	{
		return;
	}
	ActiveKind = Kind;
	TrickElapsed = 0.f;
	TrickDuration = (Kind == EParkourTrickKind::Spin) ? SpinDuration : FlipDuration;
	TrickMesh = Mesh;
	BaseMeshLoc = Mesh->GetRelativeLocation();
	BaseMeshRot = Mesh->GetRelativeRotation().Quaternion();
}

void UParkourScoreComponent::ApplyTrickPose(float Alpha)
{
	USkeletalMeshComponent* Mesh = TrickMesh.Get();
	if (!Mesh)
	{
		return;
	}

	const float Eased = FMath::InterpEaseInOut(0.f, 1.f, Alpha, 2.f);
	const float Angle = FMath::DegreesToRadians(360.f * Eased);

	FQuat Q = FQuat::Identity;
	switch (ActiveKind)
	{
	case EParkourTrickKind::Flip:     Q = FQuat(FVector::RightVector, Angle); break;
	case EParkourTrickKind::Backflip: Q = FQuat(FVector::RightVector, -Angle); break;
	case EParkourTrickKind::Spin:     Q = FQuat(FVector::UpVector, Angle); break;
	default: break;
	}

	// rotate around the capsule centre (the mesh is attached to the capsule)
	Mesh->SetRelativeLocationAndRotation(Q.RotateVector(BaseMeshLoc), Q * BaseMeshRot);
}

void UParkourScoreComponent::FinishTrick()
{
	const EParkourTrickKind Kind = ActiveKind;
	if (USkeletalMeshComponent* Mesh = TrickMesh.Get())
	{
		Mesh->SetRelativeLocationAndRotation(BaseMeshLoc, BaseMeshRot);
	}
	ActiveKind = EParkourTrickKind::None;

	switch (Kind)
	{
	case EParkourTrickKind::Flip:     RegisterTrick(ParkourTricks::Flip); break;
	case EParkourTrickKind::Backflip: RegisterTrick(ParkourTricks::Backflip); break;
	case EParkourTrickKind::Spin:     RegisterTrick(ParkourTricks::Spin); break;
	default: break;
	}
}

void UParkourScoreComponent::CancelTrick()
{
	if (ActiveKind != EParkourTrickKind::None)
	{
		if (USkeletalMeshComponent* Mesh = TrickMesh.Get())
		{
			Mesh->SetRelativeLocationAndRotation(BaseMeshLoc, BaseMeshRot);
		}
		ActiveKind = EParkourTrickKind::None;
	}
}
