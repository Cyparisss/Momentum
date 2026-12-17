#include "ParkourMenuWidget.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Input/SInputKeySelector.h"
#include "ParkourAudio.h"

#define PK_TEXT(Str) FText::FromString(TEXT(Str))

UParkourSettings* SParkourMenu::GetSettings() const
{
	return UParkourSettings::Get(PC.Get());
}

// ============================================================================ construction

void SParkourMenu::Construct(const FArguments& InArgs)
{
	Mode = InArgs._Mode;
	PC = InArgs._PlayerController;
	OnCloseDelegate = InArgs._OnClose;

	if (const UParkourSettings* S = GetSettings())
	{
		S->GetAvailableResolutions(Resolutions);
	}

	using namespace ParkourUI;

	// ---- button styles (brushes are copied into the styles)
	MenuButtonStyle
		.SetNormal(Rounded(FLinearColor(1.f, 1.f, 1.f, 0.05f), 6.f))
		.SetHovered(Rounded(ColAccent(), 6.f))
		.SetPressed(Rounded(FLinearColor(0.80f, 0.53f, 0.16f, 1.f), 6.f))
		.SetNormalForeground(FSlateColor(ColText()))
		.SetHoveredForeground(FSlateColor(ColAccentDark()))
		.SetPressedForeground(FSlateColor(ColAccentDark()))
		.SetNormalPadding(FMargin(0.f))
		.SetPressedPadding(FMargin(0.f));

	FooterButtonStyle
		.SetNormal(Rounded(FLinearColor(1.f, 1.f, 1.f, 0.04f), 6.f, FLinearColor(1.f, 1.f, 1.f, 0.20f), 1.f))
		.SetHovered(Rounded(FLinearColor(1.f, 1.f, 1.f, 0.12f), 6.f, ColAccent(), 1.5f))
		.SetPressed(Rounded(FLinearColor(1.f, 1.f, 1.f, 0.18f), 6.f, ColAccent(), 1.5f))
		.SetNormalForeground(FSlateColor(ColText()))
		.SetHoveredForeground(FSlateColor(ColText()))
		.SetPressedForeground(FSlateColor(ColText()))
		.SetNormalPadding(FMargin(0.f))
		.SetPressedPadding(FMargin(0.f));

	TabButtonStyle
		.SetNormal(Rounded(FLinearColor(1.f, 1.f, 1.f, 0.f), 6.f))
		.SetHovered(Rounded(FLinearColor(1.f, 1.f, 1.f, 0.07f), 6.f))
		.SetPressed(Rounded(FLinearColor(1.f, 1.f, 1.f, 0.12f), 6.f))
		.SetNormalPadding(FMargin(0.f))
		.SetPressedPadding(FMargin(0.f));

	ArrowButtonStyle
		.SetNormal(Rounded(FLinearColor(1.f, 1.f, 1.f, 0.07f), 6.f))
		.SetHovered(Rounded(ColAccent(), 6.f))
		.SetPressed(Rounded(FLinearColor(0.80f, 0.53f, 0.16f, 1.f), 6.f))
		.SetNormalForeground(FSlateColor(ColText()))
		.SetHoveredForeground(FSlateColor(ColAccentDark()))
		.SetPressedForeground(FSlateColor(ColAccentDark()))
		.SetNormalPadding(FMargin(0.f))
		.SetPressedPadding(FMargin(0.f));

	KeyButtonStyle
		.SetNormal(Rounded(FLinearColor(0.09f, 0.10f, 0.12f, 1.f), 6.f, FLinearColor(1.f, 1.f, 1.f, 0.25f), 1.f))
		.SetHovered(Rounded(FLinearColor(0.12f, 0.13f, 0.15f, 1.f), 6.f, ColAccent(), 1.5f))
		.SetPressed(Rounded(FLinearColor(0.12f, 0.13f, 0.15f, 1.f), 6.f, ColAccent(), 2.f))
		.SetNormalPadding(FMargin(0.f))
		.SetPressedPadding(FMargin(0.f));

	// ---- UI sounds (hover tick, click, back)
	{
		const FSlateSound Hover = ParkourAudio::Slate(TEXT("SFX_UI_Hover"));
		const FSlateSound Click = ParkourAudio::Slate(TEXT("SFX_UI_Click"));
		const FSlateSound Back = ParkourAudio::Slate(TEXT("SFX_UI_Back"));
		MenuButtonStyle.SetHoveredSound(Hover).SetPressedSound(Click);
		TabButtonStyle.SetHoveredSound(Hover).SetPressedSound(Click);
		ArrowButtonStyle.SetHoveredSound(Hover).SetPressedSound(Click);
		KeyButtonStyle.SetHoveredSound(Hover).SetPressedSound(Click);
		FooterButtonStyle.SetHoveredSound(Hover).SetPressedSound(Back);
	}

	const FSlateRoundedBoxBrush BarBrush = Rounded(FLinearColor(1.f, 1.f, 1.f, 0.14f), 3.f);
	const FSlateRoundedBoxBrush ThumbBrush(ColAccent(), 8.f, FVector2f(18.f, 26.f));
	const FSlateRoundedBoxBrush ThumbHoverBrush(FLinearColor(1.f, 0.78f, 0.38f, 1.f), 8.f, FVector2f(18.f, 26.f));
	SliderStyle
		.SetNormalBarImage(BarBrush)
		.SetHoveredBarImage(BarBrush)
		.SetDisabledBarImage(BarBrush)
		.SetNormalThumbImage(ThumbBrush)
		.SetHoveredThumbImage(ThumbHoverBrush)
		.SetDisabledThumbImage(ThumbBrush)
		.SetBarThickness(6.f);

	// ---- layout
	const bool bMain = (Mode == EParkourMenuMode::MainMenu);

	ChildSlot
	[
		SNew(SOverlay)

		// dim layer
		+ SOverlay::Slot()
		[
			SNew(SBorder)
			.BorderImage(&FullBrush)
			.BorderBackgroundColor(bMain ? FLinearColor(0.f, 0.f, 0.f, 0.20f) : FLinearColor(0.f, 0.f, 0.f, 0.62f))
		]

		// main page: left panel
		+ SOverlay::Slot().HAlign(HAlign_Left)
		[
			SNew(SBox).WidthOverride(780.f)
			.Visibility_Lambda([this]() { return Page == EPage::Main ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				BuildMainPanel()
			]
		]

		// settings page: centred panel
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(1080.f).HeightOverride(780.f)
			.Visibility_Lambda([this]() { return Page == EPage::Settings ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				BuildSettingsPanel()
			]
		]
	];
}

// ============================================================================ building blocks

TSharedRef<SWidget> SParkourMenu::MakeMenuButton(const FText& Label, FOnClicked OnClicked)
{
	return SNew(SButton)
		.ButtonStyle(&MenuButtonStyle)
		.ContentPadding(FMargin(28.f, 15.f))
		.HAlign(HAlign_Left)
		.OnClicked(OnClicked)
		[
			SNew(STextBlock).Text(Label).Font(ParkourUI::Font(27)).ColorAndOpacity(FSlateColor::UseForeground())
		];
}

TSharedRef<SWidget> SParkourMenu::MakeFooterButton(const FText& Label, FOnClicked OnClicked)
{
	return SNew(SButton)
		.ButtonStyle(&FooterButtonStyle)
		.ContentPadding(FMargin(24.f, 11.f))
		.OnClicked(OnClicked)
		[
			SNew(STextBlock).Text(Label).Font(ParkourUI::Font(18)).ColorAndOpacity(FSlateColor::UseForeground())
		];
}

TSharedRef<SWidget> SParkourMenu::MakeTab(const FText& Label, int32 TabIndex)
{
	return SNew(SButton)
		.ButtonStyle(&TabButtonStyle)
		.ContentPadding(FMargin(18.f, 8.f))
		.OnClicked_Lambda([this, TabIndex]() { ActiveTab = TabIndex; ConflictMessage = FText::GetEmpty(); return FReply::Handled(); })
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Text(Label).Font(ParkourUI::Font(19))
				.ColorAndOpacity_Lambda([this, TabIndex]() { return FSlateColor(ActiveTab == TabIndex ? ParkourUI::ColAccent() : ParkourUI::ColMuted()); })
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 6.f, 0.f, 0.f))
			[
				SNew(SBox).HeightOverride(3.f)
				[
					SNew(SBorder).BorderImage(&AccentBrush)
					.Visibility_Lambda([this, TabIndex]() { return ActiveTab == TabIndex ? EVisibility::HitTestInvisible : EVisibility::Hidden; })
				]
			]
		];
}

TSharedRef<SWidget> SParkourMenu::MakeRow(const FText& Label, TSharedRef<SWidget> Control)
{
	return SNew(SBorder)
		.BorderImage(&RowBrush)
		.Padding(FMargin(24.f, 10.f, 18.f, 10.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(Label).Font(ParkourUI::Font(21, false)).ColorAndOpacity(FSlateColor(ParkourUI::ColText()))
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				Control
			]
		];
}

TSharedRef<SWidget> SParkourMenu::MakeCycler(TFunction<FText()> GetText, TFunction<void(int32)> Step)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SButton)
			.ButtonStyle(&ArrowButtonStyle)
			.ContentPadding(FMargin(16.f, 6.f))
			.OnClicked_Lambda([Step]() { Step(-1); return FReply::Handled(); })
			[
				SNew(STextBlock).Text(PK_TEXT("<")).Font(ParkourUI::Font(22)).ColorAndOpacity(FSlateColor::UseForeground())
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(270.f)
			[
				SNew(STextBlock)
				.Text_Lambda([GetText]() { return GetText(); })
				.Font(ParkourUI::Font(21))
				.Justification(ETextJustify::Center)
				.ColorAndOpacity(FSlateColor(ParkourUI::ColAccent()))
			]
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SButton)
			.ButtonStyle(&ArrowButtonStyle)
			.ContentPadding(FMargin(16.f, 6.f))
			.OnClicked_Lambda([Step]() { Step(+1); return FReply::Handled(); })
			[
				SNew(STextBlock).Text(PK_TEXT(">")).Font(ParkourUI::Font(22)).ColorAndOpacity(FSlateColor::UseForeground())
			]
		];
}

// ============================================================================ main / pause page

TSharedRef<SWidget> SParkourMenu::BuildMainPanel()
{
	const bool bPause = (Mode == EParkourMenuMode::Pause);

	TSharedRef<SVerticalBox> Buttons = SNew(SVerticalBox);
	auto AddButton = [&Buttons, this](const FText& Label, FOnClicked OnClicked)
	{
		Buttons->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 12.f))
		[
			MakeMenuButton(Label, OnClicked)
		];
	};

	if (bPause)
	{
		AddButton(PK_TEXT("REPRENDRE"), FOnClicked::CreateLambda([this]() { return HandleResume(); }));
		AddButton(PK_TEXT("PARAM\u00C8TRES"), FOnClicked::CreateLambda([this]() { return HandleOpenSettings(); }));
		AddButton(PK_TEXT("MENU PRINCIPAL"), FOnClicked::CreateLambda([this]() { return HandleToMainMenu(); }));
		AddButton(PK_TEXT("QUITTER LE JEU"), FOnClicked::CreateLambda([this]() { return HandleQuit(); }));
	}
	else
	{
		AddButton(PK_TEXT("JOUER"), FOnClicked::CreateLambda([this]() { return HandlePlay(); }));
		AddButton(PK_TEXT("PARAM\u00C8TRES"), FOnClicked::CreateLambda([this]() { return HandleOpenSettings(); }));
		AddButton(PK_TEXT("QUITTER"), FOnClicked::CreateLambda([this]() { return HandleQuit(); }));
	}

	return SNew(SBorder)
		.BorderImage(&FullBrush)
		.BorderBackgroundColor(FLinearColor(0.02f, 0.025f, 0.03f, 0.82f))
		.Padding(FMargin(0.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(FMargin(110.f, 0.f, 60.f, 0.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock)
					.Text(PK_TEXT("PARKOUR   \u2022   SCORE   \u2022   FLOW"))
					.Font(ParkourUI::Font(17))
					.ColorAndOpacity(FSlateColor(ParkourUI::ColAccent()))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 6.f, 0.f, 0.f))
				[
					// shrinks to fit the panel instead of being clipped (the title is wide)
					SNew(SScaleBox)
					.Stretch(EStretch::ScaleToFit)
					.StretchDirection(EStretchDirection::DownOnly)
					.HAlign(HAlign_Left)
					[
						SNew(STextBlock)
						.Text(bPause ? PK_TEXT("PAUSE") : PK_TEXT("MOMENTUM"))
						.Font(ParkourUI::Font(bPause ? 76 : 72))
						.ColorAndOpacity(FSlateColor(ParkourUI::ColText()))
						.ShadowOffset(FVector2D(0.f, 4.f))
						.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.6f))
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 14.f, 0.f, 50.f))
				[
					SNew(SBox).WidthOverride(96.f).HeightOverride(5.f)
					[
						SNew(SBorder).BorderImage(&AccentBrush)
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox).WidthOverride(440.f)
					[
						Buttons
					]
				]
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(3.f)
				[
					SNew(SBorder).BorderImage(&FullBrush).BorderBackgroundColor(FLinearColor(0.97f, 0.66f, 0.20f, 0.55f))
				]
			]
		];
}

// ============================================================================ settings page

TSharedRef<SWidget> SParkourMenu::BuildSettingsPanel()
{
	const FText BackLabel = (Mode == EParkourMenuMode::MainMenu) ? PK_TEXT("RETOUR AU MENU PRINCIPAL") : PK_TEXT("RETOUR");

	return SNew(SBorder)
		.BorderImage(&PanelBrush)
		.Padding(FMargin(44.f, 32.f, 44.f, 28.f))
		[
			SNew(SVerticalBox)

			// header + tabs
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Text(PK_TEXT("PARAM\u00C8TRES")).Font(ParkourUI::Font(40)).ColorAndOpacity(FSlateColor(ParkourUI::ColText()))
				]
				+ SHorizontalBox::Slot().AutoWidth() [ MakeTab(PK_TEXT("GRAPHISMES"), 0) ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(8.f, 0.f, 0.f, 0.f)) [ MakeTab(PK_TEXT("CONTR\u00D4LES"), 1) ]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 14.f, 0.f, 20.f))
			[
				SNew(SBox).HeightOverride(1.f)
				[
					SNew(SBorder).BorderImage(&FullBrush).BorderBackgroundColor(ParkourUI::ColLine())
				]
			]

			// content
			+ SVerticalBox::Slot().FillHeight(1.f)
			[
				SNew(SWidgetSwitcher)
				.WidgetIndex_Lambda([this]() { return ActiveTab; })
				+ SWidgetSwitcher::Slot() [ BuildGraphicsTab() ]
				+ SWidgetSwitcher::Slot() [ BuildControlsTab() ]
			]

			// conflict / error message
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 6.f, 0.f, 6.f))
			[
				SNew(SBox).HeightOverride(26.f)
				[
					SNew(STextBlock)
					.Text_Lambda([this]() { return ConflictMessage; })
					.Font(ParkourUI::Font(18, false))
					.ColorAndOpacity(FSlateColor(ParkourUI::ColDanger()))
				]
			]

			// footer
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					MakeFooterButton(BackLabel, FOnClicked::CreateLambda([this]() { return HandleBack(); }))
				]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SSpacer)
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox)
					.Visibility_Lambda([this]() { return ActiveTab == 1 ? EVisibility::Visible : EVisibility::Collapsed; })
					[
						MakeFooterButton(PK_TEXT("R\u00C9INITIALISER LES CONTR\u00D4LES"), FOnClicked::CreateLambda([this]() { return HandleResetControls(); }))
					]
				]
			]
		];
}

TSharedRef<SWidget> SParkourMenu::BuildGraphicsTab()
{
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	auto Add = [&Box](TSharedRef<SWidget> Row)
	{
		Box->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 9.f)) [ Row ];
	};

	// FOV
	Add(MakeRow(PK_TEXT("Champ de vision (FOV)"),
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(330.f)
			[
				SNew(SSlider)
				.Style(&SliderStyle)
				.Value_Lambda([this]() { const UParkourSettings* S = GetSettings(); return S ? (S->GetFOV() - 60.f) / 60.f : 0.5f; })
				.OnValueChanged_Lambda([this](float V) { if (UParkourSettings* S = GetSettings()) { S->SetFOV(FMath::RoundToFloat(60.f + V * 60.f)); } })
				.OnMouseCaptureEnd_Lambda([this]() { if (const UParkourSettings* S = GetSettings()) { S->SaveCustom(); } })
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(16.f, 0.f, 0.f, 0.f))
		[
			SNew(SBox).WidthOverride(64.f)
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { const UParkourSettings* S = GetSettings(); return S ? FText::AsNumber(FMath::RoundToInt(S->GetFOV())) : FText::GetEmpty(); })
				.Font(ParkourUI::Font(21))
				.Justification(ETextJustify::Right)
				.ColorAndOpacity(FSlateColor(ParkourUI::ColAccent()))
			]
		]));

	// FPS limit
	Add(MakeRow(PK_TEXT("Limite de FPS"), MakeCycler(
		[this]() -> FText
		{
			const UParkourSettings* S = GetSettings();
			const int32 Limit = S ? S->GetFrameRateLimit() : 0;
			return Limit <= 0 ? PK_TEXT("Illimit\u00E9") : FText::FromString(FString::Printf(TEXT("%d FPS"), Limit));
		},
		[this](int32 Dir)
		{
			static const int32 Options[] = { 30, 60, 90, 120, 144, 165, 240, 0 };
			UParkourSettings* S = GetSettings();
			if (!S) { return; }
			const int32 Cur = S->GetFrameRateLimit() <= 0 ? 9999 : S->GetFrameRateLimit();
			int32 Idx = 0, Best = TNumericLimits<int32>::Max();
			for (int32 i = 0; i < UE_ARRAY_COUNT(Options); ++i)
			{
				const int32 Diff = FMath::Abs((Options[i] == 0 ? 9999 : Options[i]) - Cur);
				if (Diff < Best) { Best = Diff; Idx = i; }
			}
			Idx = (Idx + Dir + UE_ARRAY_COUNT(Options)) % UE_ARRAY_COUNT(Options);
			S->SetFrameRateLimit(Options[Idx]);
			S->ApplyAndSave();
		})));

	// quality
	Add(MakeRow(PK_TEXT("Qualit\u00E9 graphique"), MakeCycler(
		[this]() -> FText
		{
			static const TCHAR* Names[] = { TEXT("Basse"), TEXT("Moyenne"), TEXT("\u00C9lev\u00E9e"), TEXT("\u00C9pique") };
			const UParkourSettings* S = GetSettings();
			return FText::FromString(Names[S ? S->GetQualityLevel() : 3]);
		},
		[this](int32 Dir)
		{
			if (UParkourSettings* S = GetSettings())
			{
				S->SetQualityLevel((S->GetQualityLevel() + Dir + 4) % 4);
				S->ApplyAndSave();
			}
		})));

	// resolution
	Add(MakeRow(PK_TEXT("R\u00E9solution"), MakeCycler(
		[this]() -> FText
		{
			const UParkourSettings* S = GetSettings();
			const FIntPoint R = S ? S->GetResolution() : FIntPoint(1920, 1080);
			return FText::FromString(FString::Printf(TEXT("%d x %d"), R.X, R.Y));
		},
		[this](int32 Dir)
		{
			UParkourSettings* S = GetSettings();
			if (!S || Resolutions.Num() == 0) { return; }
			int32 Idx = Resolutions.IndexOfByKey(S->GetResolution());
			if (Idx == INDEX_NONE) { Idx = 0; }
			Idx = (Idx + Dir + Resolutions.Num()) % Resolutions.Num();
			S->SetResolution(Resolutions[Idx]);
			S->ApplyAndSave();
		})));

	// window mode
	Add(MakeRow(PK_TEXT("Mode d'affichage"), MakeCycler(
		[this]() -> FText
		{
			const UParkourSettings* S = GetSettings();
			switch (S ? S->GetWindowMode() : EWindowMode::WindowedFullscreen)
			{
			case EWindowMode::Fullscreen: return PK_TEXT("Plein \u00E9cran");
			case EWindowMode::Windowed:   return PK_TEXT("Fen\u00EAtr\u00E9");
			default:                      return PK_TEXT("Plein \u00E9cran sans bordure");
			}
		},
		[this](int32 Dir)
		{
			static const EWindowMode::Type Modes[] = { EWindowMode::Fullscreen, EWindowMode::WindowedFullscreen, EWindowMode::Windowed };
			UParkourSettings* S = GetSettings();
			if (!S) { return; }
			int32 Idx = 1;
			for (int32 i = 0; i < UE_ARRAY_COUNT(Modes); ++i)
			{
				if (Modes[i] == S->GetWindowMode()) { Idx = i; }
			}
			Idx = (Idx + Dir + UE_ARRAY_COUNT(Modes)) % UE_ARRAY_COUNT(Modes);
			S->SetWindowMode(Modes[Idx]);
			S->ApplyAndSave();
		})));

	// v-sync
	Add(MakeRow(PK_TEXT("Synchronisation verticale (V-Sync)"), MakeCycler(
		[this]() -> FText
		{
			const UParkourSettings* S = GetSettings();
			return (S && S->IsVSyncEnabled()) ? PK_TEXT("Activ\u00E9e") : PK_TEXT("D\u00E9sactiv\u00E9e");
		},
		[this](int32)
		{
			if (UParkourSettings* S = GetSettings())
			{
				S->SetVSyncEnabled(!S->IsVSyncEnabled());
				S->ApplyAndSave();
			}
		})));

	// note shown only in the editor
	Box->AddSlot().AutoHeight().Padding(FMargin(4.f, 4.f, 0.f, 0.f))
	[
		SNew(STextBlock)
		.Visibility(GIsEditor ? EVisibility::HitTestInvisible : EVisibility::Collapsed)
		.Text(PK_TEXT("Dans l'\u00E9diteur, la r\u00E9solution et le mode d'affichage ne sont appliqu\u00E9s que dans le jeu packag\u00E9."))
		.Font(ParkourUI::Font(15, false))
		.ColorAndOpacity(FSlateColor(ParkourUI::ColMuted()))
	];

	return Box;
}

TSharedRef<SWidget> SParkourMenu::BuildControlsTab()
{
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);

	// apply the mouse settings to the live input right away
	auto ApplyMouse = [this]()
	{
		UParkourSettings* S = GetSettings();
		APlayerController* P = PC.Get();
		if (S && P)
		{
			S->ApplyInputBindings(P);
		}
	};

	// mouse sensitivity
	Box->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 12.f, 9.f))
	[
		MakeRow(PK_TEXT("Sensibilit\u00E9 de la souris"),
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(330.f)
				[
					SNew(SSlider)
					.Style(&SliderStyle)
					.Value_Lambda([this]() { const UParkourSettings* S = GetSettings(); return S ? (S->GetMouseSensitivity() - 0.1f) / 2.9f : 0.31f; })
					.OnValueChanged_Lambda([this, ApplyMouse](float V)
					{
						if (UParkourSettings* S = GetSettings())
						{
							S->SetMouseSensitivity(0.1f + V * 2.9f);
							ApplyMouse();
						}
					})
					.OnMouseCaptureEnd_Lambda([this]() { if (const UParkourSettings* S = GetSettings()) { S->SaveCustom(); } })
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(16.f, 0.f, 0.f, 0.f))
			[
				SNew(SBox).WidthOverride(84.f)
				[
					SNew(STextBlock)
					.Text_Lambda([this]()
					{
						const UParkourSettings* S = GetSettings();
						return S ? FText::FromString(FString::Printf(TEXT("%d %%"), FMath::RoundToInt(S->GetMouseSensitivity() * 100.f))) : FText::GetEmpty();
					})
					.Font(ParkourUI::Font(21))
					.Justification(ETextJustify::Right)
					.ColorAndOpacity(FSlateColor(ParkourUI::ColAccent()))
				]
			])
	];

	// invert vertical axis
	Box->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 12.f, 9.f))
	[
		MakeRow(PK_TEXT("Inverser l'axe vertical (haut / bas)"), MakeCycler(
			[this]() -> FText
			{
				const UParkourSettings* S = GetSettings();
				return (S && S->IsMouseYInverted()) ? PK_TEXT("Activ\u00E9") : PK_TEXT("D\u00E9sactiv\u00E9");
			},
			[this, ApplyMouse](int32)
			{
				if (UParkourSettings* S = GetSettings())
				{
					S->SetMouseYInverted(!S->IsMouseYInverted());
					S->SaveCustom();
					ApplyMouse();
				}
			}))
	];

	// invert horizontal axis
	Box->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 12.f, 9.f))
	[
		MakeRow(PK_TEXT("Inverser l'axe horizontal (gauche / droite)"), MakeCycler(
			[this]() -> FText
			{
				const UParkourSettings* S = GetSettings();
				return (S && S->IsMouseXInverted()) ? PK_TEXT("Activ\u00E9") : PK_TEXT("D\u00E9sactiv\u00E9");
			},
			[this, ApplyMouse](int32)
			{
				if (UParkourSettings* S = GetSettings())
				{
					S->SetMouseXInverted(!S->IsMouseXInverted());
					S->SaveCustom();
					ApplyMouse();
				}
			}))
	];


	for (int32 i = 0; i < static_cast<int32>(EParkourAction::Count); ++i)
	{
		const EParkourAction Action = static_cast<EParkourAction>(i);
		Box->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 12.f, 9.f))
		[
			MakeRow(UParkourSettings::GetActionLabel(Action),
				SNew(SBox).WidthOverride(230.f)
				[
					SNew(SInputKeySelector)
					.ButtonStyle(&KeyButtonStyle)
					.Font(ParkourUI::Font(19))
					.Margin(FMargin(10.f, 7.f))
					.AllowModifierKeys(false)
					.AllowGamepadKeys(false)
					.SelectedKey_Lambda([this, Action]()
					{
						const UParkourSettings* S = GetSettings();
						return FInputChord(S ? S->GetKey(Action) : EKeys::Invalid);
					})
					.OnKeySelected_Lambda([this, Action](const FInputChord& Chord) { OnKeyPicked(Action, Chord.Key); })
				])
		];
	}

	// fixed inputs, shown for information
	Box->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 12.f, 9.f))
	[
		MakeRow(PK_TEXT("Regarder"), SNew(STextBlock).Text(PK_TEXT("Souris  /  stick droit")).Font(ParkourUI::Font(19, false)).ColorAndOpacity(FSlateColor(ParkourUI::ColMuted())))
	];
	Box->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 12.f, 9.f))
	[
		MakeRow(PK_TEXT("Pause"), SNew(STextBlock).Text(PK_TEXT("\u00C9chap  /  P  /  Start")).Font(ParkourUI::Font(19, false)).ColorAndOpacity(FSlateColor(ParkourUI::ColMuted())))
	];
	Box->AddSlot().AutoHeight().Padding(FMargin(4.f, 4.f, 0.f, 0.f))
	[
		SNew(STextBlock)
		.Text(PK_TEXT("Cliquez sur une touche puis appuyez sur la nouvelle touche. \u00C9chap annule."))
		.Font(ParkourUI::Font(15, false))
		.ColorAndOpacity(FSlateColor(ParkourUI::ColMuted()))
	];

	return SNew(SScrollBox)
		+ SScrollBox::Slot()
		[
			Box
		];
}

// ============================================================================ actions

FReply SParkourMenu::HandlePlay()
{
	if (APlayerController* P = PC.Get())
	{
		P->SetInputMode(FInputModeGameOnly());
		P->bShowMouseCursor = false;
		UGameplayStatics::OpenLevel(P, FName(GameLevel()));
	}
	return FReply::Handled();
}

FReply SParkourMenu::HandleQuit()
{
	if (APlayerController* P = PC.Get())
	{
		UKismetSystemLibrary::QuitGame(P, P, EQuitPreference::Quit, false);
	}
	return FReply::Handled();
}

FReply SParkourMenu::HandleResume()
{
	OnCloseDelegate.ExecuteIfBound();
	return FReply::Handled();
}

FReply SParkourMenu::HandleToMainMenu()
{
	if (APlayerController* P = PC.Get())
	{
		UGameplayStatics::SetGamePaused(P, false);
		UGameplayStatics::OpenLevel(P, FName(MainMenuLevel()));
	}
	return FReply::Handled();
}

FReply SParkourMenu::HandleOpenSettings()
{
	Page = EPage::Settings;
	ConflictMessage = FText::GetEmpty();
	return FReply::Handled();
}

FReply SParkourMenu::HandleBack()
{
	Page = EPage::Main;
	ConflictMessage = FText::GetEmpty();
	return FReply::Handled();
}

FReply SParkourMenu::HandleResetControls()
{
	if (UParkourSettings* S = GetSettings())
	{
		S->ResetControls();
		if (APlayerController* P = PC.Get())
		{
			S->ApplyInputBindings(P);
		}
	}
	ConflictMessage = FText::GetEmpty();
	return FReply::Handled();
}

void SParkourMenu::OnKeyPicked(EParkourAction Action, FKey Key)
{
	UParkourSettings* S = GetSettings();
	if (!S)
	{
		return;
	}

	FText Error;
	if (S->TrySetKey(Action, Key, Error))
	{
		ConflictMessage = FText::GetEmpty();
		ConflictTimer = 0.f;
		if (APlayerController* P = PC.Get())
		{
			S->ApplyInputBindings(P);
		}
	}
	else
	{
		ConflictMessage = Error;
		ConflictTimer = 4.f;
	}
}

// ============================================================================ input + animation

FReply SParkourMenu::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	const bool bBack = (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right);
	const bool bPauseToggle = (Mode == EParkourMenuMode::Pause) && (Key == EKeys::P || Key == EKeys::Gamepad_Special_Right);

	if (bBack || bPauseToggle)
	{
		if (Page == EPage::Settings)
		{
			return HandleBack();
		}
		if (Mode == EParkourMenuMode::Pause)
		{
			return HandleResume();
		}
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

void SParkourMenu::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);

	// discreet fade-in
	FadeIn = FMath::Min(1.f, FadeIn + InDeltaTime * 3.5f);
	SetRenderOpacity(FadeIn);

	if (ConflictTimer > 0.f)
	{
		ConflictTimer -= InDeltaTime;
		if (ConflictTimer <= 0.f)
		{
			ConflictMessage = FText::GetEmpty();
		}
	}
}

#undef PK_TEXT
