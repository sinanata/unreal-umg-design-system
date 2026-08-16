// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "DsEmptyState.generated.h"

class SBox;
class SDsButton;
class SImage;
class STextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDsEmptyStateEvent);

/**
 * The screen that says "there is nothing here yet, and here is what to do".
 *
 * Empty states are the first thing cut under deadline and the first thing
 * players hit: an empty inventory, a friends list before any friends, a search
 * with no results. Shipping one means the fallback is a designed state rather
 * than a blank panel.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsEmptyState : public UWidget
{
	GENERATED_BODY()

public:
	/** Large muted glyph above the copy. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System",
		meta = (GetOptions = "/Script/UmgDesignSystem.DsIconLibrary.GetIconNameOptions"))
	FName Icon = TEXT("bag");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	FText Title;

	/** One or two sentences. Says what to do, not just what is missing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System", meta = (MultiLine = true))
	FText Message;

	/** Leave empty for a state with no action. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	FText ActionText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsButtonVariant ActionVariant = EDsButtonVariant::Primary;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsEmptyStateEvent OnActionClicked;

	/** C++ mirror of OnActionClicked. */
	FSimpleMulticastDelegate OnActionClickedNative;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetTitle(FText InTitle);

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetMessage(FText InMessage);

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
	FReply HandleActionClicked();

	// Slate reads these by pointer; the members outlive the widgets.
	FSlateBrush IconBrush;
	TSharedPtr<const FButtonStyle> ActionStyle;

	TSharedPtr<SImage> MyIcon;
	TSharedPtr<STextBlock> MyTitle;
	TSharedPtr<STextBlock> MyMessage;
	TSharedPtr<SDsButton> MyAction;
	TSharedPtr<STextBlock> MyActionLabel;
	TSharedPtr<SBox> MyActionBox;
	TSharedPtr<SBox> MyIconBox;

	FDsThemeBinding ThemeBinding;
};
