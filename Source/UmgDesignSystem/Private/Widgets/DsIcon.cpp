// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsIcon.h"

#include "DsIconLibrary.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Widgets/Images/SImage.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsIcon::RebuildWidget()
{
	MyImage = SNew(SImage);
	if (!ThemeChangedHandle.IsValid())
	{
		ThemeChangedHandle = FDsThemeEvents::OnThemeChanged.AddUObject(this, &UDsIcon::HandleThemeChanged);
	}
	ApplyDsStyle();
	return MyImage.ToSharedRef();
}

void UDsIcon::ApplyDsStyle()
{
	if (!MyImage.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = *UDsTheme::Resolve(this);
	const float Pixels = CustomSize > 0.0f ? CustomSize : FDsStyles::GetIconSize(Size);

	IconBrush = UDsIconLibrary::MakeIconBrush(Icon, Pixels);
	MyImage->SetImage(&IconBrush);
	MyImage->SetColorAndOpacity(FDsStyles::GetIconToneColor(Theme, Tone));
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
	if (ThemeChangedHandle.IsValid())
	{
		FDsThemeEvents::OnThemeChanged.Remove(ThemeChangedHandle);
		ThemeChangedHandle.Reset();
	}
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

#if WITH_EDITOR
const FText UDsIcon::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
