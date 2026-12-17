#include "ParkourScoreSubsystem.h"
#include "ParkourGate.h"
#include "ParkourZoneVolume.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "ParkourAudio.h"

DEFINE_LOG_CATEGORY_STATIC(LogParkourScore, Log, All);

// Console helpers for testing:  Parkour.AddScore 1500   /   Parkour.Reset
static FAutoConsoleCommandWithWorldAndArgs GParkourAddScoreCmd(
	TEXT("Parkour.AddScore"),
	TEXT("Parkour.AddScore <points> : instantly bank points (testing gates)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (World)
		{
			if (UParkourScoreSubsystem* S = World->GetSubsystem<UParkourScoreSubsystem>())
			{
				S->DebugAddScore(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 1000);
			}
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs GParkourResetCmd(
	TEXT("Parkour.Reset"),
	TEXT("Parkour.Reset : reset score and combo."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (World)
		{
			if (UParkourScoreSubsystem* S = World->GetSubsystem<UParkourScoreSubsystem>())
			{
				S->ResetAll();
			}
		}
	}));

bool UParkourScoreSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld();
}

TStatId UParkourScoreSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UParkourScoreSubsystem, STATGROUP_Tickables);
}

void UParkourScoreSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Combo timeout (only counts down while the player is on the ground)
	if (ComboTrickCount > 0 && !bComboHeld)
	{
		ComboTimeRemaining -= DeltaTime;
		if (ComboTimeRemaining <= 0.f)
		{
			BankCombo();
		}
	}

	// Feed fade-out
	for (FParkourFeedEntry& Entry : Feed)
	{
		Entry.TimeLeft -= DeltaTime;
	}
	Feed.RemoveAll([](const FParkourFeedEntry& E) { return E.TimeLeft <= 0.f; });

	if (BannerTimeLeft > 0.f)
	{
		BannerTimeLeft -= DeltaTime;
	}

	ZoneCheckTimer -= DeltaTime;
	if (ZoneCheckTimer <= 0.f)
	{
		ZoneCheckTimer = 0.2f;
		UpdateCurrentZone();
	}
}

void UParkourScoreSubsystem::RegisterTrick(FName TrickId, int32 Points)
{
	Points = FMath::Max(0, Points);
	ComboBase += Points;
	++ComboTrickCount;
	ComboMultiplier = FMath::Clamp(ComboTrickCount, 1, FMath::Max(1, MaxMultiplier));
	ComboTimeRemaining = ComboTimeout;

	OnTrickScored.Broadcast(TrickId, Points, ComboMultiplier, GetComboScore());
	ParkourAudio::Play2D(GetWorld(), TEXT("SFX_Trick"), 0.55f, FMath::Min(1.f + 0.07f * (ComboMultiplier - 1), 1.6f)); // climbs with the combo
	AddFeed(FString::Printf(TEXT("%s  +%d"), *TrickId.ToString(), Points), FLinearColor(1.f, 0.85f, 0.25f, 1.f));
}

void UParkourScoreSubsystem::SetComboHeld(bool bHeld)
{
	bComboHeld = bHeld;
	if (bHeld && ComboTrickCount > 0)
	{
		ComboTimeRemaining = ComboTimeout;
	}
}

void UParkourScoreSubsystem::BankCombo()
{
	if (ComboTrickCount <= 0)
	{
		return;
	}
	const int32 Points = GetComboScore();
	BankedScore += Points;
	OnComboBanked.Broadcast(Points);
	ParkourAudio::Play2D(GetWorld(), TEXT("SFX_Bank"), 0.8f);
	OnScoreChanged.Broadcast(BankedScore);
	AddFeed(FString::Printf(TEXT("COMBO BANKED  +%s"), *FText::AsNumber(Points).ToString()), FLinearColor(0.3f, 1.f, 0.4f, 1.f), 3.f);
	ResetCombo();
}

void UParkourScoreSubsystem::FailCombo(const FString& Reason)
{
	if (ComboTrickCount <= 0)
	{
		return;
	}
	const int32 Lost = GetComboScore();
	OnComboFailed.Broadcast(Lost);
	ParkourAudio::Play2D(GetWorld(), TEXT("SFX_Bail"), 0.85f);
	ShowBanner(Reason, 1.6f, FLinearColor(1.f, 0.25f, 0.2f, 1.f));
	AddFeed(FString::Printf(TEXT("COMBO LOST  -%s"), *FText::AsNumber(Lost).ToString()), FLinearColor(1.f, 0.3f, 0.25f, 1.f), 3.f);
	ResetCombo();
}

void UParkourScoreSubsystem::ResetCombo()
{
	ComboBase = 0;
	ComboMultiplier = 1;
	ComboTrickCount = 0;
	ComboTimeRemaining = 0.f;
}

void UParkourScoreSubsystem::DebugAddScore(int32 Points)
{
	BankedScore = FMath::Max(0, BankedScore + Points);
	OnScoreChanged.Broadcast(BankedScore);
	AddFeed(FString::Printf(TEXT("DEBUG  +%d"), Points), FLinearColor(0.7f, 0.7f, 0.7f, 1.f));
}

void UParkourScoreSubsystem::ResetAll()
{
	ResetCombo();
	BankedScore = 0;
	Feed.Reset();
	BannerTimeLeft = 0.f;
	OnScoreChanged.Broadcast(BankedScore);
}

void UParkourScoreSubsystem::ShowBanner(const FString& Text, float Duration, FLinearColor Color)
{
	BannerText = Text;
	BannerDuration = FMath::Max(0.1f, Duration);
	BannerTimeLeft = BannerDuration;
	BannerColor = Color;
}

void UParkourScoreSubsystem::AddFeed(const FString& Text, FLinearColor Color, float Duration)
{
	FParkourFeedEntry Entry;
	Entry.Text = Text;
	Entry.Color = Color;
	Entry.Duration = Duration;
	Entry.TimeLeft = Duration;
	Feed.Insert(Entry, 0);
	if (Feed.Num() > MaxFeedEntries)
	{
		Feed.SetNum(MaxFeedEntries);
	}
}

void UParkourScoreSubsystem::RegisterGate(AParkourGate* Gate)
{
	if (Gate)
	{
		Gates.AddUnique(Gate);
	}
}

void UParkourScoreSubsystem::RegisterZone(AParkourZoneVolume* Zone)
{
	if (Zone)
	{
		Zones.AddUnique(Zone);
	}
}

bool UParkourScoreSubsystem::GetNextGate(int32& OutRequiredScore, FString& OutName) const
{
	bool bFound = false;
	for (const TWeakObjectPtr<AParkourGate>& Weak : Gates)
	{
		const AParkourGate* Gate = Weak.Get();
		if (!Gate || Gate->IsUnlocked())
		{
			continue;
		}
		if (!bFound || Gate->GetRequiredScore() < OutRequiredScore)
		{
			OutRequiredScore = Gate->GetRequiredScore();
			OutName = Gate->GetGateName();
			bFound = true;
		}
	}
	return bFound;
}

void UParkourScoreSubsystem::UpdateCurrentZone()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FString NewName;
	int32 BestPriority = MIN_int32;
	if (const APawn* Pawn = UGameplayStatics::GetPlayerPawn(World, 0))
	{
		const FVector P = Pawn->GetActorLocation();
		for (const TWeakObjectPtr<AParkourZoneVolume>& Weak : Zones)
		{
			const AParkourZoneVolume* Zone = Weak.Get();
			if (Zone && Zone->ContainsPoint(P) && Zone->GetPriority() > BestPriority)
			{
				BestPriority = Zone->GetPriority();
				NewName = Zone->GetZoneName();
			}
		}
	}

	if (NewName != CurrentZoneName)
	{
		CurrentZoneName = NewName;
		if (!NewName.IsEmpty())
		{
			AddFeed(FString::Printf(TEXT("ZONE  %s"), *NewName), FLinearColor(0.4f, 0.9f, 1.f, 1.f), 3.f);
		}
	}
}
