// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsToggle.h"

#include "Blueprint/WidgetTree.h"
#include "Components/PanelWidget.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Slate/SDsToggle.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

TSharedRef<SWidget> UDsToggleBase::RebuildWidget()
{
	MyToggle = SNew(SDsToggle)
		.Mode(GetToggleMode())
		.IsChecked(bIsChecked)
		.OnToggled(BIND_UOBJECT_DELEGATE(FOnDsToggleChanged, SlateHandleToggled));

	if (!ThemeChangedHandle.IsValid())
	{
		ThemeChangedHandle = FDsThemeEvents::OnThemeChanged.AddUObject(this, &UDsToggleBase::HandleThemeChanged);
	}

	ApplyDsStyle();
	return MyToggle.ToSharedRef();
}

EDsToggleMode UDsToggleBase::GetToggleMode() const
{
	return EDsToggleMode::Switch;
}

void UDsToggleBase::ApplyDsStyle()
{
	if (!MyToggle.IsValid())
	{
		return;
	}
	const UDsTheme& Theme = *UDsTheme::Resolve(this);
	MyToggle->SetStyleParams(FDsStyles::MakeToggleParams(Theme));
}

void UDsToggleBase::HandleThemeChanged()
{
	if (GetCachedWidget().IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsToggleBase::SlateHandleToggled(bool bNewChecked)
{
	bIsChecked = bNewChecked;
	OnToggledByUser(bNewChecked);
	OnCheckStateChanged.Broadcast(bNewChecked);
}

void UDsToggleBase::SetIsCheckedSilent(bool bInIsChecked)
{
	bIsChecked = bInIsChecked;
	if (MyToggle.IsValid())
	{
		MyToggle->SetIsChecked(bInIsChecked, /*bAnimate*/ true);
	}
}

void UDsToggleBase::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	if (MyToggle.IsValid())
	{
		MyToggle->SetIsChecked(bIsChecked, /*bAnimate*/ false);
	}
	ApplyDsStyle();
}

void UDsToggleBase::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyToggle.Reset();
	if (ThemeChangedHandle.IsValid())
	{
		FDsThemeEvents::OnThemeChanged.Remove(ThemeChangedHandle);
		ThemeChangedHandle.Reset();
	}
}

void UDsToggleBase::SetIsChecked(bool bInIsChecked)
{
	if (bIsChecked != bInIsChecked)
	{
		bIsChecked = bInIsChecked;
		if (MyToggle.IsValid())
		{
			MyToggle->SetIsChecked(bInIsChecked, /*bAnimate*/ true);
		}
		OnCheckStateChanged.Broadcast(bIsChecked);
	}
}

#if WITH_EDITOR
const FText UDsToggleBase::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

EDsToggleMode UDsToggle::GetToggleMode() const
{
	return EDsToggleMode::Switch;
}

EDsToggleMode UDsCheckBox::GetToggleMode() const
{
	return EDsToggleMode::CheckBox;
}

EDsToggleMode UDsRadio::GetToggleMode() const
{
	return EDsToggleMode::Radio;
}

void UDsRadio::OnToggledByUser(bool bNewChecked)
{
	// Radios only ever toggle ON from input; uncheck same-group siblings.
	if (!bNewChecked || GroupName.IsNone())
	{
		return;
	}

	auto UncheckSibling = [this](UWidget* Widget)
	{
		UDsRadio* Sibling = Cast<UDsRadio>(Widget);
		if (Sibling && Sibling != this && Sibling->GroupName == GroupName && Sibling->IsChecked())
		{
			Sibling->SetIsCheckedSilent(false);
			Sibling->OnCheckStateChanged.Broadcast(false);
		}
	};

	// Groups span the whole owning widget tree, so a radio wrapped in a
	// label row still finds its peers; loose widgets fall back to the
	// direct parent panel.
	if (UWidgetTree* Tree = GetTypedOuter<UWidgetTree>())
	{
		Tree->ForEachWidget([&UncheckSibling](UWidget* Widget) { UncheckSibling(Widget); });
	}
	else if (const UPanelWidget* Panel = GetParent())
	{
		for (int32 Index = 0; Index < Panel->GetChildrenCount(); ++Index)
		{
			UncheckSibling(Panel->GetChildAt(Index));
		}
	}
}

#undef LOCTEXT_NAMESPACE
