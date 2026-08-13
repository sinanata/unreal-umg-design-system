// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsTypes.h"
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

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsControlSize Size = EDsControlSize::Medium;

	/** Optional leading icon, by icon name ("check", "chevron_left", ...). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (GetOptions = "/Script/UmgDesignSystem.DsIconLibrary.GetIconNameOptions"))
	FName Icon;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsButtonEvent OnClicked;

	/** Native mirror of OnClicked, for C++ callers that want lambdas/payloads. */
	FSimpleMulticastDelegate OnClickedNative;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsButtonEvent OnPressed;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsButtonEvent OnReleased;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsButtonEvent OnHovered;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsButtonEvent OnUnhovered;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetText(FText InText);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetVariant(EDsButtonVariant InVariant);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetSize(EDsControlSize InSize);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetIcon(FName InIcon);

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

	/** Stable storage for the Slate style pointer handed to SButton. */
	FButtonStyle ButtonStyle;
	FSlateBrush IconBrush;

	TSharedPtr<SBox> MyBox;
	TSharedPtr<SDsButton> MyButton;
	TSharedPtr<SImage> MyIcon;
	TSharedPtr<STextBlock> MyLabel;
	SHorizontalBox::FSlot* IconSlot = nullptr;

	FDelegateHandle ThemeChangedHandle;
};
