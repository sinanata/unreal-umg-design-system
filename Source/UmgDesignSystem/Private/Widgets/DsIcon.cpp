// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsIcon.h"

#include "DsAccessibility.h"
#include "DsIconLibrary.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Widgets/Images/SImage.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsIcon::RebuildWidget()
{
	MyImage = SNew(SImage);
	ThemeBinding.Bind(this, &UDsIcon::HandleThemeChanged);
	ApplyDsStyle();
	return MyImage.ToSharedRef();
}

void UDsIcon::ApplyDsStyle()
{
	if (!MyImage.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	// A custom size is still a token in spirit: it scales with density, so a
	// hand-tuned glyph does not stay 12px on a 10-foot screen.
	const float Pixels = CustomSize > 0.0f
		? Theme.ScaleMetric(CustomSize)
		: Theme.GetIconSize(Size);

	IconBrush = UDsIconLibrary::MakeIconBrush(Icon, Pixels);
	MyImage->SetImage(&IconBrush);
	MyImage->SetColorAndOpacity(FDsStyles::GetIconToneColor(Theme, Tone));

	// An icon is decoration unless it is the only thing carrying the meaning,
	// in which case the author says so by filling in a label.
	if (AccessibleLabel.IsEmpty())
	{
		DsAccessibility::SetDecorative(MyImage);
	}
	else
	{
		DsAccessibility::SetLabel(MyImage, AccessibleLabel);
	}
}

void UDsIcon::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsIcon::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
}

void UDsIcon::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyImage.Reset();
	ThemeBinding.Unbind();
}

void UDsIcon::SetIcon(FName InIcon)
{
	Icon = InIcon;
	ApplyDsStyle();
}

void UDsIcon::SetIconSize(EDsIconSize InSize)
{
	Size = InSize;
	ApplyDsStyle();
}

void UDsIcon::SetTone(EDsIconTone InTone)
{
	Tone = InTone;
	ApplyDsStyle();
}

void UDsIcon::SetAccessibleLabel(FText InLabel)
{
	AccessibleLabel = InLabel;
	ApplyDsStyle();
}

#if WITH_EDITOR
const FText UDsIcon::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
