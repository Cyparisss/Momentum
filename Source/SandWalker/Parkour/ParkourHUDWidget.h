// In-game HUD built with Slate: score, zone, combo, trick feed, banner, objective, speed, key hints.
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "ParkourUIStyle.h"

class APlayerController;
class UParkourScoreSubsystem;
class UParkourSettings;
class STextBlock;
class SBorder;

class SParkourHUD : public SCompoundWidget
{
public:

	SLATE_BEGIN_ARGS(SParkourHUD) {}
		SLATE_ARGUMENT(TWeakObjectPtr<APlayerController>, PlayerController)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:

	UParkourScoreSubsystem* GetSub() const;
	UParkourSettings* GetSettings() const;

	TSharedRef<SWidget> BuildScorePanel();
	TSharedRef<SWidget> BuildComboPanel();
	TSharedRef<SWidget> BuildFeed();
	TSharedRef<SWidget> BuildBanner();
	TSharedRef<SWidget> BuildObjective();
	TSharedRef<SWidget> BuildSpeed();
	TSharedRef<SWidget> BuildHints();

	TWeakObjectPtr<APlayerController> PC;

	// brushes (kept alive here, widgets only point to them)
	FSlateRoundedBoxBrush PanelBrush   = ParkourUI::Rounded(ParkourUI::ColPanel(), 10.f, FLinearColor(1.f, 1.f, 1.f, 0.07f), 1.f);
	FSlateRoundedBoxBrush FeedBrush    = ParkourUI::Rounded(ParkourUI::ColPanelHi(), 7.f);
	FSlateRoundedBoxBrush AccentBrush  = ParkourUI::Rounded(ParkourUI::ColAccent(), 3.f);
	FSlateRoundedBoxBrush BadgeBrush   = ParkourUI::Rounded(ParkourUI::ColAccent(), 7.f);
	FSlateRoundedBoxBrush BarBgBrush   = ParkourUI::Rounded(FLinearColor(0.f, 0.f, 0.f, 0.55f), 6.f);
	FSlateRoundedBoxBrush BarFillBrush = ParkourUI::Rounded(FLinearColor::White, 6.f);
	FSlateRoundedBoxBrush DotBrush     = ParkourUI::Rounded(FLinearColor::White, 5.f);
	FSlateRoundedBoxBrush KeycapBrush  = ParkourUI::Rounded(FLinearColor(0.10f, 0.11f, 0.13f, 0.92f), 6.f, FLinearColor(1.f, 1.f, 1.f, 0.30f), 1.f);

	// animation state
	float DisplayedScore = 0.f;
	float ScorePunch = 0.f;
	float ComboPunch = 0.f;
	float BannerAge = 0.f;
	float Speed = 0.f;
	int32 LastBanked = 0;
	int32 LastTrickCount = 0;
	float LastBannerTimeLeft = 0.f;
	FString LastBannerText;

	static constexpr int32 FeedRows = 6;
	TSharedPtr<SBorder> FeedRowWidgets[FeedRows];
	TSharedPtr<STextBlock> FeedTexts[FeedRows];
	TSharedPtr<STextBlock> BannerText;
};
