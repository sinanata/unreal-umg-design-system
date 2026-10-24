// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsSurface.h"

#include "Brushes/SlateNoResource.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Slate/SDsGlassPane.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/SOverlay.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

UDsSurface::UDsSurface()
{
	SetPadding(FMargin(GetDefault<UDsTheme>()->Space4));
}

TSharedRef<SWidget> UDsSurface::RebuildWidget()
{
	TSharedRef<SWidget> Widget = Super::RebuildWidget();
	ThemeBinding.Bind(this, &UDsSurface::HandleThemeChanged);
	return Widget;
}

void UDsSurface::ApplyDsStyle()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);

	SetBrush(FDsStyles::MakeRoundedBrush(
		FDsStyles::GetSurfaceColor(Theme, Tier),
		Theme.GetRadius(Radius),
		bBorder ? Theme.BorderColor : FLinearColor::Transparent,
		bBorder ? Theme.BorderThin : 0.0f));

	SetPadding(FMargin(Theme.GetSpace(Inset)));
}

void UDsSurface::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsSurface::SetTier(EDsSurfaceTier InTier)
{
	Tier = InTier;
	ApplyDsStyle();
}

void UDsSurface::SetInset(EDsSpace InInset)
{
	Inset = InInset;
	ApplyDsStyle();
}

void UDsSurface::SynchronizeProperties()
{
	ApplyDsStyle();
	Super::SynchronizeProperties();
}

void UDsSurface::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsSurface::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

// ---------------------------------------------------------------------------

UDsScreen::UDsScreen()
{
	Tier = EDsSurfaceTier::Background;
	bBorder = false;
	// A screen root sets its own generous inset; nested content uses stacks.
	Inset = EDsSpace::S6;
}

void UDsScreen::ApplyDsStyle()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	SetBrush(FDsStyles::MakeRoundedBrush(FDsStyles::GetSurfaceColor(Theme, Tier), 0.0f));
	SetPadding(FMargin(Theme.GetSpace(Inset)));
}

// ---------------------------------------------------------------------------

UDsGlass::UDsGlass()
{
	// Glass floats over a picture rather than sitting in a page, so it reads
	// as the elevated tier by default.
	Tier = EDsSurfaceTier::Elevated;

	// And it has no outline: its edge is the light on it.
	bBorder = false;
}

TSharedRef<SWidget> UDsGlass::RebuildWidget()
{
	// The border the base class builds carries the content and the inset, and
	// draws nothing of its own here: the pane under it is the glass. The two
	// are stacked, and the blur - where there is one - goes under both, as
	// their parent, and is what this widget hands back.
	const TSharedRef<SWidget> Content = Super::RebuildWidget();

	MyPane = SNew(SDsGlassPane);

	const TSharedRef<SOverlay> Stack = SNew(SOverlay)
		+ SOverlay::Slot()
		[
			MyPane.ToSharedRef()
		]
		+ SOverlay::Slot()
		[
			Content
		];

	if (!bBlurBackground)
	{
		MyBlur.Reset();
		ApplyDsStyle();
		return Stack;
	}

	MyBlur = SNew(SBackgroundBlur)
		.Padding(FMargin(0.0f))
		.bApplyAlphaToBlur(true)
		[
			Stack
		];

	ApplyDsStyle();
	return MyBlur.ToSharedRef();
}

void UDsGlass::ApplyDsStyle()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	const float Corner = Theme.GetRadius(Radius);

	// The border is the content's holder and nothing else.
	SetBrush(FSlateNoResource());
	SetPadding(FMargin(Theme.GetSpace(Inset)));

	if (MyPane.IsValid())
	{
		MyPane->SetGlassStyle(
			FDsStyles::GetGlassWash(Theme, Tier, TintOpacity),
			bBorder ? Theme.BorderStrong : FLinearColor::Transparent,
			bBorder ? Theme.BorderThin : 0.0f,
			Corner,
			Gloss >= 0.0f ? Gloss : Theme.Metrics.GlassGloss);
	}

	if (!MyBlur.IsValid())
	{
		return;
	}

	FallbackBrush = FDsStyles::MakeGlassFallbackBrush(Theme, Tier, Corner);

	MyBlur->SetBlurStrength(BlurStrength > 0.0f ? BlurStrength : Theme.Metrics.GlassBlurStrength);
	MyBlur->SetCornerRadius(FVector4(Corner, Corner, Corner, Corner));
	MyBlur->SetLowQualityBackgroundBrush(&FallbackBrush);
}

void UDsGlass::SetGloss(float InGloss)
{
	Gloss = FMath::Clamp(InGloss, -1.0f, 1.0f);
	ApplyDsStyle();
}

void UDsGlass::SetBlurStrength(float InStrength)
{
	BlurStrength = FMath::Max(0.0f, InStrength);
	ApplyDsStyle();
}

void UDsGlass::SetTintOpacity(float InOpacity)
{
	TintOpacity = FMath::Clamp(InOpacity, 0.0f, 1.0f);
	ApplyDsStyle();
}

void UDsGlass::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyBlur.Reset();
	MyPane.Reset();
}

#undef LOCTEXT_NAMESPACE
