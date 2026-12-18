#include "ParkourHUDWidget.h"
#include "ParkourScoreSubsystem.h"
#include "ParkourSettings.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Text/STextBlock.h"
#include "Rendering/SlateRenderTransform.h"

#define PK_TEXT(Str) FText::FromString(TEXT(Str))

namespace
{
	FSlateRenderTransform PunchTransform(float Scale)
	{
		return FSlateRenderTransform(FScale2D(Scale, Scale));
	}
}

UParkourScoreSubsystem* SParkourHUD::GetSub() const
{
	const APlayerController* P = PC.Get();
	UWorld* World = P ? P->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UParkourScoreSubsystem>() : nullptr;
}

UParkourSettings* SParkourHUD::GetSettings() const
{
	return UParkourSettings::Get(PC.Get());
}

void SParkourHUD::Construct(const FArguments& InArgs)
{
	PC = InArgs._PlayerController;

	ChildSlot
	[
		SNew(SOverlay)

		// top-left: score + zone, combo, trick feed
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(FMargin(48.f, 40.f, 0.f, 0.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight() [ BuildScorePanel() ]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 14.f, 0.f, 0.f)) [ BuildComboPanel() ]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 6.f, 0.f, 0.f)) [ BuildFeed() ]
		]

		// banner (zone unlocked / bail)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(FMargin(0.f, 170.f, 0.f, 0.f))
		[
			BuildBanner()
		]

		// bottom centre: next objective
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(FMargin(0.f, 0.f, 0.f, 44.f))
		[
			BuildObjective()
		]

		// bottom left: speed
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(FMargin(48.f, 0.f, 0.f, 44.f))
		[
			BuildSpeed()
		]

		// bottom right: key hints
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(FMargin(0.f, 0.f, 48.f, 44.f))
		[
			BuildHints()
		]
	];
}

// ---------------------------------------------------------------- helpers

TSharedRef<SWidget> SParkourHUD::Tilt(TSharedRef<SWidget> Content, float Degrees) const
{
	return SNew(SBox)
		.RenderTransform(FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(Degrees))))
		.RenderTransformPivot(FVector2D(0.5, 0.5))
		[
			Content
		];
}

TSharedRef<SWidget> SParkourHUD::Card(TSharedRef<SWidget> Content, float Degrees, float Shadow) const
{
	TSharedRef<SWidget> Shadowed = SNew(SOverlay)
		+ SOverlay::Slot().Padding(FMargin(Shadow, Shadow, 0.f, 0.f))
		[
			SNew(SBorder).BorderImage(&ShadowBrush)
		]
		+ SOverlay::Slot().Padding(FMargin(0.f, 0.f, Shadow, Shadow))
		[
			Content
		];
	return Tilt(Shadowed, Degrees);
}

// ---------------------------------------------------------------- score + zone

TSharedRef<SWidget> SParkourHUD::BuildScorePanel()
{
	return Card(
		SNew(SBorder)
		.BorderImage(&PanelBrush)
		.Padding(FMargin(0.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(14.f)
				[
					SNew(SBorder).BorderImage(&AccentBrush)
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(18.f, 10.f, 34.f, 12.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Text(PK_TEXT("SCORE")).Font(ParkourSport::Marker(18)).ColorAndOpacity(FSlateColor(ParkourSport::Pencil()))
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox).MinDesiredWidth(250.f)
					[
						SNew(STextBlock)
						.Text_Lambda([this]() { return FText::AsNumber(FMath::RoundToInt(DisplayedScore)); })
						.Font(ParkourSport::Marker(62))
						.ColorAndOpacity(FSlateColor(ParkourSport::Ink()))
						.RenderTransformPivot(FVector2D(0.f, 0.5f))
						.RenderTransform_Lambda([this]() { return TOptional<FSlateRenderTransform>(PunchTransform(1.f + 0.16f * ScorePunch)); })
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 2.f, 0.f, 0.f))
				[
					SNew(SHorizontalBox)
					.Visibility_Lambda([this]()
					{
						const UParkourScoreSubsystem* S = GetSub();
						return (S && !S->GetCurrentZoneName().IsEmpty()) ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
					})
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.f, 0.f, 10.f, 0.f))
					[
						SNew(SBox).WidthOverride(14.f).HeightOverride(14.f)
						[
							SNew(SBorder).BorderImage(&DotBrush)
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this]()
						{
							const UParkourScoreSubsystem* S = GetSub();
							return S ? FText::FromString(S->GetCurrentZoneName().ToUpper()) : FText::GetEmpty();
						})
						.Font(ParkourSport::Marker(22))
						.ColorAndOpacity(FSlateColor(ParkourSport::Hot()))
					]
				]
			]
		],
		-1.2f, 8.f);
}

// ---------------------------------------------------------------- combo

TSharedRef<SWidget> SParkourHUD::BuildComboPanel()
{
	const float InnerWidth = 320.f;

	return SNew(SBox)
		.WidthOverride(InnerWidth + 52.f)
		.Visibility_Lambda([this]()
		{
			const UParkourScoreSubsystem* S = GetSub();
			return (S && S->GetComboTrickCount() > 0) ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
		})
		[
			Card(
			SNew(SBorder)
			.BorderImage(&PanelBrush)
			.Padding(FMargin(22.f, 12.f, 22.f, 16.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						SNew(STextBlock).Text(PK_TEXT("COMBO")).Font(ParkourSport::Marker(18)).ColorAndOpacity(FSlateColor(ParkourSport::Pencil()))
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						Tilt(
							SNew(SBorder).BorderImage(&BadgeBrush).Padding(FMargin(12.f, 2.f, 12.f, 1.f))
							[
								SNew(STextBlock)
								.Text_Lambda([this]()
								{
									const UParkourScoreSubsystem* S = GetSub();
									return S ? FText::FromString(FString::Printf(TEXT("x%d"), S->GetComboMultiplier())) : FText::GetEmpty();
								})
								.Font(ParkourSport::Marker(30))
								.ColorAndOpacity(FSlateColor(ParkourSport::Ink()))
							],
							4.f)
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock)
					.Text_Lambda([this]()
					{
						const UParkourScoreSubsystem* S = GetSub();
						return S ? FText::AsNumber(static_cast<int32>(S->GetComboScore())) : FText::GetEmpty();
					})
					.Font(ParkourSport::Marker(58))
					.ColorAndOpacity(FSlateColor(ParkourSport::Hot()))
					.RenderTransformPivot(FVector2D(0.f, 0.5f))
					.RenderTransform_Lambda([this]() { return TOptional<FSlateRenderTransform>(PunchTransform(1.f + 0.14f * ComboPunch)); })
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock)
					.Text_Lambda([this]()
					{
						const UParkourScoreSubsystem* S = GetSub();
						return S ? FText::FromString(FString::Printf(TEXT("%s  x  %d"), *FText::AsNumber(static_cast<int32>(S->GetComboBase())).ToString(), S->GetComboMultiplier())) : FText::GetEmpty();
					})
					.Font(ParkourSport::Marker(20))
					.ColorAndOpacity(FSlateColor(ParkourSport::Pencil()))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 10.f, 0.f, 0.f))
				[
					// timer bar: full + blue while in the air, shrinking + red on the ground
					SNew(SOverlay)
					+ SOverlay::Slot()
					[
						SNew(SBox).HeightOverride(16.f)
						[
							SNew(SBorder).BorderImage(&BarBgBrush)
						]
					]
					+ SOverlay::Slot().HAlign(HAlign_Left)
					[
						SNew(SBox).HeightOverride(16.f)
						.WidthOverride_Lambda([this, InnerWidth]() -> FOptionalSize
						{
							const UParkourScoreSubsystem* S = GetSub();
							float Ratio = 0.f;
							if (S)
							{
								Ratio = S->IsComboHeld() ? 1.f : FMath::Clamp(S->GetComboTimeRemaining() / FMath::Max(S->ComboTimeout, 0.01f), 0.f, 1.f);
							}
							return FOptionalSize(FMath::Max(8.f, InnerWidth * Ratio));
						})
						[
							SNew(SBorder).BorderImage(&BarFillBrush)
							.BorderBackgroundColor_Lambda([this]()
							{
								const UParkourScoreSubsystem* S = GetSub();
								return FSlateColor((S && S->IsComboHeld()) ? ParkourSport::Blue() : ParkourSport::Hot());
							})
						]
					]
				]
			],
			1.0f, 8.f)
		];
}

// ---------------------------------------------------------------- trick feed

TSharedRef<SWidget> SParkourHUD::BuildFeed()
{
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	for (int32 i = 0; i < FeedRows; ++i)
	{
		Box->AddSlot().AutoHeight().Padding(FMargin(0.f, 5.f, 0.f, 0.f))
		[
			Tilt(
				SAssignNew(FeedRowWidgets[i], SBorder)
				.BorderImage(&FeedBrush)
				.Padding(FMargin(14.f, 3.f, 18.f, 4.f))
				.Visibility(EVisibility::Collapsed)
				[
					SAssignNew(FeedTexts[i], STextBlock)
					.Text(FText::GetEmpty())
					.Font(ParkourSport::Marker(22))
				],
				(i % 2 == 0) ? -1.1f : 0.9f)
		];
	}
	return Box;
}

// ---------------------------------------------------------------- banner

TSharedRef<SWidget> SParkourHUD::BuildBanner()
{
	return Tilt(
		SAssignNew(BannerText, STextBlock)
		.Visibility_Lambda([this]()
		{
			const UParkourScoreSubsystem* S = GetSub();
			return (S && S->GetBannerTimeLeft() > 0.f) ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
		})
		.Text_Lambda([this]()
		{
			const UParkourScoreSubsystem* S = GetSub();
			return S ? FText::FromString(S->GetBannerText().ToUpper()) : FText::GetEmpty();
		})
		.Font(ParkourSport::MarkerOutlined(80, ParkourSport::Ink(), 9))
		.ColorAndOpacity_Lambda([this]()
		{
			const UParkourScoreSubsystem* S = GetSub();
			FLinearColor C = S ? S->GetBannerColor() : FLinearColor::White;
			C.A = 1.f;
			return FSlateColor(C);
		})
		.RenderTransformPivot(FVector2D(0.5f, 0.5f))
		.RenderTransform_Lambda([this]() { return TOptional<FSlateRenderTransform>(PunchTransform(1.f + 0.35f * FMath::Max(0.f, 1.f - BannerAge / 0.25f))); }),
		-2.5f);
}

// ---------------------------------------------------------------- next objective

TSharedRef<SWidget> SParkourHUD::BuildObjective()
{
	// The card grows with its content (long zone names, big scores); the bar stretches to the card width.
	auto GetRatio = [this]() -> float
	{
		int32 Required = 0;
		FString Name;
		const UParkourScoreSubsystem* S = GetSub();
		if (S && S->GetNextGate(Required, Name))
		{
			return FMath::Clamp(static_cast<float>(S->GetBankedScore()) / FMath::Max(1, Required), 0.f, 1.f);
		}
		return 0.f;
	};

	return SNew(SBox)
		.MinDesiredWidth(640.f)
		[
			Card(
			SNew(SBorder)
			.BorderImage(&PanelBrush)
			.Padding(FMargin(28.f, 10.f, 28.f, 16.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.f, 0.f, 14.f, 0.f))
					[
						SNew(STextBlock)
						.Text_Lambda([this]()
						{
							int32 Required = 0;
							FString Name;
							const UParkourScoreSubsystem* S = GetSub();
							return (S && S->GetNextGate(Required, Name)) ? PK_TEXT("NEXT ZONE") : PK_TEXT("ALL ZONES UNLOCKED");
						})
						.Font(ParkourSport::Marker(18))
						.ColorAndOpacity(FSlateColor(ParkourSport::Pencil()))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this]()
						{
							int32 Required = 0;
							FString Name;
							const UParkourScoreSubsystem* S = GetSub();
							return (S && S->GetNextGate(Required, Name)) ? FText::FromString(Name.ToUpper()) : FText::GetEmpty();
						})
						.Font(ParkourSport::Marker(26))
						.ColorAndOpacity(FSlateColor(ParkourSport::Ink()))
					]
					+ SHorizontalBox::Slot().FillWidth(1.f)
					[
						SNew(SSpacer).Size(FVector2D(24.f, 1.f))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this]()
						{
							int32 Required = 0;
							FString Name;
							const UParkourScoreSubsystem* S = GetSub();
							if (S && S->GetNextGate(Required, Name))
							{
								return FText::FromString(FString::Printf(TEXT("%s / %s"), *FText::AsNumber(S->GetBankedScore()).ToString(), *FText::AsNumber(Required).ToString()));
							}
							return FText::GetEmpty();
						})
						.Font(ParkourSport::Marker(24))
						.ColorAndOpacity(FSlateColor(ParkourSport::Hot()))
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 8.f, 0.f, 0.f))
				[
					SNew(SBox).HeightOverride(18.f)
					.Visibility_Lambda([this]()
					{
						int32 Required = 0;
						FString Name;
						const UParkourScoreSubsystem* S = GetSub();
						return (S && S->GetNextGate(Required, Name)) ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
					})
					[
						SNew(SOverlay)
						+ SOverlay::Slot()
						[
							SNew(SBorder).BorderImage(&BarBgBrush)
						]
						+ SOverlay::Slot()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(TAttribute<float>::CreateLambda([GetRatio]() { return FMath::Max(0.02f, GetRatio()); }))
							[
								SNew(SBorder).BorderImage(&BarFillBrush).BorderBackgroundColor(ParkourSport::Highlighter())
							]
							+ SHorizontalBox::Slot().FillWidth(TAttribute<float>::CreateLambda([GetRatio]() { return FMath::Max(0.0001f, 1.f - FMath::Max(0.02f, GetRatio())); }))
							[
								SNew(SSpacer)
							]
						]
					]
				]
			],
			-0.8f, 8.f)
		];
}

// ---------------------------------------------------------------- speed

TSharedRef<SWidget> SParkourHUD::BuildSpeed()
{
	const float BarWidth = 160.f;

	return Card(
		SNew(SBorder)
		.BorderImage(&PanelBrush)
		.Padding(FMargin(20.f, 8.f, 24.f, 14.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Text(PK_TEXT("SPEED")).Font(ParkourSport::Marker(16)).ColorAndOpacity(FSlateColor(ParkourSport::Pencil()))
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom)
				[
					SNew(SBox).MinDesiredWidth(70.f)
					[
						SNew(STextBlock)
						.Text_Lambda([this]() { return FText::AsNumber(FMath::RoundToInt(Speed / 100.f)); })
						.Font(ParkourSport::Marker(44))
						.ColorAndOpacity(FSlateColor(ParkourSport::Ink()))
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(FMargin(4.f, 0.f, 0.f, 8.f))
				[
					SNew(STextBlock).Text(PK_TEXT("m/s")).Font(ParkourSport::Marker(17)).ColorAndOpacity(FSlateColor(ParkourSport::Pencil()))
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 4.f, 0.f, 0.f))
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SBox).HeightOverride(14.f).WidthOverride(BarWidth)
					[
						SNew(SBorder).BorderImage(&BarBgBrush)
					]
				]
				+ SOverlay::Slot().HAlign(HAlign_Left)
				[
					SNew(SBox).HeightOverride(14.f)
					.WidthOverride_Lambda([this, BarWidth]() -> FOptionalSize
					{
						return FOptionalSize(FMath::Max(8.f, BarWidth * FMath::Clamp(Speed / 1800.f, 0.f, 1.f)));
					})
					[
						SNew(SBorder).BorderImage(&BarFillBrush).BorderBackgroundColor(ParkourSport::Spray())
					]
				]
			]
		],
		1.2f, 7.f);
}

// ---------------------------------------------------------------- key hints

TSharedRef<SWidget> SParkourHUD::BuildHints()
{
	struct FHint { EParkourAction Action; const TCHAR* Label; };
	static const FHint Hints[] =
	{
		{ EParkourAction::Jump,     TEXT("JUMP") },
		{ EParkourAction::Dash,     TEXT("DASH") },
		{ EParkourAction::Slide,    TEXT("SLIDE") },
		{ EParkourAction::Flip,     TEXT("FLIP") },
		{ EParkourAction::Backflip, TEXT("BACKFLIP") },
		{ EParkourAction::Spin,     TEXT("SPIN") },
	};

	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	int32 Index = 0;
	for (const FHint& Hint : Hints)
	{
		const EParkourAction Action = Hint.Action;
		Box->AddSlot().AutoHeight().Padding(FMargin(0.f, 4.f, 0.f, 0.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(FMargin(0.f, 0.f, 12.f, 0.f))
			[
				SNew(STextBlock)
				.Text(FText::FromString(Hint.Label))
				.Font(ParkourSport::MarkerOutlined(17, ParkourSport::Ink(), 5))
				.ColorAndOpacity(FSlateColor(ParkourSport::White()))
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).MinDesiredWidth(58.f)
				[
					Tilt(
						SNew(SBorder)
						.BorderImage(&KeycapBrush)
						.HAlign(HAlign_Center)
						.Padding(FMargin(10.f, 2.f, 10.f, 3.f))
						[
							SNew(STextBlock)
							.Text_Lambda([this, Action]()
							{
								const UParkourSettings* S = GetSettings();
								return S ? S->GetKey(Action).GetDisplayName(false) : FText::GetEmpty();
							})
							.Font(ParkourSport::Marker(18))
							.ColorAndOpacity(FSlateColor(ParkourSport::Ink()))
						],
						(Index % 2 == 0) ? -2.f : 1.5f)
				]
			]
		];
		++Index;
	}
	return SNew(SBox).WidthOverride(220.f)
		[
			Box
		];
}

// ---------------------------------------------------------------- per-frame animation state

void SParkourHUD::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);

	const float Dt = FMath::Min(InDeltaTime, 0.1f);

	if (const UParkourScoreSubsystem* S = GetSub())
	{
		// score counts up smoothly and punches when it increases
		const int32 Banked = S->GetBankedScore();
		if (Banked > LastBanked)
		{
			ScorePunch = 1.f;
		}
		LastBanked = Banked;
		if (Banked < DisplayedScore)
		{
			DisplayedScore = static_cast<float>(Banked);
		}
		else
		{
			DisplayedScore = FMath::FInterpConstantTo(DisplayedScore, static_cast<float>(Banked), Dt, FMath::Max(800.f, (Banked - DisplayedScore) * 3.f));
		}

		// combo punches on every new trick
		const int32 TrickCount = S->GetComboTrickCount();
		if (TrickCount > LastTrickCount)
		{
			ComboPunch = 1.f;
		}
		LastTrickCount = TrickCount;

		// banner pops when a new one appears
		const float BannerLeft = S->GetBannerTimeLeft();
		const FString BannerStr = S->GetBannerText();
		if (BannerLeft > LastBannerTimeLeft + 0.01f || BannerStr != LastBannerText)
		{
			BannerAge = 0.f;
		}
		BannerAge += Dt;
		LastBannerTimeLeft = BannerLeft;
		LastBannerText = BannerStr;
		if (BannerText.IsValid())
		{
			BannerText->SetRenderOpacity(FMath::Clamp(BannerLeft / 0.5f, 0.f, 1.f));
		}

		// trick feed (the most recent rows)
		const TArray<FParkourFeedEntry>& Feed = S->GetFeed();
		const int32 Start = FMath::Max(0, Feed.Num() - FeedRows);
		for (int32 i = 0; i < FeedRows; ++i)
		{
			const int32 Index = Start + i;
			if (Feed.IsValidIndex(Index) && Feed[Index].TimeLeft > 0.f && FeedRowWidgets[i].IsValid() && FeedTexts[i].IsValid())
			{
				FeedTexts[i]->SetText(FText::FromString(Feed[Index].Text));
				FLinearColor C = Feed[Index].Color;
				C.A = 1.f;
				FeedTexts[i]->SetColorAndOpacity(FSlateColor(C));
				FeedRowWidgets[i]->SetRenderOpacity(FMath::Clamp(Feed[Index].TimeLeft / 0.6f, 0.f, 1.f));
				FeedRowWidgets[i]->SetVisibility(EVisibility::HitTestInvisible);
			}
			else if (FeedRowWidgets[i].IsValid())
			{
				FeedRowWidgets[i]->SetVisibility(EVisibility::Collapsed);
			}
		}
	}

	ScorePunch = FMath::Max(0.f, ScorePunch - Dt * 4.f);
	ComboPunch = FMath::Max(0.f, ComboPunch - Dt * 5.f);

	// horizontal speed of the player, smoothed
	float Target = 0.f;
	if (const APlayerController* P = PC.Get())
	{
		if (const APawn* Pawn = P->GetPawn())
		{
			Target = Pawn->GetVelocity().Size2D();
		}
	}
	Speed = FMath::FInterpTo(Speed, Target, Dt, 8.f);
}

#undef PK_TEXT
