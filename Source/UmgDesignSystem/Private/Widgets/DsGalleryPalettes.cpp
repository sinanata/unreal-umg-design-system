// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsGalleryPalettes.h"

#include "DsTheme.h"

namespace
{
	// Ported from Codigrate's bundled theme JSONs
	// (metadata.appearance + tokens.interface), MIT like everything else.
	const FDsGalleryPalette GPalettes[] =
	{
		{ TEXT("Aurora Borealis"), false, 0x142B37, 0x123243, 0x1A3746, 0x7AC6F5, 0x4693D2, 0x049682, 0xCC9D57, 0xD09136, 0xCE5E5E, 0xB0B9BE, 0x85A2B3 },
		{ TEXT("Autumn"), true, 0xFCFBFA, 0xF8F4F1, 0xEFE6E0, 0xA7714C, 0x397FB7, 0xDEA51D, 0xCC9D57, 0xD09136, 0xCE5E5E, 0x2E1B0F, 0x82614C },
		{ TEXT("Everest"), true, 0xFDFEFF, 0xE4ECEF, 0xCADAE0, 0x246A89, 0x397FB7, 0xED7E5A, 0xCC9D57, 0xD09136, 0xCE5E5E, 0x0E3448, 0x567B8A },
		{ TEXT("Istanbul"), true, 0xFAFDFD, 0xDBF0F1, 0x91D1DA, 0x087E8E, 0x397FB7, 0x9672B3, 0xCC9D57, 0xD09136, 0xCE5E5E, 0x083A41, 0x0E6876 },
		{ TEXT("Miami"), false, 0x33121D, 0x532033, 0x5D263A, 0xFF5FA2, 0x4693D2, 0x059086, 0xCC9D57, 0xD09136, 0xCE5E5E, 0xD5C6CE, 0xCCA2B6 },
		{ TEXT("Paris"), false, 0x281D22, 0x4F303C, 0x6A3C4D, 0xD18FA8, 0x4693D2, 0x5E7BB3, 0xCC9D57, 0xD09136, 0xCE5E5E, 0xE6D7DD, 0xC79FAE },
		{ TEXT("Rio de Janeiro"), true, 0xF7FAF6, 0xD9EFD2, 0x85B778, 0x375B2E, 0x397FB7, 0xE6C41A, 0xCC9D57, 0xD09136, 0xCE5E5E, 0x1A510A, 0x2D7B18 },
		{ TEXT("Roraima"), false, 0x1E1A1B, 0x322628, 0x372C2F, 0xCC654E, 0x4693D2, 0xAD4836, 0xCC9D57, 0xD09136, 0xCE5E5E, 0xCEC1C1, 0xAD8A8A },
		{ TEXT("Sakura"), true, 0xFEFCFC, 0xFCF4F7, 0xF8DBE6, 0xB54B66, 0x397FB7, 0x80B594, 0xCC9D57, 0xD09136, 0xCE5E5E, 0x3D0013, 0x94667D },
		{ TEXT("Sequoia"), false, 0x20231C, 0x32382C, 0x394132, 0x73A621, 0x4693D2, 0x788B40, 0xCC9D57, 0xD09136, 0xCE5E5E, 0xBABEBA, 0x849184 },
		{ TEXT("Tallinn"), true, 0xEDF2FA, 0xD0DCEF, 0xA9B9DA, 0x3F4494, 0x397FB7, 0x7865B0, 0xCC9D57, 0xD09136, 0xCE5E5E, 0x0F244F, 0x184092 },
		{ TEXT("Tokyo"), false, 0x1A1F35, 0x2A3051, 0x323B66, 0x7285DC, 0x4693D2, 0x8E2795, 0xCC9D57, 0xD09136, 0xCE5E5E, 0xAEB2C3, 0x858EB7 },
	};

	// Derivations run on sRGB floats - the space the source palettes were
	// authored in - so synthesized surfaces stay true to the originals.
	struct FSrgb
	{
		float R = 0, G = 0, B = 0, A = 1;
	};

	FSrgb Srgb(uint32 RGB, float Alpha = 1.0f)
	{
		return { ((RGB >> 16) & 0xFF) / 255.0f, ((RGB >> 8) & 0xFF) / 255.0f, (RGB & 0xFF) / 255.0f, Alpha };
	}

	FSrgb Mix(const FSrgb& A, const FSrgb& B, float T)
	{
		T = FMath::Clamp(T, 0.0f, 1.0f);
		return { FMath::Lerp(A.R, B.R, T), FMath::Lerp(A.G, B.G, T),
			FMath::Lerp(A.B, B.B, T), FMath::Lerp(A.A, B.A, T) };
	}

	float Luminance(const FSrgb& C)
	{
		return 0.2126f * C.R + 0.7152f * C.G + 0.0722f * C.B;
	}

	/** Darken light colors, lighten dark ones - hover contrast stays constant. */
	FSrgb Shade(const FSrgb& C, float Amount)
	{
		const FSrgb Target = Luminance(C) > 0.55f ? FSrgb{ 0, 0, 0, 1 } : FSrgb{ 1, 1, 1, 1 };
		return Mix(C, Target, Amount);
	}

	FSrgb WithAlpha(FSrgb C, float Alpha)
	{
		C.A = Alpha;
		return C;
	}

	/** Near-black ink on light accents, white on dark ones. */
	FSrgb ContrastFor(const FSrgb& Background)
	{
		return Luminance(Background) > 0.55f ? Srgb(0x0B0F17) : FSrgb{ 1, 1, 1, 1 };
	}

	FLinearColor ToLinear(const FSrgb& C)
	{
		FLinearColor L = FLinearColor::FromSRGBColor(FColor(
			static_cast<uint8>(FMath::RoundToInt(C.R * 255.0f)),
			static_cast<uint8>(FMath::RoundToInt(C.G * 255.0f)),
			static_cast<uint8>(FMath::RoundToInt(C.B * 255.0f))));
		L.A = C.A;
		return L;
	}

	FDsAccentRamp Ramp(const FSrgb& Base, const FSrgb& Hover, const FSrgb& Press)
	{
		FDsAccentRamp R;
		R.Base = ToLinear(Base);
		R.Hover = ToLinear(Hover);
		R.Press = ToLinear(Press);
		R.Soft = ToLinear(WithAlpha(Base, 0.16f));
		return R;
	}

	FDsAccentRamp RampFrom(const FSrgb& Base)
	{
		return Ramp(Base, Shade(Base, 0.12f), Shade(Base, 0.24f));
	}
}

TArrayView<const FDsGalleryPalette> DsGalleryPalettes::Get()
{
	return GPalettes;
}

const FDsGalleryPalette* DsGalleryPalettes::Find(const TCHAR* Name)
{
	if (Name == nullptr)
	{
		return nullptr;
	}

	for (const FDsGalleryPalette& Palette : GPalettes)
	{
		if (FCString::Stricmp(Palette.Name, Name) == 0)
		{
			return &Palette;
		}
	}

	return nullptr;
}

void DsGalleryPalettes::ApplyToTheme(const FDsGalleryPalette& P, UDsTheme& Theme)
{
	// Start from the matching built-in mood so metrics, typography, and
	// rarity hold design-system values; only the color story flows in.
	Theme.ApplyPreset(P.bLight ? EDsThemePreset::Light : EDsThemePreset::Dark);

	const FSrgb Editor = Srgb(P.EditorBackground);
	const FSrgb Window = Srgb(P.WindowBackground);
	const FSrgb Raised = Srgb(P.SurfaceRaised);
	const FSrgb Accent = Srgb(P.Accent);
	const FSrgb TextPri = Srgb(P.PrimaryForeground);
	const FSrgb TextSec = Srgb(P.SecondaryForeground);
	const FSrgb WarningC = Srgb(P.Warning);

	Theme.Background = ToLinear(Editor);
	Theme.Surface = ToLinear(Window);
	Theme.SurfaceElevated = ToLinear(Raised);
	Theme.SurfaceHover = ToLinear(Mix(Window, TextPri, 0.08f));
	Theme.BorderColor = ToLinear(Mix(Window, TextPri, P.bLight ? 0.16f : 0.20f));
	Theme.BorderStrong = ToLinear(Mix(Window, TextPri, P.bLight ? 0.32f : 0.36f));

	Theme.TextPrimary = ToLinear(TextPri);
	Theme.TextSecondary = ToLinear(TextSec);
	Theme.TextDisabled = ToLinear(Mix(TextSec, Window, 0.45f));
	Theme.TextOnAccent = ToLinear(ContrastFor(Accent));

	Theme.Primary = RampFrom(Accent);
	Theme.Secondary = RampFrom(Srgb(P.Info));
	Theme.Tertiary = RampFrom(Srgb(P.Alternate));
	Theme.Warning = Ramp(WarningC, Srgb(P.WarningFocused), Shade(WarningC, 0.24f));
	Theme.Danger = RampFrom(Srgb(P.Error));

	Theme.Overlay = FLinearColor(0.0f, 0.0f, 0.0f, P.bLight ? 0.5f : 0.6f);

	// Buttons and badges read the variant registries, which are derived from the
	// tokens written above rather than from the accents at style time. Without
	// this the whole palette would land except on the controls it matters most
	// on, which is exactly what shipped.
	Theme.RefreshDerived();
}
