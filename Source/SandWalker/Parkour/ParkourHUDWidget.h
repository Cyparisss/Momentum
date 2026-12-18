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
	FSlateRoundedBoxBrush PanelBrush   = ParkourSport::Flat(ParkourSport::Paper(), ParkourSport::Ink(), 4.f, 3.f);
	FSlateRoundedBoxBrush FeedBrush    = ParkourSport::Flat(ParkourSport::Ink(), ParkourSport::White(), 2.f, 2.f);
	FSlateRoundedBoxBrush AccentBrush  = ParkourSport::Flat(ParkourSport::Highlighter(), ParkourSport::Ink(), 0.f, 0.f);
	FSlateRoundedBoxBrush BadgeBrush   = ParkourSport::Flat(ParkourSport::Highlighter(), ParkourSport::Ink(), 3.f, 2.f);
	FSlateRoundedBoxBrush BarBgBrush   = ParkourSport::Flat(ParkourSport::PaperDark(), ParkourSport::Ink(), 3.f, 2.f);
	FSlateRoundedBoxBrush BarFillBrush = ParkourSport::Flat(FLinearColor::White, ParkourSport::Ink(), 3.f, 2.f);
	FSlateRoundedBoxBrush DotBrush     = ParkourSport::Flat(ParkourSport::Hot(), ParkourSport::Ink(), 2.f, 5.f);
	FSlateRoundedBoxBrush KeycapBrush  = ParkourSport::Flat(ParkourSport::Paper(), ParkourSport::Ink(), 3.f, 3.f);
	FSlateColorBrush ShadowBrush       = FSlateColorBrush(ParkourSport::Ink());

	// hand-made card: hard ink shadow + a slight tilt
	TSharedRef<SWidget> Card(TSharedRef<SWidget> Content, float Degrees, float Shadow = 6.f) const;
	TSharedRef<SWidget> Tilt(TSharedRef<SWidget> Content, float Degrees) const;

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
