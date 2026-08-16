// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsTypes.h"
#include "DsThemeBinding.h"
#include "Styling/SlateTypes.h"
#include "Widgets/SBoxPanel.h"
#include "DsButton.generated.h"

class SBox;
class SDsButton;
class SImage;
class STextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDsButtonEvent);

/**
 * The design-system button: label, optional leading icon, five color
 * variants, three sizes - all resolved from the active theme.
 *
 * Set Text and pick a Variant; there is nothing else to wire. An empty Text
 * with an Icon renders the square icon-button form; with the Danger variant,
 * the destructive icon button.
 *
 * Needs a sixth variant? Add one to UDsTheme::ButtonVariants and name it in
 * CustomVariant - no enum edit, no fork.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsButton : public UWidget
{
	GENERATED_BODY()

public:
	UDsButton();

	/** Button label. Leave empty (with an Icon) for a square icon button. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	FText Text;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsButtonVariant Variant = EDsButtonVariant::Primary;

	/**
	 * A variant from UDsTheme::ButtonVariants, overriding Variant when set.
	 * The extension point: register tokens under your own name at startup and
	 * use them here.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (GetOptions = "/Script/UmgDesignSystem.DsStyleLibrary.GetButtonVariantOptions"))
	FName CustomVariant;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsControlSize Size = EDsControlSize::Medium;

	/** Optional leading icon, by icon name ("check", "chevron_left", ...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (GetOptions = "/Script/UmgDesignSystem.DsIconLibrary.GetIconNameOptions"))
	FName Icon;

	/**
	 * What a screen reader announces. Empty uses Text - which is why an
	 * icon-only button is the one form that needs this filled in.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System|Accessibility")
	FText AccessibleLabel;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsButtonEvent OnClicked;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsButtonEvent OnPressed;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsButtonEvent OnReleased;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsButtonEvent OnHovered;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsButtonEvent OnUnhovered;

	/**
	 * C++ mirrors of the five events above.
	 *
	 * A dynamic delegate binds a UFUNCTION and nothing else, which is fine for
	 * one button on a screen and awkward for a row of them: telling which one
	 * fired means a member per button or a lookup by widget pointer, where a
	 * lambda simply captures it.
	 */
	FSimpleMulticastDelegate OnClickedNative;
	FSimpleMulticastDelegate OnPressedNative;
	FSimpleMulticastDelegate OnReleasedNative;
	FSimpleMulticastDelegate OnHoveredNative;
	FSimpleMulticastDelegate OnUnhoveredNative;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetText(FText InText);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetVariant(EDsButtonVariant InVariant);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetCustomVariant(FName InVariant);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetSize(EDsControlSize InSize);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetIcon(FName InIcon);

	UFUNCTION(BlueprintCallable, Category = "Design System|Accessibility")
	void SetAccessibleLabel(FText InLabel);

	/** Move keyboard/gamepad focus here. */
	UFUNCTION(BlueprintCallable, Category = "Design System")
	void FocusButton();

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

	FReply SlateHandleClicked();
	void SlateHandlePressed();
	void SlateHandleReleased();
	void SlateHandleHovered();
	void SlateHandleUnhovered();

	/**
	 * Shared style from FDsStyleCache. Slate retains the raw pointer, and the
	 * shared reference is what keeps it alive - the same guarantee a member
	 * copy gave, without a copy per button on screen.
	 */
	TSharedPtr<const FButtonStyle> ButtonStyle;
	FSlateBrush IconBrush;

	TSharedPtr<SBox> MyBox;
	TSharedPtr<SDsButton> MyButton;
	TSharedPtr<SImage> MyIcon;
	TSharedPtr<STextBlock> MyLabel;
	SHorizontalBox::FSlot* IconSlot = nullptr;

	FDsThemeBinding ThemeBinding;
};
