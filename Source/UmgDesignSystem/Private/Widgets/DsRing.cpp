// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsRing.h"

#include "DsAccessibility.h"
#include "DsIconLibrary.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Slate/SDsRing.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsRing::RebuildWidget()
{
	MyRing = SNew(SDsRing).Percent(Percent);
	ThemeBinding.Bind(this, &UDsRing::HandleThemeChanged);
	ApplyDsStyle();
	return MyRing.ToSharedRef();
}

void UDsRing::ApplyDsStyle()
{
	if (!MyRing.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);

	FDsRingStyleParams Params = FDsStyles::MakeRingParams(Theme, Accent,
		RingSize > 0.0f ? Theme.ScaleMetric(RingSize) : -1.0f,
		Thickness > 0.0f ? Theme.ScaleMetric(Thickness) : -1.0f);

	// The glyph takes what the stroke leaves of the ring's middle, less a
	// little air - so a thicker stroke or a smaller ring shrinks it by itself.
	if (!Icon.IsNone())
	{
		Params.GlyphSize = FMath::Max(0.0f, (Params.Size - Params.Thickness * 2.0f) * Theme.Metrics.RingGlyphShare);
		Params.Glyph = UDsIconLibrary::MakeIconBrush(Icon, Params.GlyphSize);
		Params.GlyphTint = FDsStyles::GetIconToneColor(Theme, IconTone);
	}

	MyRing->SetStyleParams(Params);
	MyRing->SetIndeterminate(bIndeterminate);
	MyRing->SetCounterClockwise(bCounterClockwise);
	MyRing->SetLowThreshold(LowThreshold);
	MyRing->SetGlyphMotion(IconMotion);

	if (AccessibleLabel.IsEmpty())
	{
		DsAccessibility::SetDecorative(MyRing);
	}
	else
	{
		DsAccessibility::SetLabel(MyRing, AccessibleLabel);
	}
}

void UDsRing::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsRing::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
	if (MyRing.IsValid())
	{
		MyRing->SetPercent(Percent, /*bAnimate*/ false);
	}
}

void UDsRing::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyRing.Reset();
	ThemeBinding.Unbind();
}

void UDsRing::SetPercent(float InPercent, bool bAnimate)
{
	Percent = FMath::Clamp(InPercent, 0.0f, 1.0f);
	if (MyRing.IsValid())
	{
		MyRing->SetPercent(Percent, bAnimate);
	}
}

void UDsRing::SetIcon(FName InIcon)
{
	if (Icon != InIcon)
	{
		Icon = InIcon;
		ApplyDsStyle();
	}
}

void UDsRing::SetAccent(EDsAccent InAccent)
{
	if (Accent != InAccent)
	{
		Accent = InAccent;
		ApplyDsStyle();
	}
}

void UDsRing::SetIconTone(EDsIconTone InTone)
{
	if (IconTone != InTone)
	{
		IconTone = InTone;
		ApplyDsStyle();
	}
}

void UDsRing::SetIndeterminate(bool bInIndeterminate)
{
	bIndeterminate = bInIndeterminate;
	if (MyRing.IsValid())
	{
		MyRing->SetIndeterminate(bIndeterminate);
	}
}

void UDsRing::SetIconMotion(EDsIconMotion InMotion)
{
	IconMotion = InMotion;
	if (MyRing.IsValid())
	{
		MyRing->SetGlyphMotion(IconMotion);
	}
}

void UDsRing::PlayPop()
{
	if (MyRing.IsValid())
	{
		MyRing->PlayPop();
	}
}

#if WITH_EDITOR
const FText UDsRing::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
