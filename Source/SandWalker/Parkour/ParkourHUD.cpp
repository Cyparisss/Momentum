#include "ParkourHUD.h"
#include "ParkourScoreSubsystem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"

static FString Fmt(int32 V)
{
	return FText::AsNumber(V).ToString();
}

void AParkourHUD::DrawCentered(const FString& Text, float CenterX, float Y, UFont* Font, float Scale, const FLinearColor& Color)
{
	float W = 0.f, H = 0.f;
	GetTextSize(Text, W, H, Font, Scale);
	DrawText(Text, Color, CenterX - W * 0.5f, Y, Font, Scale);
}

void AParkourHUD::DrawHUD()
{
	Super::DrawHUD();

	UWorld* World = GetWorld();
	UParkourScoreSubsystem* S = World ? World->GetSubsystem<UParkourScoreSubsystem>() : nullptr;
	if (!S || !Canvas || !GEngine)
	{
		return;
	}

	const float U = FMath::Max(0.6f, Canvas->SizeY / 1080.f);
	UFont* Big = GEngine->GetLargeFont();
	UFont* Med = GEngine->GetMediumFont();
	const FLinearColor Gray(0.7f, 0.7f, 0.7f, 1.f);
	const FLinearColor White = FLinearColor::White;
	const FLinearColor Yellow(1.f, 0.85f, 0.25f, 1.f);

	// ---- score + zone (top left) ----
	DrawText(TEXT("SCORE"), Gray, 40.f * U, 28.f * U, Med, 1.0f * U);
	DrawText(Fmt(S->GetBankedScore()), White, 40.f * U, 50.f * U, Big, 2.0f * U);
	if (!S->GetCurrentZoneName().IsEmpty())
	{
		DrawText(FString::Printf(TEXT("ZONE  %s"), *S->GetCurrentZoneName()), FLinearColor(0.4f, 0.9f, 1.f, 1.f), 40.f * U, 120.f * U, Med, 1.1f * U);
	}

	// ---- combo (left) ----
	float Y = 210.f * U;
	if (S->GetComboTrickCount() > 0)
	{
		DrawText(FString::Printf(TEXT("%s  x%d"), *Fmt(S->GetComboBase()), S->GetComboMultiplier()), Yellow, 40.f * U, Y, Big, 1.5f * U);
		DrawText(FString::Printf(TEXT("= %s"), *Fmt(S->GetComboScore())), FLinearColor(1.f, 0.55f, 0.15f, 1.f), 40.f * U, Y + 42.f * U, Big, 2.0f * U);

		// timer bar: full + blue while in the air, shrinking + yellow on the ground
		const float BarW = 280.f * U, BarH = 10.f * U, BarY = Y + 100.f * U;
		const bool bHeld = S->IsComboHeld();
		const float Ratio = bHeld ? 1.f : FMath::Clamp(S->GetComboTimeRemaining() / FMath::Max(S->ComboTimeout, 0.01f), 0.f, 1.f);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), 40.f * U, BarY, BarW, BarH);
		DrawRect(bHeld ? FLinearColor(0.3f, 0.7f, 1.f, 1.f) : Yellow, 40.f * U, BarY, BarW * Ratio, BarH);
		Y = BarY + 30.f * U;
	}

	// ---- trick feed ----
	for (const FParkourFeedEntry& E : S->GetFeed())
	{
		FLinearColor C = E.Color;
		C.A = FMath::Clamp(E.TimeLeft / 0.6f, 0.f, 1.f);
		DrawText(E.Text, C, 40.f * U, Y, Med, 1.2f * U);
		Y += 28.f * U;
	}

	// ---- next objective (bottom centre) ----
	const float CX = Canvas->SizeX * 0.5f;
	int32 Required = 0;
	FString GateName;
	const float ObjY = Canvas->SizeY - 120.f * U;
	if (S->GetNextGate(Required, GateName))
	{
		const int32 Banked = S->GetBankedScore();
		DrawCentered(FString::Printf(TEXT("NEXT ZONE: %s   %s / %s PTS"), *GateName, *Fmt(Banked), *Fmt(Required)), CX, ObjY, Med, 1.3f * U, White);
		const float BW = 520.f * U, BH = 12.f * U, BY = ObjY + 34.f * U;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), CX - BW * 0.5f, BY, BW, BH);
		DrawRect(FLinearColor(0.3f, 1.f, 0.45f, 1.f), CX - BW * 0.5f, BY, BW * FMath::Clamp((float)Banked / FMath::Max(1, Required), 0.f, 1.f), BH);
	}

	// ---- banner (UNLOCKED / BAIL) ----
	if (S->GetBannerTimeLeft() > 0.f)
	{
		FLinearColor C = S->GetBannerColor();
		C.A = FMath::Clamp(S->GetBannerTimeLeft() / 0.5f, 0.f, 1.f);
		DrawCentered(S->GetBannerText(), CX, Canvas->SizeY * 0.2f, Big, 3.0f * U, C);
	}
}
