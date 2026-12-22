// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsTokenIO.h"

#include "DsLog.h"
#include "DsTheme.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
	// DTCG spells its metadata with a leading dollar: $type, $value, $description.
	const TCHAR* KeyType = TEXT("$type");
	const TCHAR* KeyValue = TEXT("$value");
	const TCHAR* KeyDescription = TEXT("$description");

	TSharedRef<FJsonObject> MakeColorToken(const FLinearColor& Color)
	{
		TSharedRef<FJsonObject> Token = MakeShared<FJsonObject>();
		Token->SetStringField(KeyType, TEXT("color"));
		Token->SetStringField(KeyValue, FDsTokenIO::ToHexColor(Color));
		return Token;
	}

	TSharedRef<FJsonObject> MakeDimensionToken(float Pixels)
	{
		TSharedRef<FJsonObject> Token = MakeShared<FJsonObject>();
		Token->SetStringField(KeyType, TEXT("dimension"));
		Token->SetStringField(KeyValue, FString::Printf(TEXT("%gpx"), Pixels));
		return Token;
	}

	TSharedRef<FJsonObject> MakeDurationToken(float Seconds)
	{
		TSharedRef<FJsonObject> Token = MakeShared<FJsonObject>();
		Token->SetStringField(KeyType, TEXT("duration"));
		Token->SetStringField(KeyValue, FString::Printf(TEXT("%gms"), Seconds * 1000.0f));
		return Token;
	}

	TSharedRef<FJsonObject> MakeRampGroup(const FDsAccentRamp& Ramp)
	{
		TSharedRef<FJsonObject> Group = MakeShared<FJsonObject>();
		Group->SetObjectField(TEXT("base"), MakeColorToken(Ramp.Base));
		Group->SetObjectField(TEXT("hover"), MakeColorToken(Ramp.Hover));
		Group->SetObjectField(TEXT("press"), MakeColorToken(Ramp.Press));
		Group->SetObjectField(TEXT("soft"), MakeColorToken(Ramp.Soft));
		return Group;
	}

	/** Walks a slash-separated path ("color/accent/primary/base") to a token object. */
	const TSharedPtr<FJsonObject>* FindToken(const TSharedPtr<FJsonObject>& Root, const FString& Path)
	{
		TArray<FString> Parts;
		Path.ParseIntoArray(Parts, TEXT("/"), true);

		const TSharedPtr<FJsonObject>* Current = &Root;
		for (const FString& Part : Parts)
		{
			if (!Current->IsValid())
			{
				return nullptr;
			}
			const TSharedPtr<FJsonObject>* Next = nullptr;
			if (!(*Current)->TryGetObjectField(Part, Next))
			{
				return nullptr;
			}
			Current = Next;
		}
		return Current;
	}

	/** Reads a color token at Path. Leaves OutColor untouched when absent. */
	bool ReadColor(const TSharedPtr<FJsonObject>& Root, const FString& Path, FLinearColor& OutColor,
		TArray<FString>& OutProblems)
	{
		const TSharedPtr<FJsonObject>* Token = FindToken(Root, Path);
		if (!Token || !Token->IsValid())
		{
			return false;
		}
		FString Value;
		if (!(*Token)->TryGetStringField(KeyValue, Value))
		{
			OutProblems.Add(FString::Printf(TEXT("%s: token has no %s"), *Path, KeyValue));
			return false;
		}
		if (!FDsTokenIO::ParseHexColor(Value, OutColor))
		{
			OutProblems.Add(FString::Printf(TEXT("%s: '%s' is not a hex color"), *Path, *Value));
			return false;
		}
		return true;
	}

	/** Reads a dimension token ("8px", "8") at Path. */
	bool ReadDimension(const TSharedPtr<FJsonObject>& Root, const FString& Path, float& OutValue,
		TArray<FString>& OutProblems)
	{
		const TSharedPtr<FJsonObject>* Token = FindToken(Root, Path);
		if (!Token || !Token->IsValid())
		{
			return false;
		}

		FString Value;
		if ((*Token)->TryGetStringField(KeyValue, Value))
		{
			Value.TrimStartAndEndInline();
			Value.RemoveFromEnd(TEXT("px"));
			if (Value.IsNumeric())
			{
				OutValue = FCString::Atof(*Value);
				return true;
			}
			OutProblems.Add(FString::Printf(TEXT("%s: '%s' is not a dimension"), *Path, *Value));
			return false;
		}

		double Number = 0.0;
		if ((*Token)->TryGetNumberField(KeyValue, Number))
		{
			OutValue = static_cast<float>(Number);
			return true;
		}
		return false;
	}

	bool ReadRamp(const TSharedPtr<FJsonObject>& Root, const FString& Path, FDsAccentRamp& OutRamp,
		TArray<FString>& OutProblems)
	{
		bool bAny = false;
		bAny |= ReadColor(Root, Path + TEXT("/base"), OutRamp.Base, OutProblems);
		bAny |= ReadColor(Root, Path + TEXT("/hover"), OutRamp.Hover, OutProblems);
		bAny |= ReadColor(Root, Path + TEXT("/press"), OutRamp.Press, OutProblems);
		bAny |= ReadColor(Root, Path + TEXT("/soft"), OutRamp.Soft, OutProblems);
		return bAny;
	}
}

// ---------------------------------------------------------------------------
// Hex helpers
// ---------------------------------------------------------------------------

bool FDsTokenIO::ParseHexColor(const FString& In, FLinearColor& OutColor)
{
	FString Hex = In;
	Hex.TrimStartAndEndInline();
	Hex.RemoveFromStart(TEXT("#"));

	if (Hex.Len() == 3)
	{
		// #RGB shorthand, as CSS and design tools allow.
		Hex = FString::Printf(TEXT("%c%c%c%c%c%c"),
			Hex[0], Hex[0], Hex[1], Hex[1], Hex[2], Hex[2]);
	}

	if (Hex.Len() != 6 && Hex.Len() != 8)
	{
		return false;
	}
	for (TCHAR Ch : Hex)
	{
		if (!FChar::IsHexDigit(Ch))
		{
			return false;
		}
	}

	const uint32 RGB = FParse::HexNumber(*Hex.Left(6));
	float Alpha = 1.0f;
	if (Hex.Len() == 8)
	{
		Alpha = static_cast<float>(FParse::HexNumber(*Hex.Mid(6, 2))) / 255.0f;
	}
	OutColor = UDsTheme::Hex(RGB, Alpha);
	return true;
}

FString FDsTokenIO::ToHexColor(const FLinearColor& In)
{
	const FColor SRGB = In.ToFColor(/*bSRGB*/ true);
	if (In.A >= 1.0f - KINDA_SMALL_NUMBER)
	{
		return FString::Printf(TEXT("#%02X%02X%02X"), SRGB.R, SRGB.G, SRGB.B);
	}
	return FString::Printf(TEXT("#%02X%02X%02X%02X"), SRGB.R, SRGB.G, SRGB.B, SRGB.A);
}

// ---------------------------------------------------------------------------
// Export
// ---------------------------------------------------------------------------

FString FDsTokenIO::ExportToJson(const UDsTheme& T)
{
	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetStringField(KeyDescription,
		FString::Printf(TEXT("UMG Design System tokens exported from '%s'."), *GetNameSafe(&T)));

	// ---- color ----
	TSharedRef<FJsonObject> Accents = MakeShared<FJsonObject>();
	Accents->SetObjectField(TEXT("primary"), MakeRampGroup(T.Primary));
	Accents->SetObjectField(TEXT("secondary"), MakeRampGroup(T.Secondary));
	Accents->SetObjectField(TEXT("tertiary"), MakeRampGroup(T.Tertiary));
	Accents->SetObjectField(TEXT("warning"), MakeRampGroup(T.Warning));
	Accents->SetObjectField(TEXT("danger"), MakeRampGroup(T.Danger));

	TSharedRef<FJsonObject> Text = MakeShared<FJsonObject>();
	Text->SetObjectField(TEXT("primary"), MakeColorToken(T.TextPrimary));
	Text->SetObjectField(TEXT("secondary"), MakeColorToken(T.TextSecondary));
	Text->SetObjectField(TEXT("disabled"), MakeColorToken(T.TextDisabled));
	Text->SetObjectField(TEXT("on-accent"), MakeColorToken(T.TextOnAccent));

	TSharedRef<FJsonObject> Surface = MakeShared<FJsonObject>();
	Surface->SetObjectField(TEXT("background"), MakeColorToken(T.Background));
	Surface->SetObjectField(TEXT("surface"), MakeColorToken(T.Surface));
	Surface->SetObjectField(TEXT("elevated"), MakeColorToken(T.SurfaceElevated));
	Surface->SetObjectField(TEXT("hover"), MakeColorToken(T.SurfaceHover));
	Surface->SetObjectField(TEXT("border"), MakeColorToken(T.BorderColor));
	Surface->SetObjectField(TEXT("border-strong"), MakeColorToken(T.BorderStrong));
	Surface->SetObjectField(TEXT("overlay"), MakeColorToken(T.Overlay));

	TSharedRef<FJsonObject> Rarity = MakeShared<FJsonObject>();
	Rarity->SetObjectField(TEXT("common"), MakeColorToken(T.RarityCommon));
	Rarity->SetObjectField(TEXT("rare"), MakeColorToken(T.RarityRare));
	Rarity->SetObjectField(TEXT("epic"), MakeColorToken(T.RarityEpic));
	Rarity->SetObjectField(TEXT("legendary"), MakeColorToken(T.RarityLegendary));

	TSharedRef<FJsonObject> Color = MakeShared<FJsonObject>();
	Color->SetObjectField(TEXT("accent"), Accents);
	Color->SetObjectField(TEXT("text"), Text);
	Color->SetObjectField(TEXT("surface"), Surface);
	Color->SetObjectField(TEXT("rarity"), Rarity);
	Color->SetObjectField(TEXT("focus-ring"), MakeColorToken(T.FocusRing));

	// Tier-1 primitives ride along so a round trip does not lose them.
	if (T.Primitives.Num() > 0)
	{
		TSharedRef<FJsonObject> Primitives = MakeShared<FJsonObject>();
		for (const TPair<FName, FLinearColor>& Pair : T.Primitives)
		{
			Primitives->SetObjectField(Pair.Key.ToString(), MakeColorToken(Pair.Value));
		}
		Color->SetObjectField(TEXT("primitive"), Primitives);
	}
	if (T.ExtraColors.Num() > 0)
	{
		TSharedRef<FJsonObject> Extra = MakeShared<FJsonObject>();
		for (const TPair<FName, FLinearColor>& Pair : T.ExtraColors)
		{
			Extra->SetObjectField(Pair.Key.ToString(), MakeColorToken(Pair.Value));
		}
		Color->SetObjectField(TEXT("custom"), Extra);
	}
	Root->SetObjectField(TEXT("color"), Color);

	// ---- dimension ----
	TSharedRef<FJsonObject> Radius = MakeShared<FJsonObject>();
	Radius->SetObjectField(TEXT("xs"), MakeDimensionToken(T.RadiusXS));
	Radius->SetObjectField(TEXT("sm"), MakeDimensionToken(T.RadiusSM));
	Radius->SetObjectField(TEXT("md"), MakeDimensionToken(T.RadiusMD));
	Radius->SetObjectField(TEXT("lg"), MakeDimensionToken(T.RadiusLG));
	Radius->SetObjectField(TEXT("xl"), MakeDimensionToken(T.RadiusXL));

	TSharedRef<FJsonObject> Space = MakeShared<FJsonObject>();
	Space->SetObjectField(TEXT("1"), MakeDimensionToken(T.Space1));
	Space->SetObjectField(TEXT("2"), MakeDimensionToken(T.Space2));
	Space->SetObjectField(TEXT("3"), MakeDimensionToken(T.Space3));
	Space->SetObjectField(TEXT("4"), MakeDimensionToken(T.Space4));
	Space->SetObjectField(TEXT("5"), MakeDimensionToken(T.Space5));
	Space->SetObjectField(TEXT("6"), MakeDimensionToken(T.Space6));
	Space->SetObjectField(TEXT("8"), MakeDimensionToken(T.Space8));

	TSharedRef<FJsonObject> Border = MakeShared<FJsonObject>();
	Border->SetObjectField(TEXT("thin"), MakeDimensionToken(T.BorderThin));
	Border->SetObjectField(TEXT("regular"), MakeDimensionToken(T.BorderRegular));

	TSharedRef<FJsonObject> Control = MakeShared<FJsonObject>();
	Control->SetObjectField(TEXT("height-sm"), MakeDimensionToken(T.Metrics.ControlHeightSmall));
	Control->SetObjectField(TEXT("height-md"), MakeDimensionToken(T.Metrics.ControlHeightMedium));
	Control->SetObjectField(TEXT("height-lg"), MakeDimensionToken(T.Metrics.ControlHeightLarge));
	Control->SetObjectField(TEXT("height-xl"), MakeDimensionToken(T.Metrics.ControlHeightXLarge));
	Control->SetObjectField(TEXT("textbox-height"), MakeDimensionToken(T.Metrics.TextBoxHeight));
	Control->SetObjectField(TEXT("textarea-min-height"), MakeDimensionToken(T.Metrics.TextAreaMinHeight));
	Control->SetObjectField(TEXT("tab-height"), MakeDimensionToken(T.Metrics.TabHeight));
	Control->SetObjectField(TEXT("nav-item-height"), MakeDimensionToken(T.Metrics.NavItemHeight));
	Control->SetObjectField(TEXT("badge-height"), MakeDimensionToken(T.Metrics.BadgeHeight));
	Control->SetObjectField(TEXT("focus-ring-width"), MakeDimensionToken(T.Metrics.FocusRingWidth));
	Control->SetObjectField(TEXT("focus-ring-offset"), MakeDimensionToken(T.Metrics.FocusRingOffset));
	Control->SetObjectField(TEXT("min-touch-target"), MakeDimensionToken(T.Metrics.MinTouchTarget));

	TSharedRef<FJsonObject> Icon = MakeShared<FJsonObject>();
	Icon->SetObjectField(TEXT("xs"), MakeDimensionToken(T.Metrics.IconXS));
	Icon->SetObjectField(TEXT("sm"), MakeDimensionToken(T.Metrics.IconSM));
	Icon->SetObjectField(TEXT("md"), MakeDimensionToken(T.Metrics.IconMD));
	Icon->SetObjectField(TEXT("lg"), MakeDimensionToken(T.Metrics.IconLG));
	Icon->SetObjectField(TEXT("xl"), MakeDimensionToken(T.Metrics.IconXL));
	Icon->SetObjectField(TEXT("xxl"), MakeDimensionToken(T.Metrics.IconXXL));

	TSharedRef<FJsonObject> Dimension = MakeShared<FJsonObject>();
	Dimension->SetObjectField(TEXT("radius"), Radius);
	Dimension->SetObjectField(TEXT("space"), Space);
	Dimension->SetObjectField(TEXT("border"), Border);
	Dimension->SetObjectField(TEXT("control"), Control);
	Dimension->SetObjectField(TEXT("icon"), Icon);
	Root->SetObjectField(TEXT("dimension"), Dimension);

	// ---- typography ----
	auto AddRole = [](const TSharedRef<FJsonObject>& Parent, const TCHAR* Name, const FDsTypeRole& Role)
	{
		TSharedRef<FJsonObject> Group = MakeShared<FJsonObject>();
		Group->SetObjectField(TEXT("size"), MakeDimensionToken(Role.Size));
		TSharedRef<FJsonObject> Weight = MakeShared<FJsonObject>();
		Weight->SetStringField(KeyType, TEXT("fontWeight"));
		Weight->SetNumberField(KeyValue, static_cast<int32>(Role.Weight));
		Group->SetObjectField(TEXT("weight"), Weight);
		TSharedRef<FJsonObject> Tracking = MakeShared<FJsonObject>();
		Tracking->SetStringField(KeyType, TEXT("number"));
		Tracking->SetNumberField(KeyValue, Role.LetterSpacing);
		Group->SetObjectField(TEXT("tracking"), Tracking);
		TSharedRef<FJsonObject> Case = MakeShared<FJsonObject>();
		Case->SetStringField(KeyType, TEXT("string"));
		Case->SetStringField(KeyValue, Role.bAllCaps ? TEXT("uppercase") : TEXT("none"));
		Group->SetObjectField(TEXT("case"), Case);
		TSharedRef<FJsonObject> Slant = MakeShared<FJsonObject>();
		Slant->SetStringField(KeyType, TEXT("number"));
		Slant->SetNumberField(KeyValue, Role.Slant);
		Group->SetObjectField(TEXT("slant"), Slant);
		TSharedRef<FJsonObject> Shadow = MakeShared<FJsonObject>();
		Shadow->SetStringField(KeyType, TEXT("number"));
		Shadow->SetNumberField(KeyValue, Role.ShadowOffset);
		Group->SetObjectField(TEXT("shadow"), Shadow);
		Parent->SetObjectField(Name, Group);
	};

	TSharedRef<FJsonObject> Typography = MakeShared<FJsonObject>();
	AddRole(Typography, TEXT("h1"), T.H1);
	AddRole(Typography, TEXT("h2"), T.H2);
	AddRole(Typography, TEXT("h3"), T.H3);
	AddRole(Typography, TEXT("body1"), T.Body1);
	AddRole(Typography, TEXT("body2"), T.Body2);
	AddRole(Typography, TEXT("caption"), T.Caption);
	AddRole(Typography, TEXT("label"), T.Label);
	Root->SetObjectField(TEXT("typography"), Typography);

	// ---- duration ----
	TSharedRef<FJsonObject> Motion = MakeShared<FJsonObject>();
	Motion->SetObjectField(TEXT("fast"), MakeDurationToken(T.MotionFast));
	Motion->SetObjectField(TEXT("medium"), MakeDurationToken(T.MotionMedium));
	Root->SetObjectField(TEXT("duration"), Motion);

	FString Out;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Out);
	FJsonSerializer::Serialize(Root, Writer);
	return Out;
}

FString FDsTokenIO::ExportToCss(const UDsTheme& T, const FString& Selector)
{
	TStringBuilder<4096> Css;
	Css << TEXT("/* UMG Design System tokens - generated, do not edit by hand. */\n");
	Css << *Selector << TEXT(" {\n");

	auto Color = [&Css](const TCHAR* Name, const FLinearColor& Value)
	{
		Css << TEXT("  --ds-") << Name << TEXT(": ") << *FDsTokenIO::ToHexColor(Value) << TEXT(";\n");
	};
	auto Ramp = [&Color](const TCHAR* Prefix, const FDsAccentRamp& R)
	{
		Color(*FString::Printf(TEXT("%s"), Prefix), R.Base);
		Color(*FString::Printf(TEXT("%s-hover"), Prefix), R.Hover);
		Color(*FString::Printf(TEXT("%s-press"), Prefix), R.Press);
		Color(*FString::Printf(TEXT("%s-soft"), Prefix), R.Soft);
	};
	auto Dimension = [&Css](const TCHAR* Name, float Value)
	{
		Css << TEXT("  --ds-") << Name << TEXT(": ")
			<< *FString::Printf(TEXT("%g"), Value) << TEXT("px;\n");
	};

	Ramp(TEXT("primary"), T.Primary);
	Ramp(TEXT("secondary"), T.Secondary);
	Ramp(TEXT("tertiary"), T.Tertiary);
	Ramp(TEXT("warning"), T.Warning);
	Ramp(TEXT("danger"), T.Danger);

	Color(TEXT("text-primary"), T.TextPrimary);
	Color(TEXT("text-secondary"), T.TextSecondary);
	Color(TEXT("text-disabled"), T.TextDisabled);
	Color(TEXT("text-on-accent"), T.TextOnAccent);

	Color(TEXT("background"), T.Background);
	Color(TEXT("surface"), T.Surface);
	Color(TEXT("surface-elevated"), T.SurfaceElevated);
	Color(TEXT("surface-hover"), T.SurfaceHover);
	Color(TEXT("border"), T.BorderColor);
	Color(TEXT("border-strong"), T.BorderStrong);
	Color(TEXT("focus-ring"), T.FocusRing);

	Color(TEXT("rarity-common"), T.RarityCommon);
	Color(TEXT("rarity-rare"), T.RarityRare);
	Color(TEXT("rarity-epic"), T.RarityEpic);
	Color(TEXT("rarity-legendary"), T.RarityLegendary);

	Dimension(TEXT("radius-xs"), T.RadiusXS);
	Dimension(TEXT("radius-sm"), T.RadiusSM);
	Dimension(TEXT("radius-md"), T.RadiusMD);
	Dimension(TEXT("radius-lg"), T.RadiusLG);
	Dimension(TEXT("radius-xl"), T.RadiusXL);

	Dimension(TEXT("space-1"), T.Space1);
	Dimension(TEXT("space-2"), T.Space2);
	Dimension(TEXT("space-3"), T.Space3);
	Dimension(TEXT("space-4"), T.Space4);
	Dimension(TEXT("space-5"), T.Space5);
	Dimension(TEXT("space-6"), T.Space6);
	Dimension(TEXT("space-8"), T.Space8);

	for (const TPair<FName, FLinearColor>& Pair : T.Primitives)
	{
		Css << TEXT("  --ds-") << *Pair.Key.ToString().Replace(TEXT("."), TEXT("-"))
			<< TEXT(": ") << *ToHexColor(Pair.Value) << TEXT(";\n");
	}

	Css << TEXT("}\n");
	return Css.ToString();
}

// ---------------------------------------------------------------------------
// Import
// ---------------------------------------------------------------------------

int32 FDsTokenIO::ImportFromJson(UDsTheme& T, const FString& Json, TArray<FString>& OutProblems)
{
	TSharedPtr<FJsonObject> Root;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		OutProblems.Add(TEXT("The file is not valid JSON."));
		return 0;
	}

	int32 Applied = 0;
	auto Mark = [&T, &Applied](bool bChanged, const TCHAR* PropertyName)
	{
		if (bChanged)
		{
			++Applied;
			// Anything the file supplied is authored by this theme now, or the
			// next materialize from a parent would silently undo the import.
			T.MarkTokenOverridden(FName(PropertyName));
		}
	};

	Mark(ReadRamp(Root, TEXT("color/accent/primary"), T.Primary, OutProblems), TEXT("Primary"));
	Mark(ReadRamp(Root, TEXT("color/accent/secondary"), T.Secondary, OutProblems), TEXT("Secondary"));
	Mark(ReadRamp(Root, TEXT("color/accent/tertiary"), T.Tertiary, OutProblems), TEXT("Tertiary"));
	Mark(ReadRamp(Root, TEXT("color/accent/warning"), T.Warning, OutProblems), TEXT("Warning"));
	Mark(ReadRamp(Root, TEXT("color/accent/danger"), T.Danger, OutProblems), TEXT("Danger"));

	Mark(ReadColor(Root, TEXT("color/text/primary"), T.TextPrimary, OutProblems), TEXT("TextPrimary"));
	Mark(ReadColor(Root, TEXT("color/text/secondary"), T.TextSecondary, OutProblems), TEXT("TextSecondary"));
	Mark(ReadColor(Root, TEXT("color/text/disabled"), T.TextDisabled, OutProblems), TEXT("TextDisabled"));
	Mark(ReadColor(Root, TEXT("color/text/on-accent"), T.TextOnAccent, OutProblems), TEXT("TextOnAccent"));

	Mark(ReadColor(Root, TEXT("color/surface/background"), T.Background, OutProblems), TEXT("Background"));
	Mark(ReadColor(Root, TEXT("color/surface/surface"), T.Surface, OutProblems), TEXT("Surface"));
	Mark(ReadColor(Root, TEXT("color/surface/elevated"), T.SurfaceElevated, OutProblems), TEXT("SurfaceElevated"));
	Mark(ReadColor(Root, TEXT("color/surface/hover"), T.SurfaceHover, OutProblems), TEXT("SurfaceHover"));
	Mark(ReadColor(Root, TEXT("color/surface/border"), T.BorderColor, OutProblems), TEXT("BorderColor"));
	Mark(ReadColor(Root, TEXT("color/surface/border-strong"), T.BorderStrong, OutProblems), TEXT("BorderStrong"));
	Mark(ReadColor(Root, TEXT("color/surface/overlay"), T.Overlay, OutProblems), TEXT("Overlay"));

	Mark(ReadColor(Root, TEXT("color/focus-ring"), T.FocusRing, OutProblems), TEXT("FocusRing"));

	Mark(ReadColor(Root, TEXT("color/rarity/common"), T.RarityCommon, OutProblems), TEXT("RarityCommon"));
	Mark(ReadColor(Root, TEXT("color/rarity/rare"), T.RarityRare, OutProblems), TEXT("RarityRare"));
	Mark(ReadColor(Root, TEXT("color/rarity/epic"), T.RarityEpic, OutProblems), TEXT("RarityEpic"));
	Mark(ReadColor(Root, TEXT("color/rarity/legendary"), T.RarityLegendary, OutProblems), TEXT("RarityLegendary"));

	Mark(ReadDimension(Root, TEXT("dimension/radius/xs"), T.RadiusXS, OutProblems), TEXT("RadiusXS"));
	Mark(ReadDimension(Root, TEXT("dimension/radius/sm"), T.RadiusSM, OutProblems), TEXT("RadiusSM"));
	Mark(ReadDimension(Root, TEXT("dimension/radius/md"), T.RadiusMD, OutProblems), TEXT("RadiusMD"));
	Mark(ReadDimension(Root, TEXT("dimension/radius/lg"), T.RadiusLG, OutProblems), TEXT("RadiusLG"));
	Mark(ReadDimension(Root, TEXT("dimension/radius/xl"), T.RadiusXL, OutProblems), TEXT("RadiusXL"));

	Mark(ReadDimension(Root, TEXT("dimension/space/1"), T.Space1, OutProblems), TEXT("Space1"));
	Mark(ReadDimension(Root, TEXT("dimension/space/2"), T.Space2, OutProblems), TEXT("Space2"));
	Mark(ReadDimension(Root, TEXT("dimension/space/3"), T.Space3, OutProblems), TEXT("Space3"));
	Mark(ReadDimension(Root, TEXT("dimension/space/4"), T.Space4, OutProblems), TEXT("Space4"));
	Mark(ReadDimension(Root, TEXT("dimension/space/5"), T.Space5, OutProblems), TEXT("Space5"));
	Mark(ReadDimension(Root, TEXT("dimension/space/6"), T.Space6, OutProblems), TEXT("Space6"));
	Mark(ReadDimension(Root, TEXT("dimension/space/8"), T.Space8, OutProblems), TEXT("Space8"));

	Mark(ReadDimension(Root, TEXT("dimension/border/thin"), T.BorderThin, OutProblems), TEXT("BorderThin"));
	Mark(ReadDimension(Root, TEXT("dimension/border/regular"), T.BorderRegular, OutProblems), TEXT("BorderRegular"));

	// Component metrics all live in one property, so one mark covers them.
	bool bMetrics = false;
	bMetrics |= ReadDimension(Root, TEXT("dimension/control/height-sm"), T.Metrics.ControlHeightSmall, OutProblems);
	bMetrics |= ReadDimension(Root, TEXT("dimension/control/height-md"), T.Metrics.ControlHeightMedium, OutProblems);
	bMetrics |= ReadDimension(Root, TEXT("dimension/control/height-lg"), T.Metrics.ControlHeightLarge, OutProblems);
	bMetrics |= ReadDimension(Root, TEXT("dimension/control/height-xl"), T.Metrics.ControlHeightXLarge, OutProblems);
	bMetrics |= ReadDimension(Root, TEXT("dimension/control/textbox-height"), T.Metrics.TextBoxHeight, OutProblems);
	bMetrics |= ReadDimension(Root, TEXT("dimension/control/textarea-min-height"), T.Metrics.TextAreaMinHeight, OutProblems);
	bMetrics |= ReadDimension(Root, TEXT("dimension/control/tab-height"), T.Metrics.TabHeight, OutProblems);
	bMetrics |= ReadDimension(Root, TEXT("dimension/control/nav-item-height"), T.Metrics.NavItemHeight, OutProblems);
	bMetrics |= ReadDimension(Root, TEXT("dimension/control/badge-height"), T.Metrics.BadgeHeight, OutProblems);
	bMetrics |= ReadDimension(Root, TEXT("dimension/control/focus-ring-width"), T.Metrics.FocusRingWidth, OutProblems);
	bMetrics |= ReadDimension(Root, TEXT("dimension/control/focus-ring-offset"), T.Metrics.FocusRingOffset, OutProblems);
	bMetrics |= ReadDimension(Root, TEXT("dimension/control/min-touch-target"), T.Metrics.MinTouchTarget, OutProblems);
	bMetrics |= ReadDimension(Root, TEXT("dimension/icon/xs"), T.Metrics.IconXS, OutProblems);
	bMetrics |= ReadDimension(Root, TEXT("dimension/icon/sm"), T.Metrics.IconSM, OutProblems);
	bMetrics |= ReadDimension(Root, TEXT("dimension/icon/md"), T.Metrics.IconMD, OutProblems);
	bMetrics |= ReadDimension(Root, TEXT("dimension/icon/lg"), T.Metrics.IconLG, OutProblems);
	bMetrics |= ReadDimension(Root, TEXT("dimension/icon/xl"), T.Metrics.IconXL, OutProblems);
	bMetrics |= ReadDimension(Root, TEXT("dimension/icon/xxl"), T.Metrics.IconXXL, OutProblems);
	Mark(bMetrics, TEXT("Metrics"));

	// Typography: size and tracking; weight is an index into EDsFontWeight.
	auto ReadRole = [&Root, &OutProblems](const TCHAR* Path, FDsTypeRole& Role)
	{
		bool bAny = ReadDimension(Root, FString(Path) + TEXT("/size"), Role.Size, OutProblems);
		const TSharedPtr<FJsonObject>* Weight = FindToken(Root, FString(Path) + TEXT("/weight"));
		if (Weight && Weight->IsValid())
		{
			double Number = 0.0;
			if ((*Weight)->TryGetNumberField(KeyValue, Number))
			{
				Role.Weight = static_cast<EDsFontWeight>(FMath::Clamp(
					static_cast<int32>(Number), 0, static_cast<int32>(EDsFontWeight::Black)));
				bAny = true;
			}
		}
		const TSharedPtr<FJsonObject>* Tracking = FindToken(Root, FString(Path) + TEXT("/tracking"));
		if (Tracking && Tracking->IsValid())
		{
			double Number = 0.0;
			if ((*Tracking)->TryGetNumberField(KeyValue, Number))
			{
				Role.LetterSpacing = static_cast<int32>(Number);
				bAny = true;
			}
		}
		const TSharedPtr<FJsonObject>* Case = FindToken(Root, FString(Path) + TEXT("/case"));
		if (Case && Case->IsValid())
		{
			FString Written;
			if ((*Case)->TryGetStringField(KeyValue, Written))
			{
				Role.bAllCaps = Written.Equals(TEXT("uppercase"), ESearchCase::IgnoreCase);
				bAny = true;
			}
		}
		auto ReadNumber = [&Root, Path, &bAny](const TCHAR* Name, float& OutValue)
		{
			const TSharedPtr<FJsonObject>* Token = FindToken(Root, FString(Path) + Name);
			double Number = 0.0;
			if (Token && Token->IsValid() && (*Token)->TryGetNumberField(KeyValue, Number))
			{
				OutValue = static_cast<float>(Number);
				bAny = true;
			}
		};
		ReadNumber(TEXT("/slant"), Role.Slant);
		ReadNumber(TEXT("/shadow"), Role.ShadowOffset);
		return bAny;
	};

	Mark(ReadRole(TEXT("typography/h1"), T.H1), TEXT("H1"));
	Mark(ReadRole(TEXT("typography/h2"), T.H2), TEXT("H2"));
	Mark(ReadRole(TEXT("typography/h3"), T.H3), TEXT("H3"));
	Mark(ReadRole(TEXT("typography/body1"), T.Body1), TEXT("Body1"));
	Mark(ReadRole(TEXT("typography/body2"), T.Body2), TEXT("Body2"));
	Mark(ReadRole(TEXT("typography/caption"), T.Caption), TEXT("Caption"));
	Mark(ReadRole(TEXT("typography/label"), T.Label), TEXT("Label"));

	// Primitives and project tokens: whole groups, keyed by name.
	auto ReadColorGroup = [&Root](const TCHAR* Path, TMap<FName, FLinearColor>& OutMap)
	{
		const TSharedPtr<FJsonObject>* Group = FindToken(Root, Path);
		if (!Group || !Group->IsValid())
		{
			return false;
		}
		bool bAny = false;
		// auto, because FJsonObject keys its map on FStringType -- UE::FSharedString in
		// 5.8, FString on the older storage. Naming either one binds the loop variable to
		// a converted temporary on the other, which MSVC accepts silently and clang
		// rejects outright (-Wrange-loop-construct). Both spell the key the same way
		// through operator*, so nothing below has to know which it got.
		for (const auto& Pair : (*Group)->Values)
		{
			const TSharedPtr<FJsonObject>* Token = nullptr;
			FString Value;
			FLinearColor Color;
			if (Pair.Value->TryGetObject(Token) && (*Token)->TryGetStringField(KeyValue, Value)
				&& FDsTokenIO::ParseHexColor(Value, Color))
			{
				OutMap.Add(FName(*Pair.Key), Color);
				bAny = true;
			}
		}
		return bAny;
	};

	Mark(ReadColorGroup(TEXT("color/primitive"), T.Primitives), TEXT("Primitives"));
	Mark(ReadColorGroup(TEXT("color/custom"), T.ExtraColors), TEXT("ExtraColors"));

	// The variant registries are derived from the accents, so re-seed them and
	// re-resolve the font before anything asks for a style.
	T.MaterializeFromParent();
	FDsThemeEvents::RequestBroadcast();

	return Applied;
}

// ---------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------

bool FDsTokenIO::ExportToFile(const UDsTheme& Theme, const FString& Path)
{
	const bool bCss = FPaths::GetExtension(Path).Equals(TEXT("css"), ESearchCase::IgnoreCase);
	const FString Contents = bCss ? ExportToCss(Theme) : ExportToJson(Theme);

	if (!FFileHelper::SaveStringToFile(Contents, *Path))
	{
		UE_LOG(LogDsTokens, Error, TEXT("Could not write tokens to '%s'."), *Path);
		return false;
	}

	UE_LOG(LogDsTokens, Display, TEXT("Exported %s tokens from '%s' to '%s'."),
		bCss ? TEXT("CSS") : TEXT("DTCG"), *GetNameSafe(&Theme), *Path);
	return true;
}

bool FDsTokenIO::ImportFromFile(UDsTheme& Theme, const FString& Path, TArray<FString>& OutProblems)
{
	FString Contents;
	if (!FFileHelper::LoadFileToString(Contents, *Path))
	{
		OutProblems.Add(FString::Printf(TEXT("Could not read '%s'."), *Path));
		UE_LOG(LogDsTokens, Error, TEXT("Could not read tokens from '%s'."), *Path);
		return false;
	}

	const int32 Applied = ImportFromJson(Theme, Contents, OutProblems);
	UE_LOG(LogDsTokens, Display, TEXT("Imported %d tokens into '%s' from '%s' (%d problems)."),
		Applied, *GetNameSafe(&Theme), *Path, OutProblems.Num());
	for (const FString& Problem : OutProblems)
	{
		UE_LOG(LogDsTokens, Warning, TEXT("  %s"), *Problem);
	}
	return Applied > 0;
}
