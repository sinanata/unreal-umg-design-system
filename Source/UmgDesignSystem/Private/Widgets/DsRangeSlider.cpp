// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsRangeSlider.h"

#include "DsTheme.h"
#include "Slate/SDsRangeSlider.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsRangeSlider::RebuildWidget()
{
	if (!ThemeChangedHandle.IsValid())
	{
		ThemeChangedHandle = FDsThemeEvents::OnThemeChanged.AddUObject(this, &UDsRangeSlider::HandleThemeChanged);
	}

	MyRangeSlider = SNew(SDsRangeSlider)
		.LowerValue(LowerValue)
		.UpperValue(UpperValue)
		.OnValuesChanged(FDsOnRangeChanged::CreateWeakLambda(this, [this](float Lower, float Upper)
			{
				LowerValue = Lower;
				UpperValue = Upper;
				OnValuesChanged.Broadcast(Lower, Upper);
			}));

	ApplyDsStyle();
	return MyRangeSlider.ToSharedRef();
}

void UDsRangeSlider::ApplyDsStyle()
{
	if (MyRangeSlider.IsValid())
	{
		MyRangeSlider->SetStyleParams(FDsStyles::MakeRangeSliderParams(*UDsTheme::Resolve(this)));
	}
}

void UDsRangeSlider::HandleThemeChanged()
{
	ApplyDsStyle();
}

void UDsRangeSlider::SetValues(float InLowerValue, float InUpperValue)
{
	LowerValue = FMath::Clamp(InLowerValue, 0.0f, 1.0f);
	UpperValue = FMath::Clamp(InUpperValue, LowerValue, 1.0f);
	if (MyRangeSlider.IsValid())
	{
		MyRangeSlider->SetValues(LowerValue, UpperValue);
	}
}

void UDsRangeSlider::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
	if (MyRangeSlider.IsValid())
	{
		MyRangeSlider->SetValues(LowerValue, UpperValue);
	}
}

void UDsRangeSlider::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyRangeSlider.Reset();
	if (ThemeChangedHandle.IsValid())
	{
		FDsThemeEvents::OnThemeChanged.Remove(ThemeChangedHandle);
		ThemeChangedHandle.Reset();
	}
}

#if WITH_EDITOR
const FText UDsRangeSlider::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
