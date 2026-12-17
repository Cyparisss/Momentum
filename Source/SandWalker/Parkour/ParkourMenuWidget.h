// Main menu / pause menu + settings (graphics, controls), built with Slate.
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Input/Reply.h"
#include "ParkourUIStyle.h"
#include "ParkourSettings.h"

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

	// page builders
	TSharedRef<SWidget> BuildMainPanel();
	TSharedRef<SWidget> BuildSettingsPanel();
	TSharedRef<SWidget> BuildGraphicsTab();
	TSharedRef<SWidget> BuildControlsTab();

	// small building blocks
	TSharedRef<SWidget> MakeMenuButton(const FText& Label, FOnClicked OnClicked);
	TSharedRef<SWidget> MakeFooterButton(const FText& Label, FOnClicked OnClicked);
	TSharedRef<SWidget> MakeTab(const FText& Label, int32 TabIndex);
	TSharedRef<SWidget> MakeRow(const FText& Label, TSharedRef<SWidget> Control);
	TSharedRef<SWidget> MakeCycler(TFunction<FText()> GetText, TFunction<void(int32)> Step);

	// actions
	FReply HandlePlay();
	FReply HandleQuit();
	FReply HandleResume();
	FReply HandleToMainMenu();
	FReply HandleOpenSettings();
	FReply HandleBack();
	FReply HandleResetControls();
	void OnKeyPicked(EParkourAction Action, FKey Key);

	EParkourMenuMode Mode = EParkourMenuMode::MainMenu;
	TWeakObjectPtr<APlayerController> PC;
	FSimpleDelegate OnCloseDelegate;

	EPage Page = EPage::Main;
	int32 ActiveTab = 0;
	float FadeIn = 0.f;
	FText ConflictMessage;
	float ConflictTimer = 0.f;
	TArray<FIntPoint> Resolutions;

	// brushes and styles
	FSlateColorBrush FullBrush = FSlateColorBrush(FLinearColor::White);
	FSlateRoundedBoxBrush PanelBrush = ParkourUI::Rounded(FLinearColor(0.045f, 0.05f, 0.058f, 0.95f), 14.f, FLinearColor(1.f, 1.f, 1.f, 0.08f), 1.f);
	FSlateRoundedBoxBrush RowBrush = ParkourUI::Rounded(FLinearColor(1.f, 1.f, 1.f, 0.045f), 8.f);
	FSlateRoundedBoxBrush AccentBrush = ParkourUI::Rounded(ParkourUI::ColAccent(), 2.f);
	FButtonStyle MenuButtonStyle;
	FButtonStyle FooterButtonStyle;
	FButtonStyle TabButtonStyle;
	FButtonStyle ArrowButtonStyle;
	FButtonStyle KeyButtonStyle;
	FSliderStyle SliderStyle;
};
