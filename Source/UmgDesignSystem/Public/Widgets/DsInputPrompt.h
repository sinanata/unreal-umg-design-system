// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "Styling/SlateBrush.h"
#include "DsInputPrompt.generated.h"

class SBorder;
class SBox;
class SImage;
class STextBlock;

/**
 * "Press [X] to interact" - the glyph that follows whatever the player is
 * actually holding.
 *
 * A prompt that says "E" to someone on a controller is worse than no prompt at
 * all, so this watches the last input device and swaps between a key chip and
 * a gamepad glyph without the screen around it knowing. The device is detected
 * from Slate's own last-used-input-method rather than from a plugin, which
 * keeps it working whether or not CommonUI or Enhanced Input is in play.
 *
 * The chip form is deliberate: a boxed glyph reads as "a thing you press" at a
 * glance, which plain text next to a label does not.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsInputPrompt : public UWidget
{
	GENERATED_BODY()

public:
	/** Shown on keyboard and mouse. Short: "E", "Space", "LMB". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	FText KeyboardKey;

	/**
	 * A glyph shown on keyboard and mouse instead of KeyboardKey: a mouse
	 * button ("mouse_left", "mouse_right", "mouse_wheel") or a key that has no
	 * letter ("key_shift", "key_space", "key_enter", "key_tab"). A picture of
	 * the button reads in any language, where "LMB" is an abbreviation somebody
	 * has to know. None keeps the text.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (GetOptions = "/Script/UmgDesignSystem.DsIconLibrary.GetIconNameOptions"))
	FName KeyboardIcon = NAME_None;

	/** Icon shown on a gamepad. The set carries gamepad, dpad, and joystick. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (GetOptions = "/Script/UmgDesignSystem.DsIconLibrary.GetIconNameOptions"))
	FName GamepadIcon = TEXT("gamepad");

	/** Optional gamepad face-button letter drawn instead of an icon: "A", "X". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	FText GamepadKey;

	/** Shown on touch, where there is nothing to press. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	FText TouchLabel;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsControlSize Size = EDsControlSize::Small;

	/**
	 * Force a device instead of following the player's. For a controls screen
	 * that shows every binding at once.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bOverrideDevice = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (EditCondition = "bOverrideDevice"))
	EDsInputDevice Device = EDsInputDevice::KeyboardMouse;

	/** The device the prompt is currently showing. */
	UFUNCTION(BlueprintPure, Category = "Design System")
	EDsInputDevice GetActiveDevice() const;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetKeys(FText InKeyboardKey, FText InGamepadKey, FName InGamepadIcon);

	/** The keyboard-and-mouse form as a glyph. None goes back to KeyboardKey's text. */
	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetKeyboardIcon(FName InKeyboardIcon);

	/** The keyboard-and-mouse form as text, leaving the gamepad form alone. */
	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetKeyboardKey(FText InKeyboardKey);

	// UWidget interface
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif
	// End UWidget interface

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void ApplyDsStyle();
	void HandleThemeChanged();
	void HandleInputMethodChanged();

	FSlateBrush ChipBrush;
	FSlateBrush GlyphBrush;

	TSharedPtr<SBox> MyBox;
	TSharedPtr<SBorder> MyChip;
	TSharedPtr<STextBlock> MyLabel;
	TSharedPtr<SImage> MyGlyph;
	TSharedPtr<SBox> MyGlyphBox;

	/** Cached so a device change only restyles when it really changed. */
	EDsInputDevice LastDevice = EDsInputDevice::KeyboardMouse;

	FDelegateHandle InputMethodHandle;
	FDsThemeBinding ThemeBinding;
};
