// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Widgets/DsStepper.h"

#include "DsAccessibility.h"
#include "DsWidgetHelpers.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "UmgDesignSystem"

/** Kept out of the header so the helper struct stays private to the module. */
struct FDsStepperButtons
{
	DsWidgetHelpers::FIconButton Minus;
	DsWidgetHelpers::FIconButton Plus;
};

TSharedRef<SWidget> UDsStepper::RebuildWidget()
{
	Buttons = MakePimpl<FDsStepperButtons>();
	Buttons->Minus.Build(FOnClicked::CreateUObject(this, &UDsStepper::HandleStep, -1));
	Buttons->Plus.Build(FOnClicked::CreateUObject(this, &UDsStepper::HandleStep, 1));

	MyValueText = SNew(STextBlock).Justification(ETextJustify::Center);

	SAssignNew(MyWell, SBorder)
		.BorderImage(&WellBrush)
		.VAlign(VAlign_Center)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				Buttons->Minus.Box.ToSharedRef()
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SAssignNew(MyValueBox, SBox)
				.VAlign(VAlign_Center)
				[
					MyValueText.ToSharedRef()
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				Buttons->Plus.Box.ToSharedRef()
			]
		];

	ThemeBinding.Bind(this, &UDsStepper::HandleThemeChanged);

	ApplyDsStyle();
	return MyWell.ToSharedRef();
}

void UDsStepper::ApplyDsStyle()
{
	if (!MyWell.IsValid())
	{
		return;
	}

	const UDsTheme& Theme = ThemeBinding.Resolve(this);

	WellBrush = FDsStyles::MakeRoundedBrush(Theme.SurfaceElevated, Theme.RadiusMD,
		Theme.BorderColor, Theme.BorderThin);
	MyWell->SetBorderImage(&WellBrush);
	MyWell->SetPadding(FMargin(Theme.BorderThin));

	Buttons->Minus.Restyle(Theme, TEXT("minus"), Size, TEXT("ghost"));
	Buttons->Plus.Restyle(Theme, TEXT("plus"), Size, TEXT("ghost"));

	// The bounds are shown, not just enforced: a disabled plus tells the player
	// they are at the cap before they press it.
	Buttons->Minus.Button->SetEnabled(Value > MinValue);
	Buttons->Plus.Button->SetEnabled(Value < MaxValue);

	// The prefix and suffix ride with the number rather than being drawn beside
	// the well, so a unit cannot be separated from the value it qualifies.
	const FText Shown = FText::Format(LOCTEXT("StepperValue", "{0}{1}{2}"),
		ValuePrefix, FText::AsNumber(Value), ValueSuffix);

	MyValueText->SetText(Shown);
	MyValueText->SetFont(Theme.MakeFontInfo(Theme.Body1.Size, EDsFontWeight::Bold));
	MyValueText->SetColorAndOpacity(FSlateColor(Theme.TextPrimary));
	// Wide enough for the largest value in range, so pressing does not resize
	// the control and shuffle everything beside it.
	MyValueBox->SetMinDesiredWidth(Theme.GetSpace(EDsSpace::S8) + Theme.GetSpace(EDsSpace::S2));

	const FText Announced = AccessibleLabel.IsEmpty()
		? Shown
		: FText::Format(LOCTEXT("StepperA11y", "{0}, {1}"), AccessibleLabel, Shown);
	DsAccessibility::SetLabel(MyWell, Announced);
	DsAccessibility::SetLabel(Buttons->Minus.Button, LOCTEXT("StepperDecrease", "Decrease"));
	DsAccessibility::SetLabel(Buttons->Plus.Button, LOCTEXT("StepperIncrease", "Increase"));
}

void UDsStepper::HandleThemeChanged()
{
	if (MyWell.IsValid())
	{
		ApplyDsStyle();
	}
}

FReply UDsStepper::HandleStep(int32 Direction)
{
	CommitValue(Value + Direction * FMath::Max(Step, 1));
	return FReply::Handled();
}

void UDsStepper::CommitValue(int32 NewValue)
{
	const int32 Clamped = FMath::Clamp(NewValue, MinValue, MaxValue);
	if (Clamped != Value)
	{
		Value = Clamped;
		ApplyDsStyle();
		OnValueChanged.Broadcast(Value);
		OnValueChangedNative.Broadcast(Value);
	}
}

void UDsStepper::SetValue(int32 InValue)
{
	CommitValue(InValue);
}

void UDsStepper::SetRange(int32 InMin, int32 InMax)
{
	MinValue = InMin;
	MaxValue = FMath::Max(InMin, InMax);
	CommitValue(Value);
	ApplyDsStyle();
}

void UDsStepper::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	Value = FMath::Clamp(Value, MinValue, MaxValue);
	ApplyDsStyle();
}

void UDsStepper::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	MyWell.Reset();
	MyValueText.Reset();
	MyValueBox.Reset();
	if (Buttons)
	{
		Buttons->Minus.Reset();
		Buttons->Plus.Reset();
	}
	Buttons.Reset();
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UDsStepper::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Design System");
}
#endif

#undef LOCTEXT_NAMESPACE
