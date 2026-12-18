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
#include "Rendering/SlateRenderTransform.h"
#include "ParkourAudio.h"

#define PK_TEXT(Str) FText::FromString(TEXT(Str))

UParkourSettings* SParkourMenu::GetSettings() const
{
	return UParkourSettings::Get(PC.Get());
}

void SParkourMenu::PlayUI(const TCHAR* Name, float Volume) const
{
	if (const APlayerController* P = PC.Get())
	{
		ParkourAudio::Play2D(P, Name, Volume);
	}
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

	using namespace ParkourSport;
	const FLinearColor Clear(0.f, 0.f, 0.f, 0.f);

	// ---- button styles: 0 paper strip (list item), 1 footer, 2 highlighter accent
	{
		FButtonStyle Item;
		Item
			.SetNormal(Flat(Paper(), Ink(), 3.f))
			.SetHovered(Flat(Highlighter(), Ink(), 3.f))
			.SetPressed(Flat(PaperDark(), Ink(), 3.f))
			.SetNormalForeground(FSlateColor(Ink()))
			.SetHoveredForeground(FSlateColor(Ink()))
			.SetPressedForeground(FSlateColor(Ink()))
			.SetNormalPadding(FMargin(0.f))
			.SetPressedPadding(FMargin(0.f, 3.f, 0.f, 0.f));
		ColorButtonStyles.Add(Item);

		FButtonStyle Footer;
		Footer
			.SetNormal(Flat(Paper(), Ink(), 3.f))
			.SetHovered(Flat(Highlighter(), Ink(), 3.f))
			.SetPressed(Flat(PaperDark(), Ink(), 3.f))
			.SetNormalForeground(FSlateColor(Ink()))
			.SetHoveredForeground(FSlateColor(Ink()))
			.SetPressedForeground(FSlateColor(Ink()))
			.SetNormalPadding(FMargin(0.f))
			.SetPressedPadding(FMargin(0.f, 2.f, 0.f, 0.f));
		ColorButtonStyles.Add(Footer);

		FButtonStyle Accent;
		Accent
			.SetNormal(Flat(Highlighter(), Ink(), 3.f))
			.SetHovered(Flat(White(), Ink(), 3.f))
			.SetPressed(Flat(PaperDark(), Ink(), 3.f))
			.SetNormalForeground(FSlateColor(Ink()))
			.SetHoveredForeground(FSlateColor(Ink()))
			.SetPressedForeground(FSlateColor(Ink()))
			.SetNormalPadding(FMargin(0.f))
			.SetPressedPadding(FMargin(0.f, 2.f, 0.f, 0.f));
		ColorButtonStyles.Add(Accent);
	}

	TabButtonStyle
		.SetNormal(Flat(Clear))
		.SetHovered(Flat(FLinearColor(1.f, 0.9f, 0.12f, 0.45f)))
		.SetPressed(Flat(FLinearColor(1.f, 0.9f, 0.12f, 0.75f)))
		.SetNormalPadding(FMargin(0.f))
		.SetPressedPadding(FMargin(0.f));

	ArrowButtonStyle
		.SetNormal(Flat(Clear, Ink(), 3.f))
		.SetHovered(Flat(Highlighter(), Ink(), 3.f))
		.SetPressed(Flat(Hot(), Ink(), 3.f))
		.SetNormalForeground(FSlateColor(Ink()))
		.SetHoveredForeground(FSlateColor(Ink()))
		.SetPressedForeground(FSlateColor(Ink()))
		.SetNormalPadding(FMargin(0.f))
		.SetPressedPadding(FMargin(0.f));

	KeyButtonStyle
		.SetNormal(Flat(FLinearColor(1.f, 1.f, 1.f, 0.55f), Ink(), 3.f))
		.SetHovered(Flat(Highlighter(), Ink(), 3.f))
		.SetPressed(Flat(FLinearColor(1.f, 0.55f, 0.35f, 1.f), Ink(), 3.f))
		.SetNormalPadding(FMargin(0.f))
		.SetPressedPadding(FMargin(0.f));

	// slider: thick marker line, round highlighter-yellow knob
	const FSlateRoundedBoxBrush BarBrush = Flat(Ink(), Clear, 0.f, 3.f);
	FSlateRoundedBoxBrush ThumbBrush = Flat(Highlighter(), Ink(), 3.f, 15.f);
	ThumbBrush.ImageSize = FVector2f(30.f, 30.f);
	FSlateRoundedBoxBrush ThumbHoverBrush = Flat(Hot(), Ink(), 3.f, 15.f);
	ThumbHoverBrush.ImageSize = FVector2f(30.f, 30.f);
	SliderStyle
		.SetNormalBarImage(BarBrush)
		.SetHoveredBarImage(BarBrush)
		.SetDisabledBarImage(BarBrush)
		.SetNormalThumbImage(ThumbBrush)
		.SetHoveredThumbImage(ThumbHoverBrush)
		.SetDisabledThumbImage(ThumbBrush)
		.SetBarThickness(7.f);

	// ---- layout
	const bool bMain = (Mode == EParkourMenuMode::MainMenu);

	// soft dark veil on the left so the paper and the lettering read over the 3D scene
	TSharedRef<SHorizontalBox> Fade = SNew(SHorizontalBox);
	Fade->AddSlot().AutoWidth()
	[
		SNew(SBox).WidthOverride(bMain ? 640.f : 99999.f)
		[
			SNew(SBorder).BorderImage(&FullBrush).BorderBackgroundColor(FLinearColor(0.02f, 0.015f, 0.03f, bMain ? 0.42f : 0.62f))
		]
	];
	if (bMain)
	{
		const int32 Strips = 22;
		for (int32 i = 0; i < Strips; ++i)
		{
			const float T = static_cast<float>(i) / static_cast<float>(Strips);
			Fade->AddSlot().AutoWidth()
			[
				SNew(SBox).WidthOverride(26.f)
				[
					SNew(SBorder).BorderImage(&FullBrush).BorderBackgroundColor(FLinearColor(0.02f, 0.015f, 0.03f, 0.42f * (1.f - T) * (1.f - T)))
				]
			];
		}
	}

	ChildSlot
	[
		SNew(SOverlay)

		+ SOverlay::Slot().HAlign(bMain ? HAlign_Left : HAlign_Fill)
		[
			Fade
		]

		// main page
		+ SOverlay::Slot().HAlign(bMain ? HAlign_Left : HAlign_Center).VAlign(VAlign_Center).Padding(FMargin(bMain ? 110.f : 0.f, 0.f, 0.f, 0.f))
		[
			SNew(SBox)
			.Visibility_Lambda([this]() { return Page == EPage::Main ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				BuildMainPanel()
			]
		]

		// settings page
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(FMargin(30.f, 40.f))
		[
			SNew(SBox).WidthOverride(1180.f).HeightOverride(800.f)
			.Visibility_Lambda([this]() { return Page == EPage::Settings ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				BuildSettingsPanel()
			]
		]
	];
}

// ============================================================================ building blocks

TSharedRef<SWidget> SParkourMenu::Tilt(TSharedRef<SWidget> Content, float Degrees) const
{
	return SNew(SBox)
		.RenderTransform(FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(Degrees))))
		.RenderTransformPivot(FVector2D(0.5, 0.5))
		[
			Content
		];
}

TSharedRef<SWidget> SParkourMenu::Shadowed(TSharedRef<SWidget> Content, const FLinearColor& ShadowColor, float Offset) const
{
	if (Offset <= 0.f)
	{
		return Content;
	}
	return SNew(SOverlay)
		+ SOverlay::Slot().Padding(FMargin(Offset, Offset, 0.f, 0.f))
		[
			SNew(SBorder).BorderImage(&FullBrush).BorderBackgroundColor(ShadowColor)
		]
		+ SOverlay::Slot().Padding(FMargin(0.f, 0.f, Offset, Offset))
		[
			Content
		];
}

TSharedRef<SWidget> SParkourMenu::MakeMenuButton(const FText& Label, FOnClicked OnClicked, int32 /*ColorIndex*/)
{
	return Shadowed(
		SNew(SButton)
		.ButtonStyle(&ColorButtonStyles[0])
		.ContentPadding(FMargin(28.f, 9.f, 28.f, 7.f))
		.HAlign(HAlign_Left)
		.OnHovered_Lambda([this]() { PlayUI(TEXT("SFX_UI_Hover")); })
		.OnClicked_Lambda([this, OnClicked]() { PlayUI(TEXT("SFX_UI_Click")); return OnClicked.IsBound() ? OnClicked.Execute() : FReply::Handled(); })
		[
			SNew(STextBlock).Text(Label).Font(ParkourSport::Marker(38)).ColorAndOpacity(FSlateColor::UseForeground())
		],
		ParkourSport::Ink(), 7.f);
}

TSharedRef<SWidget> SParkourMenu::MakeFooterButton(const FText& Label, FOnClicked OnClicked, int32 ColorIndex)
{
	return Shadowed(
		SNew(SButton)
		.ButtonStyle(&ColorButtonStyles[ColorIndex == 2 ? 2 : 1])
		.ContentPadding(FMargin(22.f, 8.f, 22.f, 6.f))
		.OnHovered_Lambda([this]() { PlayUI(TEXT("SFX_UI_Hover")); })
		.OnClicked_Lambda([this, OnClicked]() { PlayUI(TEXT("SFX_UI_Back")); return OnClicked.IsBound() ? OnClicked.Execute() : FReply::Handled(); })
		[
			SNew(STextBlock).Text(Label).Font(ParkourSport::Marker(20)).ColorAndOpacity(FSlateColor::UseForeground())
		],
		ParkourSport::Ink(), 5.f);
}

TSharedRef<SWidget> SParkourMenu::MakeTab(const FText& Label, int32 TabIndex)
{
	return SNew(SButton)
		.ButtonStyle(&TabButtonStyle)
		.ContentPadding(FMargin(0.f))
		.OnHovered_Lambda([this]() { PlayUI(TEXT("SFX_UI_Hover"), 0.6f); })
		.OnClicked_Lambda([this, TabIndex]()
		{
			PlayUI(TEXT("SFX_UI_Click"));
			ActiveTab = TabIndex;
			ConflictMessage = FText::GetEmpty();
			return FReply::Handled();
		})
		[
			SNew(SBorder)
			.BorderImage(&FullBrush)
			.Padding(FMargin(18.f, 8.f, 18.f, 5.f))
			.BorderBackgroundColor_Lambda([this, TabIndex]() { return ActiveTab == TabIndex ? ParkourSport::Highlighter() : FLinearColor(0.f, 0.f, 0.f, 0.f); })
			[
				SNew(STextBlock).Text(Label).Font(ParkourSport::Marker(22))
				.ColorAndOpacity_Lambda([this, TabIndex]() { return FSlateColor(ActiveTab == TabIndex ? ParkourSport::Ink() : ParkourSport::Pencil()); })
			]
		];
}

TSharedRef<SWidget> SParkourMenu::MakeRow(const FText& Label, TSharedRef<SWidget> Control, int32 /*ColorIndex*/)
{
	// a line of the notebook: label on the left, control on the right, hand-drawn rule underneath
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(FMargin(6.f, 8.f, 12.f, 6.f))
			[
				SNew(STextBlock).Text(Label).Font(ParkourSport::Marker(23)).ColorAndOpacity(FSlateColor(ParkourSport::Ink()))
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.f, 4.f, 6.f, 4.f))
			[
				Control
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).HeightOverride(3.f)
			[
				SNew(SBorder).BorderImage(&FullBrush).BorderBackgroundColor(FLinearColor(0.045f, 0.04f, 0.05f, 0.55f))
			]
		];
}

TSharedRef<SWidget> SParkourMenu::MakeCycler(TFunction<FText()> GetText, TFunction<void(int32)> Step)
{
	auto MakeArrow = [this, Step](const TCHAR* Glyph, int32 Dir) -> TSharedRef<SWidget>
	{
		return SNew(SButton)
			.ButtonStyle(&ArrowButtonStyle)
			.ContentPadding(FMargin(15.f, 3.f, 15.f, 1.f))
			.OnHovered_Lambda([this]() { PlayUI(TEXT("SFX_UI_Hover"), 0.6f); })
			.OnClicked_Lambda([this, Step, Dir]() { PlayUI(TEXT("SFX_UI_Click")); Step(Dir); return FReply::Handled(); })
			[
				SNew(STextBlock).Text(FText::FromString(Glyph)).Font(ParkourSport::Marker(26)).ColorAndOpacity(FSlateColor::UseForeground())
			];
	};

	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth() [ MakeArrow(TEXT("<"), -1) ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(280.f)
			[
				SNew(STextBlock)
				.Text_Lambda([GetText]() { return GetText(); })
				.Font(ParkourSport::Marker(23))
				.Justification(ETextJustify::Center)
				.ColorAndOpacity(FSlateColor(ParkourSport::Hot()))
			]
		]
		+ SHorizontalBox::Slot().AutoWidth() [ MakeArrow(TEXT(">"), +1) ];
}

TSharedRef<SWidget> SParkourMenu::MakeSlider(TFunction<float()> GetNormalized, TFunction<void(float)> SetNormalized, TFunction<void()> OnEnd, TFunction<FText()> GetLabel, float Width)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(Width)
			[
				SNew(SSlider)
				.Style(&SliderStyle)
				.Value_Lambda([GetNormalized]() { return GetNormalized(); })
				.OnValueChanged_Lambda([SetNormalized](float V) { SetNormalized(V); })
				.OnMouseCaptureEnd_Lambda([OnEnd]() { OnEnd(); })
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(18.f, 0.f, 0.f, 0.f))
		[
			SNew(SBox).WidthOverride(100.f)
			[
				SNew(STextBlock)
				.Text_Lambda([GetLabel]() { return GetLabel(); })
				.Font(ParkourSport::Marker(25))
				.Justification(ETextJustify::Right)
				.ColorAndOpacity(FSlateColor(ParkourSport::Hot()))
			]
		];
}

TSharedRef<SWidget> SParkourMenu::MakeVolumeRow(const FText& Label, float ParkourAudio::FLevels::* Member, const TCHAR* PreviewSound, int32 ColorIndex)
{
	return MakeRow(Label,
		MakeSlider(
			[Member]() { return ParkourAudio::Levels().*Member; },
			[Member](float V)
			{
				ParkourAudio::Levels().*Member = FMath::Clamp(FMath::RoundToFloat(V * 20.f) / 20.f, 0.f, 1.f); // steps of 5 %
				ParkourAudio::RefreshMusic();
			},
			[this, PreviewSound]()
			{
				ParkourAudio::SaveLevels();
				if (PreviewSound && *PreviewSound)
				{
					PlayUI(PreviewSound, 1.f);
				}
			},
			[Member]() { return FText::FromString(FString::Printf(TEXT("%d %%"), FMath::RoundToInt((ParkourAudio::Levels().*Member) * 100.f))); }),
		ColorIndex);
}

// ============================================================================ main / pause page

TSharedRef<SWidget> SParkourMenu::BuildMainPanel()
{
	const bool bPause = (Mode == EParkourMenuMode::Pause);

	TSharedRef<SVerticalBox> Buttons = SNew(SVerticalBox);
	int32 Count = 0;
	auto AddButton = [&Buttons, this, &Count](const FText& Label, FOnClicked OnClicked)
	{
		// every strip is slightly crooked and pushed a bit differently, like stickers on a notebook
		static const float Angles[] = { -1.8f, 1.2f, -0.9f, 1.5f };
		static const float Indents[] = { 0.f, 34.f, 10.f, 44.f };
		const int32 K = Count++ % 4;
		Buttons->AddSlot().AutoHeight().Padding(FMargin(Indents[K], 0.f, 0.f, 16.f))
		[
			SNew(SBox).WidthOverride(440.f)
			[
				Tilt(MakeMenuButton(Label, OnClicked, 0), Angles[K])
			]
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

	const FText TitleText = bPause ? PK_TEXT("PAUSE") : PK_TEXT("MOMENTUM");
	const int32 TitleSize = bPause ? 124 : 112;

	// tag-style title: red copy offset behind, white letters with a thick black outline on top
	TSharedRef<SWidget> Title =
		SNew(SOverlay)
		+ SOverlay::Slot().Padding(FMargin(10.f, 10.f, 0.f, 0.f))
		[
			SNew(STextBlock).Text(TitleText).Font(ParkourSport::MarkerOutlined(TitleSize, ParkourSport::Hot(), 8)).ColorAndOpacity(FSlateColor(ParkourSport::Hot()))
		]
		+ SOverlay::Slot().Padding(FMargin(0.f, 0.f, 10.f, 10.f))
		[
			SNew(STextBlock).Text(TitleText).Font(ParkourSport::MarkerOutlined(TitleSize, ParkourSport::Ink(), 8)).ColorAndOpacity(FSlateColor(ParkourSport::White()))
		];

	return SNew(SBox).WidthOverride(620.f)
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SScaleBox)
				.Stretch(EStretch::ScaleToFit)
				.StretchDirection(EStretchDirection::DownOnly)
				.HAlign(HAlign_Left)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth() [ Tilt(Title, -3.f) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(FMargin(6.f, 0.f, 0.f, 0.f))
					[
						Tilt(SNew(STextBlock).Text(PK_TEXT("!!")).Font(ParkourSport::MarkerOutlined(76, ParkourSport::Ink(), 5)).ColorAndOpacity(FSlateColor(ParkourSport::Highlighter())), 12.f)
					]
				]
			]

			// red scribble under the title
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(8.f, -6.f, 0.f, 0.f))
			[
				SNew(SBox).WidthOverride(520.f)
				.Clipping(EWidgetClipping::ClipToBounds)
				[
					SNew(STextBlock).Text(PK_TEXT("~~~~~~~~~~~~~~~~~~~~~")).Font(ParkourSport::MarkerOutlined(44, ParkourSport::Ink(), 3)).ColorAndOpacity(FSlateColor(ParkourSport::Hot()))
				]
			]

			// highlighter label stuck on with tape
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(10.f, 8.f, 0.f, 44.f))
			[
				Tilt(
					Shadowed(
						SNew(SBorder).BorderImage(&PillBrush).Padding(FMargin(20.f, 6.f, 20.f, 4.f))
						[
							SNew(STextBlock)
							.Text(bPause ? PK_TEXT("JEU EN PAUSE") : PK_TEXT("PARKOUR  \u2022  COMBOS  \u2022  FLOW"))
							.Font(ParkourSport::Marker(23))
							.ColorAndOpacity(FSlateColor(ParkourSport::Ink()))
						],
						ParkourSport::Ink(), 5.f),
					1.8f)
			]

			+ SVerticalBox::Slot().AutoHeight()
			[
				Buttons
			]

			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(12.f, 22.f, 0.f, 0.f))
			[
				Tilt(
					SNew(STextBlock)
					.Text(bPause ? PK_TEXT("\u00C9CHAP = REPRENDRE") : PK_TEXT("\u00C9CHAP = RETOUR"))
					.Font(ParkourSport::MarkerOutlined(20, ParkourSport::Ink(), 4))
					.ColorAndOpacity(FSlateColor(ParkourSport::White())),
					-1.f)
			]
		];
}

// ============================================================================ settings page

TSharedRef<SWidget> SParkourMenu::BuildSettingsPanel()
{
	const FText BackLabel = (Mode == EParkourMenuMode::MainMenu) ? PK_TEXT("< RETOUR AU MENU") : PK_TEXT("< RETOUR");

	return Shadowed(
		SNew(SBorder)
		.BorderImage(&PanelBrush)
		.Padding(FMargin(0.f))
		[
			SNew(SVerticalBox)

			// header: marker title on a highlighter stripe, tabs on the right
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(FMargin(40.f, 28.f, 0.f, 0.f))
				[
					Tilt(
						SNew(SOverlay)
						+ SOverlay::Slot().Padding(FMargin(0.f, 26.f, 36.f, 0.f))
						[
							SNew(SBorder).BorderImage(&FullBrush).BorderBackgroundColor(FLinearColor(1.f, 0.9f, 0.12f, 0.95f))
						]
						+ SOverlay::Slot()
						[
							SNew(STextBlock).Text(PK_TEXT("PARAM\u00C8TRES")).Font(ParkourSport::Marker(52)).ColorAndOpacity(FSlateColor(ParkourSport::Ink()))
						],
						-1.6f)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom) [ MakeTab(PK_TEXT("GRAPHISMES"), 0) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(FMargin(4.f, 0.f, 0.f, 0.f)) [ MakeTab(PK_TEXT("AUDIO"), 1) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(FMargin(4.f, 0.f, 30.f, 0.f)) [ MakeTab(PK_TEXT("CONTR\u00D4LES"), 2) ]
			]

			// hand-drawn wavy rule
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(30.f, 2.f, 30.f, 0.f))
			[
				SNew(SBox).HeightOverride(34.f).Clipping(EWidgetClipping::ClipToBounds)
				[
					SNew(STextBlock).Text(PK_TEXT("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~")).Font(ParkourSport::Marker(30)).ColorAndOpacity(FSlateColor(ParkourSport::Hot()))
				]
			]

			// content
			+ SVerticalBox::Slot().FillHeight(1.f).Padding(FMargin(44.f, 12.f, 32.f, 0.f))
			[
				SNew(SWidgetSwitcher)
				.WidgetIndex_Lambda([this]() { return ActiveTab; })
				+ SWidgetSwitcher::Slot() [ BuildGraphicsTab() ]
				+ SWidgetSwitcher::Slot() [ BuildAudioTab() ]
				+ SWidgetSwitcher::Slot() [ BuildControlsTab() ]
			]

			// conflict / error message
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(44.f, 6.f, 32.f, 6.f))
			[
				SNew(SBox).HeightOverride(28.f)
				[
					SNew(STextBlock)
					.Text_Lambda([this]() { return ConflictMessage; })
					.Font(ParkourSport::Marker(20))
					.ColorAndOpacity(FSlateColor(ParkourSport::Hot()))
				]
			]

			// footer
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(44.f, 0.f, 50.f, 30.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					Tilt(MakeFooterButton(BackLabel, FOnClicked::CreateLambda([this]() { return HandleBack(); }), 1), -1.5f)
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
						Tilt(MakeFooterButton(PK_TEXT("R\u00C9INITIALISER L'AUDIO"), FOnClicked::CreateLambda([this]() { return HandleResetAudio(); }), 2), 1.4f)
					]
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox)
					.Visibility_Lambda([this]() { return ActiveTab == 2 ? EVisibility::Visible : EVisibility::Collapsed; })
					[
						Tilt(MakeFooterButton(PK_TEXT("R\u00C9INITIALISER LES CONTR\u00D4LES"), FOnClicked::CreateLambda([this]() { return HandleResetControls(); }), 2), 1.4f)
					]
				]
			]
		],
		ParkourSport::Ink(), 12.f);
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
				.Font(ParkourSport::Marker(21))
				.Justification(ETextJustify::Right)
				.ColorAndOpacity(FSlateColor(ParkourSport::Hot()))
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
		.Font(ParkourSport::Marker(15, false))
		.ColorAndOpacity(FSlateColor(ParkourSport::Pencil()))
	];

	return Box;
}

TSharedRef<SWidget> SParkourMenu::BuildAudioTab()
{
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	auto Add = [&Box](TSharedRef<SWidget> Row)
	{
		Box->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 12.f, 12.f)) [ Row ];
	};

	Add(MakeVolumeRow(PK_TEXT("Volume g\u00E9n\u00E9ral"), &ParkourAudio::FLevels::Master, TEXT("SFX_Bank"), 0));
	Add(MakeVolumeRow(PK_TEXT("Musique"), &ParkourAudio::FLevels::Music, TEXT(""), 1));
	Add(MakeVolumeRow(PK_TEXT("Effets (tricks, combos, points)"), &ParkourAudio::FLevels::Sfx, TEXT("SFX_Trick"), 2));
	Add(MakeVolumeRow(PK_TEXT("Interface (menus, boutons)"), &ParkourAudio::FLevels::Ui, TEXT("SFX_UI_Click"), 3));

	Box->AddSlot().AutoHeight().Padding(FMargin(4.f, 6.f, 0.f, 0.f))
	[
		SNew(STextBlock)
		.Text(PK_TEXT("Les r\u00E9glages sont enregistr\u00E9s automatiquement. Rel\u00E2che le curseur pour entendre un aper\u00E7u."))
		.Font(ParkourSport::Marker(16, false))
		.ColorAndOpacity(FSlateColor(ParkourSport::Pencil()))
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
					.Font(ParkourSport::Marker(21))
					.Justification(ETextJustify::Right)
					.ColorAndOpacity(FSlateColor(ParkourSport::Hot()))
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
					.Font(ParkourSport::Marker(19))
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
		MakeRow(PK_TEXT("Regarder"), SNew(STextBlock).Text(PK_TEXT("Souris  /  stick droit")).Font(ParkourSport::Marker(19, false)).ColorAndOpacity(FSlateColor(ParkourSport::Pencil())))
	];
	Box->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 12.f, 9.f))
	[
		MakeRow(PK_TEXT("Pause"), SNew(STextBlock).Text(PK_TEXT("\u00C9chap  /  P  /  Start")).Font(ParkourSport::Marker(19, false)).ColorAndOpacity(FSlateColor(ParkourSport::Pencil())))
	];
	Box->AddSlot().AutoHeight().Padding(FMargin(4.f, 4.f, 0.f, 0.f))
	[
		SNew(STextBlock)
		.Text(PK_TEXT("Cliquez sur une touche puis appuyez sur la nouvelle touche. \u00C9chap annule."))
		.Font(ParkourSport::Marker(15, false))
		.ColorAndOpacity(FSlateColor(ParkourSport::Pencil()))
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

FReply SParkourMenu::HandleResetAudio()
{
	ParkourAudio::ResetLevels();
	ParkourAudio::RefreshMusic();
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
			PlayUI(TEXT("SFX_UI_Back"));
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

	BlinkTime += InDeltaTime;

	// quick fade-in
	FadeIn = FMath::Min(1.f, FadeIn + InDeltaTime * 4.5f);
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
