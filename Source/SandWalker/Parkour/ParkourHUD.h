// In-game HUD: hosts the Slate HUD widget and the pause menu.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ParkourHUD.generated.h"

class SWidget;

UCLASS()
class SANDWALKER_API AParkourHUD : public AHUD
{
	GENERATED_BODY()

public:

	AParkourHUD();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	/** The old canvas HUD is replaced by the Slate widget */
	virtual void DrawHUD() override {}

	void OpenPauseMenu();
	void ClosePauseMenu();
	bool IsPauseMenuOpen() const { return PauseWidget.IsValid(); }

private:

	TSharedPtr<SWidget> HUDWidget;
	TSharedPtr<SWidget> PauseWidget;
	bool bBindingsApplied = false;
};
