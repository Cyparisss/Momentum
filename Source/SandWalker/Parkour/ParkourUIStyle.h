// Shared look of the parkour UI (HUD + menus): palette, fonts, rounded brushes.
#pragma once

#include "CoreMinimal.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Brushes/SlateColorBrush.h"
#include "Fonts/SlateFontInfo.h"

namespace ParkourUI
{
	inline FLinearColor ColPanel()      { return FLinearColor(0.035f, 0.040f, 0.047f, 0.80f); }
	inline FLinearColor ColPanelHi()    { return FLinearColor(0.085f, 0.095f, 0.110f, 0.90f); }
	inline FLinearColor ColAccent()     { return FLinearColor(0.97f, 0.66f, 0.20f, 1.0f); }
	inline FLinearColor ColAccentDark() { return FLinearColor(0.08f, 0.055f, 0.02f, 1.0f); }
	inline FLinearColor ColCyan()       { return FLinearColor(0.38f, 0.86f, 0.95f, 1.0f); }
	inline FLinearColor ColText()       { return FLinearColor(0.94f, 0.94f, 0.92f, 1.0f); }
	inline FLinearColor ColMuted()      { return FLinearColor(0.62f, 0.65f, 0.68f, 1.0f); }
	inline FLinearColor ColDanger()     { return FLinearColor(1.00f, 0.38f, 0.32f, 1.0f); }
	inline FLinearColor ColLine()       { return FLinearColor(1.f, 1.f, 1.f, 0.10f); }

	inline FSlateFontInfo Font(int32 Size, bool bBold = true)
	{
		return FCoreStyle::GetDefaultFontStyle(bBold ? FName("Bold") : FName("Regular"), Size);
	}

	inline FSlateRoundedBoxBrush Rounded(const FLinearColor& Fill, float Radius, const FLinearColor& Outline = FLinearColor::Transparent, float OutlineWidth = 0.f)
	{
		FSlateRoundedBoxBrush Brush(Fill, Radius);
		Brush.OutlineSettings.Color = FSlateColor(Outline);
		Brush.OutlineSettings.Width = OutlineWidth;
		return Brush;
	}
}
