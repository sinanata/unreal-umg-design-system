// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsThemeBinding.h"
#include "DsTypes.h"
#include "Styling/SlateBrush.h"
#include "Templates/PimplPtr.h"
#include "DsStepper.generated.h"

class SBorder;
class SBox;
class STextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDsStepperEvent, int32, NewValue);

/**
 * A quantity control: minus, the value, plus.
 *
 * The right control for a small bounded integer - stack size, party size,
 * round count - where a text field invites bad input and a slider makes exact
 * values fiddly. The buttons disable at the bounds rather than silently
 * clamping, so the limit is visible before it is hit.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsStepper : public UWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	int32 Value = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	int32 MinValue = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	int32 MaxValue = 99;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System", meta = (ClampMin = "1"))
	int32 Step = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	EDsControlSize Size = EDsControlSize::Medium;

	/**
	 * Written immediately before the number, e.g. "$".
	 *
	 * Inside the well rather than as a label beside it, because a unit that sits
	 * outside the control is a unit that stops belonging to the value the moment
	 * the row is rearranged - and a bare number on a control that spends money
	 * reads as a quantity.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	FText ValuePrefix;

	/** Written immediately after the number, e.g. "%" or "kg". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	FText ValueSuffix;

	/** Announced with the value, e.g. "Stack size". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System|Accessibility")
	FText AccessibleLabel;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsStepperEvent OnValueChanged;

	/** C++ mirror of OnValueChanged. */
	TMulticastDelegate<void(int32)> OnValueChangedNative;

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetValue(int32 InValue);

	UFUNCTION(BlueprintPure, Category = "Design System")
	int32 GetValue() const { return Value; }

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetRange(int32 InMin, int32 InMax);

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
	FReply HandleStep(int32 Direction);
	void CommitValue(int32 NewValue);

	FSlateBrush WellBrush;

	TSharedPtr<SBorder> MyWell;
	TSharedPtr<STextBlock> MyValueText;
	TSharedPtr<SBox> MyValueBox;

	/** The two buttons, in a struct that carries their style storage. */
	TPimplPtr<struct FDsStepperButtons> Buttons;

	FDsThemeBinding ThemeBinding;
};
