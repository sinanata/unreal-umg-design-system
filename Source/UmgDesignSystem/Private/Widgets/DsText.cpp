// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsText.h"

#include "DsStyles.h"
#include "DsTheme.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

UDsText::UDsText()
{
	SetAutoWrapText(true);
}

TSharedRef<SWidget> UDsText::RebuildWidget()
{
	TSharedRef<SWidget> Widget = Super::RebuildWidget();
	ThemeBinding.Bind(this, &UDsText::HandleThemeChanged);
	return Widget;
}

void UDsText::ApplyDsStyle()
{
	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	const FDsTypeRole& Type = Theme.GetTypeRole(Role);
	SetFont(Theme.MakeFontInfo(Role));
	SetTextTransformPolicy(bAsWritten ? ETextTransformPolicy::None : FDsStyles::GetTextCase(Type));
	SetColorAndOpacity(FSlateColor(FDsStyles::GetTextToneColor(Theme, Role, Tone)));

	const bool bWantsShadow = Type.ShadowOffset > 0.0f;
	if (bWantsShadow || bRoleShadow)
	{
		SetShadowOffset(FVector2D(FDsStyles::GetTextShadowOffset(Theme, Type)));
		SetShadowColorAndOpacity(bWantsShadow ? Theme.TextShadow : FLinearColor::Transparent);
		bRoleShadow = bWantsShadow;
	}
}

void UDsText::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsText::SynchronizeProperties()
{
	ApplyDsStyle();
	Super::SynchronizeProperties();
}

void UDsText::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
}

void UDsText::SetRole(EDsTextRole InRole)
{
	Role = InRole;
	ApplyDsStyle();
}

void UDsText::SetTone(EDsTextTone InTone)
{
	Tone = InTone;
	ApplyDsStyle();
}

void UDsText::SetAsWritten(bool bInAsWritten)
{
	bAsWritten = bInAsWritten;
	ApplyDsStyle();
}

void UDsText::SetRoleAndText(EDsTextRole InRole, FText InText)
{
	Role = InRole;
	SetText(InText);
	ApplyDsStyle();
}

#if WITH_EDITOR
const FText UDsText::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
