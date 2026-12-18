// Shared look of the parkour UI (HUD + menus): palette, fonts, rounded brushes.
#pragma once

#include "CoreMinimal.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Brushes/SlateColorBrush.h"
#include "Fonts/SlateFontInfo.h"

#include "Engine/FontFace.h"
#include "Engine/Font.h"
#include "Fonts/CompositeFont.h"

#include "UObject/UObjectGlobals.h"
#include "UObject/Package.h"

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

// Hand-made "sketchbook / street tag" look used by the menus: paper cards, marker lettering, highlighter and tape.
namespace ParkourSport
{
	inline FLinearColor Ink()         { return FLinearColor(0.045f, 0.04f, 0.05f, 1.f); }
	inline FLinearColor Paper()       { return FLinearColor(0.96f, 0.93f, 0.84f, 1.f); }
	inline FLinearColor PaperDark()   { return FLinearColor(0.86f, 0.80f, 0.66f, 1.f); }
	inline FLinearColor Kraft()       { return FLinearColor(0.72f, 0.56f, 0.36f, 1.f); }
	inline FLinearColor Hot()         { return FLinearColor(0.93f, 0.20f, 0.10f, 1.f); }   // red-orange marker
	inline FLinearColor Blue()        { return FLinearColor(0.10f, 0.34f, 0.90f, 1.f); }   // blue marker
	inline FLinearColor Spray()       { return FLinearColor(0.08f, 0.74f, 0.46f, 1.f); }   // green spray
	inline FLinearColor Highlighter() { return FLinearColor(1.00f, 0.90f, 0.12f, 1.f); }
	inline FLinearColor Tape()        { return FLinearColor(1.00f, 0.95f, 0.55f, 0.80f); }
	inline FLinearColor Pencil()      { return FLinearColor(0.34f, 0.30f, 0.28f, 1.f); }
	inline FLinearColor White()       { return FLinearColor(1.f, 1.f, 1.f, 1.f); }
	inline FLinearColor Veil(float Alpha) { return FLinearColor(0.f, 0.f, 0.f, Alpha); }

	/** Flat box with an optional outline (the outline is the "marker stroke"). */
	inline FSlateRoundedBoxBrush Flat(const FLinearColor& Fill, const FLinearColor& Outline = FLinearColor::Transparent, float OutlineWidth = 0.f, float Radius = 2.f)
	{
		FSlateRoundedBoxBrush Brush(Fill, Radius);
		Brush.OutlineSettings.Color = FSlateColor(Outline);
		Brush.OutlineSettings.Width = OutlineWidth;
		return Brush;
	}

	/** Permanent Marker (Apache 2.0), imported in /Game/Parkour/Fonts. Falls back to the default bold font. */
	inline FSlateFontInfo Marker(int32 Size, bool /*bUnused*/ = true)
	{
		static UFont* FontObj = nullptr;
		static bool bTried = false;
		if (!bTried)
		{
			bTried = true;
			UFontFace* Face = LoadObject<UFontFace>(nullptr, TEXT("/Game/Parkour/Fonts/FF_PermanentMarker.FF_PermanentMarker"));
			if (Face)
			{
				// Slate needs a composite UFont: wrap the font face in one at runtime.
				FontObj = NewObject<UFont>(GetTransientPackage(), TEXT("PK_MarkerFont"));
				FontObj->FontCacheType = EFontCacheType::Runtime;
				FTypefaceEntry& Entry = FontObj->GetMutableInternalCompositeFont().DefaultTypeface.Fonts.AddDefaulted_GetRef();
				Entry.Name = FName("Regular");
				Entry.Font = FFontData(Face);
				FontObj->AddToRoot();
			}
		}
		const int32 Scaled = FMath::Max(8, FMath::RoundToInt(Size * 0.92f));
		return FontObj ? FSlateFontInfo(FontObj, Scaled, FName("Regular")) : FCoreStyle::GetDefaultFontStyle(FName("Bold"), Scaled);
	}

	/** Same marker font with a thick outline: tag-style lettering. */
	inline FSlateFontInfo MarkerOutlined(int32 Size, const FLinearColor& Outline, int32 OutlineSize = 6)
	{
		FSlateFontInfo F = Marker(Size);
		F.OutlineSettings.OutlineSize = OutlineSize;
		F.OutlineSettings.OutlineColor = Outline;
		F.OutlineSettings.bApplyOutlineToDropShadows = true;
		return F;
	}
}
