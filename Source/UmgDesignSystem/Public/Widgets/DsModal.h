// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "Styling/SlateBrush.h"
#include "Templates/PimplPtr.h"
#include "DsModal.generated.h"

class SBorder;
class SBox;
class SImage;
class STextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDsModalEvent);

/**
 * A confirmation dialog: a scrim over the screen and a centred card carrying
 * a title, a message, and up to two actions.
 *
 * Two decisions worth knowing about:
 *
 *  - **The scrim swallows clicks.** A modal that lets you press what is behind
 *    it is not modal, and that failure only shows up under a fast player.
 *  - **Escape dismisses, Enter confirms**, and focus lands on the confirm
 *    button when the dialog opens, so a keyboard or gamepad user is never
 *    trapped in a dialog they cannot answer.
 *
 * UDsOverlaySubsystem::ShowConfirm builds and hosts one in a single call.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsModal : public UWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System", meta = (MultiLine = true))
	FText Message;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	FText ConfirmText;

	/** Leave empty for a single-action dialog. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	FText CancelText;

	/** Danger for destructive confirmations - deleting a save, leaving a match. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsButtonVariant ConfirmVariant = EDsButtonVariant::Primary;

	/** Clicking the scrim behaves as cancel. Off for decisions that must be answered. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bDismissOnScrimClick = true;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsModalEvent OnConfirmed;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsModalEvent OnCancelled;

	/** Native mirrors, for hosts that bind lambdas with the modal captured. */
	FSimpleMulticastDelegate OnConfirmedNative;
	FSimpleMulticastDelegate OnCancelledNative;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetModal(FText InTitle, FText InMessage, FText InConfirmText, FText InCancelText);

	/** Put keyboard/gamepad focus on the confirm button. */
	UFUNCTION(BlueprintCallable, Category = "Design System")
	void FocusConfirm();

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
	FReply HandleConfirm();
	FReply HandleCancel();

	FSlateBrush ScrimBrush;
	FSlateBrush CardBrush;

	TSharedPtr<SBorder> MyScrim;
	TSharedPtr<SBorder> MyCard;
	TSharedPtr<SBox> MyCardBox;
	TSharedPtr<STextBlock> MyTitle;
	TSharedPtr<STextBlock> MyMessage;
	TPimplPtr<struct FDsModalButtons> Buttons;

	FDsThemeBinding ThemeBinding;
};
