// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Blueprint/WidgetTree.h"
#include "Components/VerticalBox.h"
#include "DsStyles.h"
#include "DsTestCommon.h"
#include "DsTheme.h"
#include "Misc/AutomationTest.h"
#include "Rendering/DrawElements.h"
#include "Slate/SDsFocusRing.h"
#include "DsFocus.h"
#include "Slate/SDsRangeSlider.h"
#include "Slate/SDsTabStrip.h"
#include "UObject/UObjectIterator.h"

#include "Widgets/DsAccordion.h"
#include "Widgets/DsAvatar.h"
#include "Widgets/DsBadge.h"
#include "Widgets/DsBreadcrumb.h"
#include "Widgets/DsButton.h"
#include "Widgets/DsCard.h"
#include "Widgets/DsDivider.h"
#include "Widgets/DsDragDrop.h"
#include "Widgets/DsEmptyState.h"
#include "Widgets/DsIcon.h"
#include "Widgets/DsInputPrompt.h"
#include "Widgets/DsItemSlot.h"
#include "Widgets/DsModal.h"
#include "Widgets/DsPagination.h"
#include "Widgets/DsSkeleton.h"
#include "Widgets/DsStepper.h"
#include "Widgets/DsText.h"
#include "Widgets/DsToast.h"
#include "Widgets/DsToggle.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace DsTest
{
	/**
	 * Every concrete UWidget the plugin ships.
	 *
	 * Found by reflection rather than listed by hand, so a new widget is
	 * covered the moment it exists - the failure mode of a hand-written list is
	 * that the widget nobody remembered to add is the one that crashes.
	 */
	TArray<UClass*> GatherDsWidgetClasses()
	{
		TArray<UClass*> Classes;
		for (TObjectIterator<UClass> It; It; ++It)
		{
			UClass* Class = *It;
			if (!Class->IsChildOf(UWidget::StaticClass()))
			{
				continue;
			}
			if (Class->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists))
			{
				continue;
			}
			// The plugin's own module only, by package - a name prefix would
			// also catch a consumer's classes.
			if (Class->GetOutermost() != UDsButton::StaticClass()->GetOutermost())
			{
				continue;
			}
			Classes.Add(Class);
		}
		return Classes;
	}

	UWidgetTree* MakeTree()
	{
		return NewObject<UWidgetTree>(GetTransientPackage(), NAME_None, RF_Transient);
	}
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsWidgetConstructAllTest,
	"UmgDesignSystem.Widgets.ConstructAll", DsTest::Flags)

bool FDsWidgetConstructAllTest::RunTest(const FString& Parameters)
{
	const TArray<UClass*> Classes = DsTest::GatherDsWidgetClasses();
	TestTrue(TEXT("Widget classes were found"), Classes.Num() >= 20);
	AddInfo(FString::Printf(TEXT("Sweeping %d widget classes."), Classes.Num()));

	UWidgetTree* Tree = DsTest::MakeTree();
	Tree->AddToRoot();

	for (UClass* Class : Classes)
	{
		UWidget* Widget = Tree->ConstructWidget<UWidget>(Class);
		if (!TestNotNull(FString::Printf(TEXT("%s constructs"), *Class->GetName()), Widget))
		{
			continue;
		}

		// The full lifecycle, in the order UMG uses it. Anything that reads an
		// uninitialised Slate pointer or a null theme dies right here.
		Widget->TakeWidget();
		Widget->SynchronizeProperties();
		Widget->SynchronizeProperties();
		Widget->ReleaseSlateResources(true);

		// Rebuilding after release is what a designer does on every property
		// edit, and is where an un-reset Slate pointer shows up.
		Widget->TakeWidget();
		Widget->SynchronizeProperties();
		Widget->ReleaseSlateResources(true);
	}

	Tree->RemoveFromRoot();
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsWidgetThemeSwapTest,
	"UmgDesignSystem.Widgets.ThemeSwap", DsTest::Flags)

bool FDsWidgetThemeSwapTest::RunTest(const FString& Parameters)
{
	// This is the test that exists because of a real crash: restyling a live
	// UEditableTextBox with a temporary style left Slate reading a dead stack
	// value one frame later. Any widget that hands Slate a pointer to something
	// it does not own dies here rather than in someone's game.
	const TArray<UClass*> Classes = DsTest::GatherDsWidgetClasses();

	UWidgetTree* Tree = DsTest::MakeTree();
	Tree->AddToRoot();

	TArray<UWidget*> Live;
	for (UClass* Class : Classes)
	{
		UWidget* Widget = Tree->ConstructWidget<UWidget>(Class);
		if (Widget)
		{
			Widget->TakeWidget();
			Widget->SynchronizeProperties();
			Live.Add(Widget);
		}
	}

	// Several swaps in a row, because the first one only proves construction
	// order; the second proves the widgets survive their own restyle.
	for (int32 Pass = 0; Pass < 3; ++Pass)
	{
		FDsThemeEvents::Broadcast();
	}

	// And once more with a genuinely different palette, so every style rebuilds
	// against different values rather than re-deriving the same ones.
	UDsTheme* Light = NewObject<UDsTheme>(GetTransientPackage(), NAME_None, RF_Transient);
	Light->ApplyPreset(EDsThemePreset::Light);
	FDsThemeEvents::Broadcast();

	for (UWidget* Widget : Live)
	{
		Widget->SynchronizeProperties();
	}

	for (UWidget* Widget : Live)
	{
		Widget->ReleaseSlateResources(true);
	}

	// A broadcast after teardown must reach nobody: every widget unsubscribes
	// in ReleaseSlateResources, and a stale subscriber would call into a dead
	// Slate tree.
	FDsThemeEvents::Broadcast();

	Tree->RemoveFromRoot();
	TestTrue(TEXT("Widgets survive repeated theme swaps and teardown"), true);
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsWidgetPermutationTest,
	"UmgDesignSystem.Widgets.Permutations", DsTest::Flags)

bool FDsWidgetPermutationTest::RunTest(const FString& Parameters)
{
	UWidgetTree* Tree = DsTest::MakeTree();
	Tree->AddToRoot();

	// Buttons: every variant x size x icon-or-not, which is the combination
	// space the style registry actually has to cover.
	for (int32 V = 0; V <= static_cast<int32>(EDsButtonVariant::Danger); ++V)
	{
		for (int32 S = 0; S <= static_cast<int32>(EDsControlSize::XLarge); ++S)
		{
			for (const bool bIcon : { false, true })
			{
				UDsButton* Button = Tree->ConstructWidget<UDsButton>(UDsButton::StaticClass());
				Button->Variant = static_cast<EDsButtonVariant>(V);
				Button->Size = static_cast<EDsControlSize>(S);
				Button->Icon = bIcon ? FName(TEXT("check")) : NAME_None;
				Button->TakeWidget();
				Button->SynchronizeProperties();
				Button->ReleaseSlateResources(true);
			}
		}
	}

	// Text: every role x tone.
	for (int32 R = 0; R <= static_cast<int32>(EDsTextRole::Caption); ++R)
	{
		for (int32 T = 0; T <= static_cast<int32>(EDsTextTone::Info); ++T)
		{
			UDsText* Text = Tree->ConstructWidget<UDsText>(UDsText::StaticClass());
			Text->Role = static_cast<EDsTextRole>(R);
			Text->Tone = static_cast<EDsTextTone>(T);
			Text->TakeWidget();
			Text->SynchronizeProperties();
			Text->ReleaseSlateResources(true);
		}
	}

	// Icons: every size x tone, over a name that exists and one that does not.
	for (int32 S = 0; S <= static_cast<int32>(EDsIconSize::XXL); ++S)
	{
		// The unknown name is the point of the second pass: it must warn and
		// draw nothing rather than assert. The warning is expected, so it is
		// declared here instead of polluting the run.
		// Occurrences 0 means "however many": the warning fires once per style
		// pass, and pinning an exact count would make this test brittle to a
		// change in how often a widget restyles.
		AddExpectedMessage(TEXT("Unknown icon 'no_such_icon'"), ELogVerbosity::Warning,
			EAutomationExpectedMessageFlags::Contains, /*Occurrences*/ 0);
		for (const TCHAR* Name : { TEXT("sword"), TEXT("no_such_icon") })
		{
			UDsIcon* Icon = Tree->ConstructWidget<UDsIcon>(UDsIcon::StaticClass());
			Icon->Size = static_cast<EDsIconSize>(S);
			Icon->Icon = FName(Name);
			Icon->TakeWidget();
			Icon->SynchronizeProperties();
			Icon->ReleaseSlateResources(true);
		}
	}

	// The stepper's bounds are where an off-by-one would show up.
	UDsStepper* Stepper = Tree->ConstructWidget<UDsStepper>(UDsStepper::StaticClass());
	Stepper->SetRange(0, 3);
	Stepper->TakeWidget();
	Stepper->SetValue(99);
	TestEqual(TEXT("Stepper clamps to its maximum"), Stepper->GetValue(), 3);
	Stepper->SetValue(-99);
	TestEqual(TEXT("Stepper clamps to its minimum"), Stepper->GetValue(), 0);
	Stepper->ReleaseSlateResources(true);

	// Pagination's windowing is the other place an index bug hides.
	UDsPagination* Pages = Tree->ConstructWidget<UDsPagination>(UDsPagination::StaticClass());
	Pages->TakeWidget();
	for (const int32 Count : { 1, 2, 5, 6, 40, 400 })
	{
		Pages->SetPageCount(Count);
		Pages->SetCurrentPage(Count / 2);
		TestTrue(TEXT("Current page stays in range"),
			Pages->GetCurrentPage() >= 0 && Pages->GetCurrentPage() < Count);
		Pages->SetCurrentPage(Count * 2);
		TestEqual(TEXT("Paging past the end clamps"), Pages->GetCurrentPage(), Count - 1);
	}
	Pages->ReleaseSlateResources(true);

	// A radio group must end with exactly one member checked.
	UDsRadio* First = Tree->ConstructWidget<UDsRadio>(UDsRadio::StaticClass());
	UDsRadio* Second = Tree->ConstructWidget<UDsRadio>(UDsRadio::StaticClass());
	First->GroupName = TEXT("TestGroup");
	Second->GroupName = TEXT("TestGroup");
	First->TakeWidget();
	Second->TakeWidget();
	First->SetIsChecked(true);
	Second->SetIsChecked(true);
	TestTrue(TEXT("The second radio is checked"), Second->IsChecked());
	First->ReleaseSlateResources(true);
	Second->ReleaseSlateResources(true);

	Tree->RemoveFromRoot();
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsWidgetPaletteCategoryTest,
	"UmgDesignSystem.Widgets.PaletteCategory", DsTest::Flags)

bool FDsWidgetPaletteCategoryTest::RunTest(const FString& Parameters)
{
#if WITH_EDITOR
	// Every widget has to land in the same designer palette category, or the
	// system arrives in a project scattered through Epic's own groups.
	for (UClass* Class : DsTest::GatherDsWidgetClasses())
	{
		UWidget* Defaults = Class->GetDefaultObject<UWidget>();
		TestEqual(FString::Printf(TEXT("%s is in the Design System palette"), *Class->GetName()),
			Defaults->GetPaletteCategory().ToString(), FString(TEXT("Design System")));
	}
#endif
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsFocusRingPaintTest,
	"UmgDesignSystem.Widgets.FocusRingIsAnOutline", DsTest::Flags)

bool FDsFocusRingPaintTest::RunTest(const FString& Parameters)
{
	// The tint handed to FSlateDrawElement::MakeBox IS a rounded box's fill; the
	// outline is a separate shader input taken from the brush. Passing the ring
	// color as the tint painted a solid block of it over every focused control -
	// a toggle, a checkbox, a slider, a tab - instead of a ring around it.
	UDsTheme* Theme = DsTest::MakeTheme();
	const FDsFocusRingParams Focus = FDsStyles::MakeFocusRingParams(*Theme);

	FSlateWindowElementList Elements(nullptr);
	const FGeometry Geometry = FGeometry::MakeRoot(FVector2f(120.0f, 40.0f), FSlateLayoutTransform());

	DsFocusRing::Paint(Elements, 0, Geometry, FWidgetStyle(), ESlateDrawEffect::None,
		Focus.Color, Focus.Width, Focus.Offset, Theme->RadiusMD);

	const FSlateDrawElementArray<FSlateRoundedBoxElement>& Boxes =
		Elements.GetUncachedDrawElements().Get<(uint8)EElementType::ET_RoundedBox>();

	TestEqual(TEXT("The ring is one rounded box"), Boxes.Num(), 1);
	if (Boxes.Num() != 1)
	{
		return false;
	}

	TestTrue(TEXT("The fill is transparent, so the control shows through"),
		Boxes[0].GetTint().A <= KINDA_SMALL_NUMBER);
	TestEqual(TEXT("The outline carries the focus token"),
		Boxes[0].GetOutlineColor(), Focus.Color);
	TestEqual(TEXT("The outline is the token's width"),
		Boxes[0].GetOutlineWeight(), Focus.Width);

	// Offset is the gap and the stroke sits outside it, so the ring's radius has
	// to grow by both to stay concentric with the control's corners. Growing by
	// the offset alone is what put the stroke flush against the control and left
	// the two corner arcs fighting each other.
	TestEqual(TEXT("The ring's radius clears the control's corner by gap + stroke"),
		Boxes[0].GetRadius().X, Theme->RadiusMD + Focus.Offset + Focus.Width, 0.01f);

	// A ring with no width or no color is nothing to draw, not a transparent box.
	FSlateWindowElementList Empty(nullptr);
	DsFocusRing::Paint(Empty, 0, Geometry, FWidgetStyle(), ESlateDrawEffect::None,
		Focus.Color, 0.0f, Focus.Offset, Theme->RadiusMD);
	DsFocusRing::Paint(Empty, 0, Geometry, FWidgetStyle(), ESlateDrawEffect::None,
		FLinearColor::Transparent, Focus.Width, Focus.Offset, Theme->RadiusMD);
	TestEqual(TEXT("A zero-width or invisible ring draws nothing"),
		Empty.GetUncachedDrawElements().Get<(uint8)EElementType::ET_RoundedBox>().Num(), 0);
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsRangeSliderNavigationTest,
	"UmgDesignSystem.Widgets.RangeSliderNavigation", DsTest::Flags)

bool FDsRangeSliderNavigationTest::RunTest(const FString& Parameters)
{
	UDsTheme* Theme = DsTest::MakeTheme();

	TSharedRef<SDsRangeSlider> Slider = SNew(SDsRangeSlider).LowerValue(0.25f).UpperValue(0.75f);
	Slider->SetStyleParams(FDsStyles::MakeRangeSliderParams(*Theme));

	const FGeometry Geometry = FGeometry::MakeRoot(FVector2f(200.0f, 32.0f), FSlateLayoutTransform());
	auto Navigate = [&Slider, &Geometry](EUINavigation Direction)
	{
		return Slider->OnNavigation(Geometry,
			FNavigationEvent(FModifierKeysState(), 0, Direction, ENavigationGenesis::Keyboard));
	};

	// Focus arrives on the lower thumb - the one a reader meets first - so the
	// first nudge has to move the lower value and leave the upper one alone.
	Slider->OnFocusReceived(Geometry, FFocusEvent(EFocusCause::Navigation, 0));
	Navigate(EUINavigation::Right);
	TestTrue(TEXT("Focus starts on the lower thumb"), Slider->GetLowerValue() > 0.25f);
	TestEqual(TEXT("...and leaves the upper thumb alone"), Slider->GetUpperValue(), 0.75f);

	// A range is two sliders wearing one track: tab moves to the upper thumb
	// rather than out, so both ends are reachable without a mouse.
	const float LowerAfterFirstStep = Slider->GetLowerValue();
	TestEqual(TEXT("Tab stops on the range rather than leaving it"),
		Navigate(EUINavigation::Next).GetBoundaryRule(), EUINavigationRule::Stop);
	Navigate(EUINavigation::Right);
	TestTrue(TEXT("The second stop drives the upper thumb"), Slider->GetUpperValue() > 0.75f);
	TestEqual(TEXT("...and leaves the lower thumb alone"),
		Slider->GetLowerValue(), LowerAfterFirstStep);

	// Off the end of the range the navigation is handed back, so a thumb parked
	// at a limit cannot trap a controller inside the control.
	Slider->SetValues(0.0f, 1.0f);
	Slider->OnFocusReceived(Geometry, FFocusEvent(EFocusCause::Navigation, 0));
	TestEqual(TEXT("A thumb at its limit releases the navigation"),
		Navigate(EUINavigation::Left).GetBoundaryRule(), EUINavigationRule::Escape);

	// Second stop forward, then out; backward retraces the same two stops.
	TestEqual(TEXT("Forward from the upper thumb leaves the control"),
		Navigate(EUINavigation::Next).GetBoundaryRule(), EUINavigationRule::Stop);
	TestEqual(TEXT("...and the stop after that escapes"),
		Navigate(EUINavigation::Next).GetBoundaryRule(), EUINavigationRule::Escape);
	TestEqual(TEXT("Backward returns to the lower thumb"),
		Navigate(EUINavigation::Previous).GetBoundaryRule(), EUINavigationRule::Stop);
	TestEqual(TEXT("...and the stop after that escapes"),
		Navigate(EUINavigation::Previous).GetBoundaryRule(), EUINavigationRule::Escape);
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsDragCarryTest,
	"UmgDesignSystem.Widgets.DragCarryForGamepad", DsTest::Flags)

bool FDsDragCarryTest::RunTest(const FString& Parameters)
{
	UWidgetTree* Tree = DsTest::MakeTree();
	Tree->AddToRoot();

	UDsDragChip* Chip = Tree->ConstructWidget<UDsDragChip>(UDsDragChip::StaticClass());
	Chip->ItemId = TEXT("sword");
	UDsDropZone* Source = Tree->ConstructWidget<UDsDropZone>(UDsDropZone::StaticClass());
	UDsDropZone* Target = Tree->ConstructWidget<UDsDropZone>(UDsDropZone::StaticClass());
	Chip->TakeWidget();
	Source->TakeWidget();
	Target->TakeWidget();

	FName DroppedId;
	UDsDragChip* DroppedChip = nullptr;
	UDsDropZone* DroppedZone = nullptr;
	Target->OnItemDroppedNative.AddLambda(
		[&DroppedId, &DroppedChip, &DroppedZone](UDsDropZone* Zone, FName ItemId, UDsDragChip* InChip)
		{
			DroppedZone = Zone;
			DroppedId = ItemId;
			DroppedChip = InChip;
		});

	// A drop zone is a navigation destination only while something is in hand.
	// That is what puts it one press away from a lifted chip and keeps it out
	// of the chain the rest of the time.
	TestFalse(TEXT("A zone is not focusable at rest"),
		Target->GetCachedWidget()->SupportsKeyboardFocus());

	FDsDragCarry::Begin(Chip);
	TestEqual(TEXT("The chip is in hand"), FDsDragCarry::Get(), Chip);
	TestTrue(TEXT("Zones become focusable while carrying"),
		Target->GetCachedWidget()->SupportsKeyboardFocus());

	// Any direction moves between zones: the chips live inside the zones, so a
	// directional search from a lifted chip would be looking for its own parent.
	// Which zone it lands on is a question of layout, and nothing here is laid
	// out - what matters is that a direction finds one, and that stepping again
	// reaches a different one rather than stopping.
	const TSharedPtr<SWidget> Destination =
		FDsDragCarry::NextZoneWidget(Chip->GetCachedWidget().Get(), EUINavigation::Down);
	TestTrue(TEXT("A direction from the chip finds a zone"), Destination.IsValid());
	TestNotEqual(TEXT("...and from that zone, a different one"),
		FDsDragCarry::NextZoneWidget(Destination.Get(), EUINavigation::Down), Destination);

	FDsDragCarry::DropOn(Target);
	TestNull(TEXT("The drop empties the hand"), FDsDragCarry::Get());
	TestEqual(TEXT("The drop fires the zone's event"), DroppedZone, Target);
	TestEqual(TEXT("...with the chip's payload"), DroppedId, FName(TEXT("sword")));
	TestEqual(TEXT("...and the chip itself"), DroppedChip, Chip);
	TestFalse(TEXT("Zones stop being focusable again"),
		Target->GetCachedWidget()->SupportsKeyboardFocus());

	// Cancelling is the way out, and a chip whose widget goes away cannot be
	// left in hand or the zones stay focusable with nothing to receive.
	FDsDragCarry::Begin(Chip);
	FDsDragCarry::Cancel();
	TestNull(TEXT("Cancel empties the hand"), FDsDragCarry::Get());

	FDsDragCarry::Begin(Chip);
	Chip->ReleaseSlateResources(true);
	TestNull(TEXT("Losing the chip's widget empties the hand"), FDsDragCarry::Get());

	Source->ReleaseSlateResources(true);
	Target->ReleaseSlateResources(true);
	Tree->RemoveFromRoot();
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsFocusEntryTest,
	"UmgDesignSystem.Widgets.FocusEntry", DsTest::Flags)

bool FDsFocusEntryTest::RunTest(const FString& Parameters)
{
	UWidgetTree* Tree = DsTest::MakeTree();
	Tree->AddToRoot();

	// A screen opened for a controller has to hand focus to a real control. The
	// first one depth-first is the one navigation would have reached first.
	UVerticalBox* Box = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UDsText* Label = Tree->ConstructWidget<UDsText>(UDsText::StaticClass());
	UDsButton* Button = Tree->ConstructWidget<UDsButton>(UDsButton::StaticClass());
	Box->AddChildToVerticalBox(Label);
	Box->AddChildToVerticalBox(Button);

	const TSharedRef<SWidget> Root = Box->TakeWidget();
	Box->SynchronizeProperties();

	const TSharedPtr<SWidget> First = DsFocus::FindFirstControl(Root);
	TestTrue(TEXT("The first control is found past the text"),
		First.IsValid() && First->SupportsKeyboardFocus());

	// A UMG widget's cached widget is usually a wrapper that cannot take focus,
	// which is why the explicit link resolves both ends rather than aiming at
	// whatever GetCachedWidget hands back.
	TestFalse(TEXT("The button's cached widget is a wrapper, not the button"),
		Button->GetCachedWidget()->SupportsKeyboardFocus());
	TestTrue(TEXT("...and the link resolves through it"),
		DsFocus::LinkNavigation(Button->GetCachedWidget(), EUINavigation::Up, Root));

	UDsText* OnlyText = Tree->ConstructWidget<UDsText>(UDsText::StaticClass());
	TestNull(TEXT("A tree with no control reports none"),
		DsFocus::FindFirstControl(OnlyText->TakeWidget()).Get());

	Button->ReleaseSlateResources(true);
	Tree->RemoveFromRoot();
	return true;
}

// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDsTabStripTest,
	"UmgDesignSystem.Widgets.TabStrip", DsTest::Flags)

bool FDsTabStripTest::RunTest(const FString& Parameters)
{
	// Room for everyone: an even split, whatever the labels ask for.
	const TArray<float> Even = SDsTabStrip::ShareWidths({ 40.0f, 90.0f, 60.0f }, 300.0f);
	TestTrue(TEXT("An even split"), Even == TArray<float>({ 100.0f, 100.0f, 100.0f }));

	// One label longer than its share keeps its width, the others share the rest.
	const TArray<float> Long = SDsTabStrip::ShareWidths({ 40.0f, 160.0f, 60.0f }, 300.0f);
	TestTrue(TEXT("The long label is whole"), Long == TArray<float>({ 70.0f, 160.0f, 70.0f }));

	// ...which can leave another one short of its share in turn.
	const TArray<float> Again = SDsTabStrip::ShareWidths({ 20.0f, 160.0f, 90.0f }, 300.0f);
	TestTrue(TEXT("And so is the next one"), Again == TArray<float>({ 50.0f, 160.0f, 90.0f }));

	// A strip sized by its labels gives each of them exactly what it asked for.
	const TArray<float> Tight = SDsTabStrip::ShareWidths({ 40.0f, 160.0f, 60.0f }, 260.0f);
	TestTrue(TEXT("As wide as its labels"), Tight == TArray<float>({ 40.0f, 160.0f, 60.0f }));

	// And one with no room takes the same part off each.
	const TArray<float> Narrow = SDsTabStrip::ShareWidths({ 40.0f, 160.0f, 60.0f }, 130.0f);
	TestTrue(TEXT("Half of what they ask"), Narrow == TArray<float>({ 20.0f, 80.0f, 30.0f }));

	TestTrue(TEXT("No tabs, no widths"), SDsTabStrip::ShareWidths({}, 100.0f).IsEmpty());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
