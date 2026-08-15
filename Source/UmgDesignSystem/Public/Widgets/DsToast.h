// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "Styling/SlateBrush.h"
#include "Templates/PimplPtr.h"
#include "DsToast.generated.h"

class SBorder;
class SBox;
class SImage;
class STextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDsToastEvent);

/**
 * A transient message: a severity stripe down the leading edge, an icon, a
 * title, an optional line of detail, and a dismiss button.
 *
 * Severity is carried three ways at once - stripe colour, icon, and wording -
 * because colour alone fails for a quarter of players under a red-green
 * dichromacy, and a "something went wrong" that reads as neutral grey is
 * indistinguishable from a status update.
 *
 * Usually you do not build one of these directly: UDsOverlaySubsystem::ShowToast
 * stacks them, times them out, and cleans them up.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsToast : public UWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsSeverity Severity = EDsSeverity::Info;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System", meta = (MultiLine = true))
	FText Message;

	/** Show the dismiss button. Off for toasts that time out on their own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bDismissible = true;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsToastEvent OnDismissed;

	/**
	 * Native mirror of OnDismissed. A dynamic delegate carries no sender, so a
	 * host managing several toasts needs a binding that already knows which
	 * one it belongs to - that is a weak lambda, which only this can take.
	 */
	FSimpleMulticastDelegate OnDismissedNative;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetToast(EDsSeverity InSeverity, FText InTitle, FText InMessage);

	/** Fires OnDismissed; the host decides what removal means. */
	UFUNCTION(BlueprintCallable, Category = "Design System")
	void Dismiss();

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
	FReply HandleDismissClicked();

	/** Icon name for a severity - the redundant channel beside colour. */
	static FName SeverityIcon(EDsSeverity Severity);

	FSlateBrush CardBrush;
	FSlateBrush StripeBrush;
	FSlateBrush IconBrush;

	TSharedPtr<SBox> MyBox;
	TSharedPtr<SBorder> MyCard;
	TSharedPtr<SImage> MyStripe;
	TSharedPtr<SBox> MyStripeBox;
	TSharedPtr<SImage> MyIcon;
	TSharedPtr<SBox> MyIconBox;
	TSharedPtr<STextBlock> MyTitle;
	TSharedPtr<STextBlock> MyMessage;
	TPimplPtr<struct FDsToastButtons> Buttons;

	FDsThemeBinding ThemeBinding;
};
