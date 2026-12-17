// Parkour score system: Tony-Hawk-like combos, banked score, zone unlocking.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ParkourScoreSubsystem.generated.h"

class AParkourGate;
class AParkourZoneVolume;

/** One line of the on-screen trick feed. */
USTRUCT(BlueprintType)
struct FParkourFeedEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category="Parkour")
	FString Text;

	UPROPERTY(BlueprintReadOnly, Category="Parkour")
	FLinearColor Color = FLinearColor::White;

	UPROPERTY(BlueprintReadOnly, Category="Parkour")
	float TimeLeft = 2.5f;

	UPROPERTY(BlueprintReadOnly, Category="Parkour")
	float Duration = 2.5f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FOnParkourTrick, FName, TrickId, int32, Points, int32, Multiplier, int32, ComboTotal);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnParkourScoreChanged, int32, BankedScore);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnParkourComboBanked, int32, Points);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnParkourComboFailed, int32, LostPoints);

/**
 * Central score keeper (one per game world).
 *
 * Rules (kept intentionally simple, tweak the properties below):
 *  - Every trick adds its points to the current combo and raises the multiplier by one.
 *  - Combo total = sum(points) * multiplier.
 *  - While the player is in the air / hanging the combo is "held" (timer frozen).
 *  - Once back on the ground the combo is banked after ComboTimeout seconds.
 *  - A bail (landing mid-trick, very hard landing) loses the whole combo.
 *  - Banked score unlocks AParkourGate actors.
 */
UCLASS()
class SANDWALKER_API UParkourScoreSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:

	// --- USubsystem / tickable ---
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// --- Tuning ---
	/** Seconds on the ground before the combo is banked. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Combo")
	float ComboTimeout = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Combo")
	int32 MaxMultiplier = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Parkour|Feed")
	int32 MaxFeedEntries = 6;

	// --- Events ---
	UPROPERTY(BlueprintAssignable, Category="Parkour|Events")
	FOnParkourTrick OnTrickScored;

	UPROPERTY(BlueprintAssignable, Category="Parkour|Events")
	FOnParkourScoreChanged OnScoreChanged;

	UPROPERTY(BlueprintAssignable, Category="Parkour|Events")
	FOnParkourComboBanked OnComboBanked;

	UPROPERTY(BlueprintAssignable, Category="Parkour|Events")
	FOnParkourComboFailed OnComboFailed;

	// --- API ---
	/** Adds a trick to the current combo. */
	UFUNCTION(BlueprintCallable, Category="Parkour")
	void RegisterTrick(FName TrickId, int32 Points);

	/** True while the player is airborne/hanging: the combo timer is frozen. */
	UFUNCTION(BlueprintCallable, Category="Parkour")
	void SetComboHeld(bool bHeld);

	/** Banks the running combo into the total score. */
	UFUNCTION(BlueprintCallable, Category="Parkour")
	void BankCombo();

	/** Loses the running combo (bail). */
	UFUNCTION(BlueprintCallable, Category="Parkour")
	void FailCombo(const FString& Reason);

	/** Instantly adds banked points (debug / rewards). */
	UFUNCTION(BlueprintCallable, Category="Parkour")
	void DebugAddScore(int32 Points);

	UFUNCTION(BlueprintCallable, Category="Parkour")
	void ResetAll();

	/** Big centred message (C++ only: UHT can't parse the FLinearColor default as a UFUNCTION). */
	void ShowBanner(const FString& Text, float Duration = 3.0f, FLinearColor Color = FLinearColor(1.f, 0.85f, 0.2f, 1.f));

	/** Line in the trick feed (C++ only). */
	void AddFeed(const FString& Text, FLinearColor Color = FLinearColor::White, float Duration = 2.5f);

	// --- Getters ---
	UFUNCTION(BlueprintPure, Category="Parkour") int32 GetBankedScore() const { return BankedScore; }
	UFUNCTION(BlueprintPure, Category="Parkour") int32 GetComboBase() const { return ComboBase; }
	UFUNCTION(BlueprintPure, Category="Parkour") int32 GetComboMultiplier() const { return ComboMultiplier; }
	UFUNCTION(BlueprintPure, Category="Parkour") int32 GetComboScore() const { return ComboBase * ComboMultiplier; }
	UFUNCTION(BlueprintPure, Category="Parkour") int32 GetComboTrickCount() const { return ComboTrickCount; }
	UFUNCTION(BlueprintPure, Category="Parkour") float GetComboTimeRemaining() const { return ComboTimeRemaining; }
	UFUNCTION(BlueprintPure, Category="Parkour") bool IsComboHeld() const { return bComboHeld; }
	UFUNCTION(BlueprintPure, Category="Parkour") FString GetCurrentZoneName() const { return CurrentZoneName; }

	const TArray<FParkourFeedEntry>& GetFeed() const { return Feed; }
	const FString& GetBannerText() const { return BannerText; }
	float GetBannerTimeLeft() const { return BannerTimeLeft; }
	float GetBannerDuration() const { return BannerDuration; }
	FLinearColor GetBannerColor() const { return BannerColor; }

	// --- Gates & zones (they register themselves) ---
	void RegisterGate(AParkourGate* Gate);
	void RegisterZone(AParkourZoneVolume* Zone);

	/** Cheapest still-locked gate. Returns false if everything is unlocked. */
	bool GetNextGate(int32& OutRequiredScore, FString& OutName) const;

private:

	void ResetCombo();
	void UpdateCurrentZone();

	int32 BankedScore = 0;
	int32 ComboBase = 0;
	int32 ComboMultiplier = 1;
	int32 ComboTrickCount = 0;
	float ComboTimeRemaining = 0.f;
	bool bComboHeld = false;

	TArray<FParkourFeedEntry> Feed;

	FString BannerText;
	float BannerTimeLeft = 0.f;
	float BannerDuration = 3.f;
	FLinearColor BannerColor = FLinearColor::White;

	FString CurrentZoneName;
	float ZoneCheckTimer = 0.f;

	TArray<TWeakObjectPtr<AParkourGate>> Gates;
	TArray<TWeakObjectPtr<AParkourZoneVolume>> Zones;
};
