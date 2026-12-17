// Player settings for the parkour game: key bindings, FOV and graphics options.
// Lives in the GameInstance, so it survives level changes. Saved in GameUserSettings.ini.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "InputCoreTypes.h"
#include "GameFramework/GameUserSettings.h"
#include "ParkourSettings.generated.h"

class APlayerController;

UENUM(BlueprintType)
enum class EParkourAction : uint8
{
	MoveForward,
	MoveBack,
	MoveLeft,
	MoveRight,
	Jump,
	Dash,
	Flip,
	Backflip,
	Spin,
	Slide,
	Count UMETA(Hidden)
};

DECLARE_MULTICAST_DELEGATE(FOnParkourSettingsChanged);

UCLASS()
class SANDWALKER_API UParkourSettings : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Finds the settings from any object that has a world */
	static UParkourSettings* Get(const UObject* WorldContext);

	// ---------------- Controls (keyboard / mouse) ----------------

	UFUNCTION(BlueprintPure, Category = "Parkour|Settings")
	FKey GetKey(EParkourAction Action) const;

	FKey GetDefaultKey(EParkourAction Action) const;
	static FText GetActionLabel(EParkourAction Action);

	/** Rebinds an action. Fails (and says why) if the key is reserved or already used by another action. */
	bool TrySetKey(EParkourAction Action, const FKey& Key, FText& OutError);

	void ResetControls();

	/** Pushes the Move / Jump / Dash keys into the active Enhanced Input mapping contexts. Returns true once the contexts were found. */
	bool ApplyInputBindings(APlayerController* PC);

	// ---------------- Camera ----------------

	float GetFOV() const { return FOV; }
	void SetFOV(float NewFOV);
	void ApplyFOV(APlayerController* PC) const;

	// ---------------- Mouse ----------------

	float GetMouseSensitivity() const { return MouseSensitivity; }
	void SetMouseSensitivity(float Value);
	bool IsMouseYInverted() const { return bInvertMouseY; }
	void SetMouseYInverted(bool bInvert);
	bool IsMouseXInverted() const { return bInvertMouseX; }
	void SetMouseXInverted(bool bInvert);

	// ---------------- Graphics (UGameUserSettings) ----------------

	int32 GetFrameRateLimit() const;
	void SetFrameRateLimit(int32 Limit);
	int32 GetQualityLevel() const;
	void SetQualityLevel(int32 Level);
	FIntPoint GetResolution() const;
	void SetResolution(FIntPoint Resolution);
	EWindowMode::Type GetWindowMode() const;
	void SetWindowMode(EWindowMode::Type Mode);
	bool IsVSyncEnabled() const;
	void SetVSyncEnabled(bool bEnabled);
	void GetAvailableResolutions(TArray<FIntPoint>& OutResolutions) const;

	/** Applies the graphics settings and writes everything to disk */
	void ApplyAndSave();

	/** Writes keys + FOV to disk only */
	void SaveCustom() const;

	FOnParkourSettingsChanged OnChanged;

private:

	void LoadCustom();
	static bool IsReservedKey(const FKey& Key);

	TArray<FKey> Keys;
	float FOV = 90.f;
	float MouseSensitivity = 1.f;
	bool bInvertMouseY = false;
	bool bInvertMouseX = false;
};

/** Convenience: the current key of an action, or a fallback when settings are not available */
inline FKey ParkourKey(const UObject* Context, EParkourAction Action, const FKey& Fallback)
{
	const UParkourSettings* Settings = UParkourSettings::Get(Context);
	return Settings ? Settings->GetKey(Action) : Fallback;
}
