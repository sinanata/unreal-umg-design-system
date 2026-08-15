// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsFocus.h"

#include "Framework/Application/SlateApplication.h"
#include "Types/NavigationMetaData.h"
#include "Widgets/SWidget.h"

namespace
{
	TSharedPtr<SWidget> FindFirstControlRecursive(const TSharedRef<SWidget>& Widget)
	{
		if (!Widget->GetVisibility().IsVisible() || !Widget->IsEnabled())
		{
			return nullptr;
		}
		if (Widget->SupportsKeyboardFocus())
		{
			return Widget;
		}

		// Depth first, in slot order: the same order navigation walks, so the
		// control a screen opens on is the one a Tab would have reached first.
		if (FChildren* Children = Widget->GetChildren())
		{
			for (int32 Index = 0; Index < Children->Num(); ++Index)
			{
				if (TSharedPtr<SWidget> Found = FindFirstControlRecursive(Children->GetChildAt(Index)))
				{
					return Found;
				}
			}
		}
		return nullptr;
	}
}

TSharedPtr<SWidget> DsFocus::FindFirstControl(const TSharedPtr<SWidget>& Root)
{
	return Root.IsValid() ? FindFirstControlRecursive(Root.ToSharedRef()) : nullptr;
}

bool DsFocus::FocusFirstControl(const TSharedPtr<SWidget>& Root, int32 UserIndex)
{
	if (!FSlateApplication::IsInitialized())
	{
		return false;
	}

	const TSharedPtr<SWidget> Control = FindFirstControl(Root);
	if (!Control.IsValid())
	{
		return false;
	}

	FSlateApplication::Get().SetUserFocus(UserIndex, Control, EFocusCause::Navigation);
	return true;
}

bool DsFocus::LinkNavigation(const TSharedPtr<SWidget>& From, EUINavigation Direction,
	const TSharedPtr<SWidget>& To)
{
	const TSharedPtr<SWidget> FromControl = FindFirstControl(From);
	const TSharedPtr<SWidget> ToControl = FindFirstControl(To);
	if (!FromControl.IsValid() || !ToControl.IsValid())
	{
		return false;
	}

	TSharedPtr<FNavigationMetaData> Navigation = FromControl->GetMetaData<FNavigationMetaData>();
	if (!Navigation.IsValid())
	{
		Navigation = MakeShared<FNavigationMetaData>();
		FromControl->AddMetadata(Navigation.ToSharedRef());
	}
	Navigation->SetNavigationExplicit(Direction, ToControl);
	return true;
}
