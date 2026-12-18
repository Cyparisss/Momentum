// Main menu / pause menu + settings (graphics, audio, controls), built with Slate. sporty look.
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Input/Reply.h"
#include "Framework/SlateDelegates.h"
#include "Styling/SlateTypes.h"
#include "ParkourUIStyle.h"
#include "ParkourSettings.h"
#include "ParkourAudio.h"

class APlayerController;
class SWidget;

enum class EParkourMenuMode : uint8
{
	MainMenu,
	Pause
};

class SParkourMenu : public SCompoundWidget
{
public:

	SLATE_BEGIN_ARGS(SParkourMenu)
		: _Mode(EParkourMenuMode::MainMenu)
	{}
		SLATE_ARGUMENT(EParkourMenuMode, Mode)
		SLATE_ARGUMENT(TWeakObjectPtr<APlayerController>, PlayerController)
		/** Pause mode: called when the player resumes */
		SLATE_EVENT(FSimpleDelegate, OnClose)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

	static const TCHAR* MainMenuLevel() { return TEXT("/Game/Parkour/Maps/Lvl_MainMenu"); }
	static const TCHAR* GameLevel() { return TEXT("/Game/Parkour/Maps/Lvl_RuinedCity"); }

private:

	enum class EPage : uint8 { Main, Settings };

	UParkourSettings* GetSettings() const;
	void PlayUI(const TCHAR* Name, float Volume = 1.f) const;

	// page builders
	TSharedRef<SWidget> BuildMainPanel();
	TSharedRef<SWidget> BuildSettingsPanel();
	TSharedRef<SWidget> BuildGraphicsTab();
	TSharedRef<SWidget> BuildAudioTab();
	TSharedRef<SWidget> BuildControlsTab();

	// small building blocks
	TSharedRef<SWidget> Tilt(TSharedRef<SWidget> Content, float Degrees) const;
	TSharedRef<SWidget> Shadowed(TSharedRef<SWidget> Content, const FLinearColor& ShadowColor, float Offset) const;
	TSharedRef<SWidget> MakeMenuButton(const FText& Label, FOnClicked OnClicked, int32 ColorIndex);
	TSharedRef<SWidget> MakeFooterButton(const FText& Label, FOnClicked OnClicked, int32 ColorIndex);
	TSharedRef<SWidget> MakeTab(const FText& Label, int32 TabIndex);
	TSharedRef<SWidget> MakeRow(const FText& Label, TSharedRef<SWidget> Control, int32 ColorIndex = 1);
	TSharedRef<SWidget> MakeCycler(TFunction<FText()> GetText, TFunction<void(int32)> Step);
	TSharedRef<SWidget> MakeSlider(TFunction<float()> GetNormalized, TFunction<void(float)> SetNormalized, TFunction<void()> OnEnd, TFunction<FText()> GetLabel, float Width = 330.f);
	TSharedRef<SWidget> MakeVolumeRow(const FText& Label, float ParkourAudio::FLevels::* Member, const TCHAR* PreviewSound, int32 ColorIndex);

	// actions
	FReply HandlePlay();
	FReply HandleQuit();
	FReply HandleResume();
	FReply HandleToMainMenu();
	FReply HandleOpenSettings();
	FReply HandleBack();
	FReply HandleResetControls();
	FReply HandleResetAudio();
	void OnKeyPicked(EParkourAction Action, FKey Key);

	EParkourMenuMode Mode = EParkourMenuMode::MainMenu;
	TWeakObjectPtr<APlayerController> PC;
	FSimpleDelegate OnCloseDelegate;

	EPage Page = EPage::Main;
	int32 ActiveTab = 0;
	float FadeIn = 0.f;
	float BlinkTime = 0.f;
	FText ConflictMessage;
	float ConflictTimer = 0.f;
	TArray<FIntPoint> Resolutions;

	// brushes and styles
	FSlateColorBrush FullBrush = FSlateColorBrush(FLinearColor::White);
	FSlateRoundedBoxBrush PanelBrush = ParkourSport::Flat(ParkourSport::Paper(), ParkourSport::Ink(), 4.f, 3.f);
	FSlateRoundedBoxBrush RowBrush = ParkourSport::Flat(FLinearColor(0.f, 0.f, 0.f, 0.f));
	FSlateRoundedBoxBrush PillBrush = ParkourSport::Flat(ParkourSport::Highlighter(), ParkourSport::Ink(), 3.f, 2.f);
	TArray<FButtonStyle> ColorButtonStyles; // 0 list item, 1 footer, 2 accent
	FButtonStyle TabButtonStyle;
	FButtonStyle ArrowButtonStyle;
	FButtonStyle KeyButtonStyle;
	FSliderStyle SliderStyle;
};
