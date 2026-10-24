// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsIconMeter.h"

#include "DsAccessibility.h"
#include "DsIconLibrary.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Slate/SDsIconMeter.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsIconMeter::RebuildWidget()
{
	MyMeter = SNew(SDsIconMeter)
		.Percent(Percent)
		.Direction(Direction);
	ThemeBinding.Bind(this, &UDsIconMeter::HandleThemeChanged);
	ApplyDsStyle();
	return MyMeter.ToSharedRef();
}

void UDsIconMeter::ApplyDsStyle()
{
	if (!MyMeter.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	const float Pixels = CustomSize > 0.0f ? Theme.ScaleMetric(CustomSize) : Theme.GetIconSize(Size);

	FDsIconMeterStyleParams Style = FDsStyles::MakeIconMeterParams(Theme, Accent, bShadow);
	Style.Glyph = UDsIconLibrary::MakeIconBrush(Icon, Pixels);
	Style.Size = Pixels;

	MyMeter->SetStyleParams(Style);
	MyMeter->SetDirection(Direction);
	MyMeter->SetGlyphExtent(GlyphStart, GlyphEnd);
	MyMeter->SetLowThreshold(LowThreshold);
	MyMeter->SetPulseWhenLow(bPulseWhenLow);
	MyMeter->SetMotion(Motion);

	if (AccessibleLabel.IsEmpty())
	{
		DsAccessibility::SetDecorative(MyMeter);
	}
	else
	{
		DsAccessibility::SetLabel(MyMeter, AccessibleLabel);
	}
}

void UDsIconMeter::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsIconMeter::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
	if (MyMeter.IsValid())
	{
		// The designer's value, placed rather than animated to: a property edit
		// is not an event in the game.
		MyMeter->SetPercent(Percent, /*bAnimate*/ false);
	}
}

void UDsIconMeter::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyMeter.Reset();
	ThemeBinding.Unbind();
}

void UDsIconMeter::SetPercent(float InPercent, bool bAnimate)
{
	Percent = FMath::Clamp(InPercent, 0.0f, 1.0f);
	if (MyMeter.IsValid())
	{
		MyMeter->SetPercent(Percent, bAnimate);
	}
}

void UDsIconMeter::SetIcon(FName InIcon)
{
	if (Icon != InIcon)
	{
		Icon = InIcon;
		ApplyDsStyle();
	}
}

void UDsIconMeter::SetAccent(EDsAccent InAccent)
{
	if (Accent != InAccent)
	{
		Accent = InAccent;
		ApplyDsStyle();
	}
}

void UDsIconMeter::SetMotion(EDsIconMotion InMotion)
{
	Motion = InMotion;
	if (MyMeter.IsValid())
	{
		MyMeter->SetMotion(Motion);
	}
}

void UDsIconMeter::SetLowThreshold(float InThreshold)
{
	LowThreshold = FMath::Clamp(InThreshold, 0.0f, 1.0f);
	if (MyMeter.IsValid())
	{
		MyMeter->SetLowThreshold(LowThreshold);
	}
}

void UDsIconMeter::PlayPop()
{
	if (MyMeter.IsValid())
	{
		MyMeter->PlayPop();
	}
}

#if WITH_EDITOR
const FText UDsIconMeter::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
