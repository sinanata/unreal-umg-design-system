// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsInputPrompt.h"

#include "DsAccessibility.h"
#include "DsIconLibrary.h"
#include "DsInputDevice.h"
#include "DsStyles.h"
#include "DsTheme.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

EDsInputDevice UDsInputPrompt::GetActiveDevice() const
{
	if (bOverrideDevice)
	{
		return Device;
	}

	// What the player last actually pressed - not whether a pad is attached,
	// which is true for a great many keyboard players.
	return FDsInputDevice::GetCurrent();
}

TSharedRef<SWidget> UDsInputPrompt::RebuildWidget()
{
	MyLabel = SNew(STextBlock).Justification(ETextJustify::Center);
	MyGlyph = SNew(SImage).Image(&GlyphBrush);

	SAssignNew(MyChip, SBorder)
		.BorderImage(&ChipBrush)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SAssignNew(MyGlyphBox, SBox)
				[
					MyGlyph.ToSharedRef()
				]
			]
		];

	// Label and glyph swap places rather than coexisting: a chip shows one or
	// the other, never both.
	MyChip->SetContent(
		SNew(SBox)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SOverlay)
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				MyLabel.ToSharedRef()
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				MyGlyphBox.ToSharedRef()
			]
		]);

	MyBox = SNew(SBox)[MyChip.ToSharedRef()];

	ThemeBinding.Bind(this, &UDsInputPrompt::HandleThemeChanged);

	InputMethodHandle = FDsInputDevice::OnDeviceChanged()
		.AddUObject(this, &UDsInputPrompt::HandleInputMethodChanged);

	ApplyDsStyle();
	return MyBox.ToSharedRef();
}

void UDsInputPrompt::ApplyDsStyle()
{
	if (!MyChip.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);
	const EDsInputDevice Active = GetActiveDevice();
	LastDevice = Active;

	const float Height = Theme.GetControlHeight(Size);

	// A key chip reads as a physical key: recessed surface, strong hairline,
	// square-ish corners. Deliberately not the button style - it is not a thing
	// you click on screen.
	ChipBrush = FDsStyles::MakeRoundedBrush(Theme.SurfaceElevated, Theme.RadiusSM,
		Theme.BorderStrong, Theme.BorderThin);
	MyChip->SetBorderImage(&ChipBrush);
	MyChip->SetPadding(FMargin(Theme.GetSpace(EDsSpace::S2), 0.0f));

	MyBox->SetHeightOverride(Height);
	MyBox->SetMinDesiredWidth(Height);

	FText Label;
	bool bUseGlyph = false;
	FName GlyphName = GamepadIcon;
	switch (Active)
	{
	case EDsInputDevice::Gamepad:
		if (GamepadKey.IsEmpty())
		{
			bUseGlyph = true;
		}
		else
		{
			Label = GamepadKey;
		}
		break;
	case EDsInputDevice::Touch:
		Label = TouchLabel.IsEmpty() ? LOCTEXT("TouchTap", "Tap") : TouchLabel;
		break;
	case EDsInputDevice::KeyboardMouse:
	default:
		// A mouse button or a key with no letter is drawn, not spelled.
		if (!KeyboardIcon.IsNone())
		{
			bUseGlyph = true;
			GlyphName = KeyboardIcon;
		}
		else
		{
			Label = KeyboardKey;
		}
		break;
	}

	MyLabel->SetText(Label);
	MyLabel->SetFont(Theme.MakeFontInfo(Theme.Caption.Size, EDsFontWeight::Bold));
	MyLabel->SetColorAndOpacity(FSlateColor(Theme.TextPrimary));
	MyLabel->SetVisibility(bUseGlyph ? EVisibility::Collapsed : EVisibility::Visible);

	const float GlyphSize = Theme.GetIconSize(EDsIconSize::SM);
	GlyphBrush = UDsIconLibrary::MakeIconBrush(GlyphName, GlyphSize, Theme.TextPrimary);
	MyGlyph->SetImage(&GlyphBrush);
	MyGlyphBox->SetWidthOverride(GlyphSize);
	MyGlyphBox->SetHeightOverride(GlyphSize);
	MyGlyphBox->SetVisibility(bUseGlyph ? EVisibility::Visible : EVisibility::Collapsed);

	// A glyph is announced by the key's own text where there is one: "E", not
	// the name of a picture.
	DsAccessibility::SetLabel(MyChip, !bUseGlyph ? Label
		: (Active == EDsInputDevice::KeyboardMouse && !KeyboardKey.IsEmpty()) ? KeyboardKey
		: FText::FromName(GlyphName));
	DsAccessibility::SetChildrenAccessible(MyChip, false);
}

void UDsInputPrompt::HandleInputMethodChanged()
{
	// Restyle only on a real change: this fires more often than the device
	// actually differs, and a prompt row can be twenty widgets deep.
	if (MyChip.IsValid() && GetActiveDevice() != LastDevice)
	{
		ApplyDsStyle();
	}
}

void UDsInputPrompt::HandleThemeChanged()
{
	if (MyChip.IsValid())
	{
		ApplyDsStyle();
	}
}

void UDsInputPrompt::SetKeys(FText InKeyboardKey, FText InGamepadKey, FName InGamepadIcon)
{
	KeyboardKey = InKeyboardKey;
	GamepadKey = InGamepadKey;
	GamepadIcon = InGamepadIcon;
	ApplyDsStyle();
}

void UDsInputPrompt::SetKeyboardIcon(FName InKeyboardIcon)
{
	if (KeyboardIcon != InKeyboardIcon)
	{
		KeyboardIcon = InKeyboardIcon;
		ApplyDsStyle();
	}
}

void UDsInputPrompt::SetKeyboardKey(FText InKeyboardKey)
{
	if (!KeyboardKey.EqualTo(InKeyboardKey))
	{
		KeyboardKey = InKeyboardKey;
		ApplyDsStyle();
	}
}

void UDsInputPrompt::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyDsStyle();
}

void UDsInputPrompt::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);

	if (InputMethodHandle.IsValid())
	{
		FDsInputDevice::OnDeviceChanged().Remove(InputMethodHandle);
		InputMethodHandle.Reset();
	}

	MyBox.Reset();
	MyChip.Reset();
	MyLabel.Reset();
	MyGlyph.Reset();
	MyGlyphBox.Reset();
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsInputPrompt::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
