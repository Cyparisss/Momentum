// Simple canvas HUD for the parkour score system (replace by UMG whenever you want).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ParkourHUD.generated.h"

UCLASS()
class SANDWALKER_API AParkourHUD : public AHUD
{
	GENERATED_BODY()

public:

	virtual void DrawHUD() override;

private:

	void DrawCentered(const FString& Text, float CenterX, float Y, UFont* Font, float Scale, const FLinearColor& Color);
};
