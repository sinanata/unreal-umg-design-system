# Accessibility

A design system decides these things once, for every screen built on it. That is
the whole argument for putting them here rather than in a checklist each team
works through separately — and it is why the defaults matter more than the
options.

## What you get without doing anything

**Every focusable control draws a focus ring.** Hover and focus are different
states with different audiences: hover brightens a border for a pointer, focus
draws a ring for a controller. In 0.1.0 the toggle collapsed both into one
visual, which meant a gamepad user could not see where they were. The ring is
its own token (`UDsTheme::FocusRing`), separate from the accents, so it stays
visible against every surface *and* against a filled Primary or Danger button.

**One ring, not two.** Slate draws a focus rectangle of its own from
`SWidget::Paint` on every focusable widget — `FAppStyle`'s `"FocusRectangle"`,
in the editor's blue at the editor's corner radius, unaware of any theme. Every
Ds control answers `OnQueryShowFocus` with `false` to take it off, so what you
see is the themed ring and nothing else. A custom widget of your own gets the
same treatment by sitting inside an `SDsFocusRing` — which draws no ring at all
if you set `RingWidth` to 0 and just want the engine's rectangle gone.

**The focus chain goes where you can see it.** `UDsScrollBox` scrolls the newly
focused control into view (Slate's default is not to), which is the difference
between a tab order that continues below the fold and one that looks like it
died at the last visible control. It also answers up and down over its own
content rather than over the hit-test grid — the grid only holds what was
painted, so without this a controller cannot reach anything scrolled past the
edge. Sections with nothing focusable in them are skipped rather than ending
the chain. And a range slider spends two stops — lower thumb, then upper —
because it is two sliders wearing one track.

**Getting focus into a screen is your job, and `DsFocus` does it.** A UMG widget
added to the viewport does not take focus; the viewport keeps it and swallows
navigation as game input, which is the bug that reads as *the gamepad does
nothing until I click*. Hand focus over with the input mode, not after it:

```cpp
const TSharedRef<SWidget> Root = MyMenu->TakeWidget();
FInputModeGameAndUI InputMode;
InputMode.SetWidgetToFocus(DsFocus::FindFirstControl(Root));   // a control, not the root
PC->SetInputMode(InputMode);
```

`DsFocus::LinkNavigation` covers the hops geometry cannot make — a fixed header
above a scrolling page, a sidebar beside a list. Prefer it to
`UWidget::SetNavigationRuleExplicit`, which aims at the target's *cached* Slate
widget: for most widgets that is a wrapper that cannot take focus, and the
navigation then quietly does nothing.

**A controller can drag.** It cannot drag, so it carries: Accept lifts a
`UDsDragChip`, any direction moves between the `UDsDropZone`s — which join the
navigation chain only while something is in hand — and Accept puts it down.
Back cancels. Your `OnItemDropped` handler does not change.

**Every widget labels itself for a screen reader.** Buttons announce their text,
badges their content, toasts their severity first and their detail second. A
composed control announces once rather than once per part, because
`DsAccessibility::SetChildrenAccessible(Widget, false)` is set on anything built
from an icon plus a label.

**Both shipped palettes clear WCAG AA for body text.** This is asserted in the
test suite, not assumed: `UmgDesignSystem.Theme.Contrast` fails the build if
text on any surface tier, ink on any filled button variant, or the focus ring
against surface drops below its threshold.

**Colour is never the only channel.** A toast carries severity as a stripe, an
icon, *and* wording. A disabled stepper button is disabled, not just dimmed.

## What you turn on

All four are theme-level and reach every widget at once. Set them in project
settings for a build-wide default, or at runtime per player.

```cpp
UDsThemeSubsystem* Themes = GetGameInstance()->GetSubsystem<UDsThemeSubsystem>();
Themes->SetReducedMotion(true);
Themes->SetTextScale(1.3f);
Themes->SetDensity(EDsDensity::Spacious);
Themes->SetColorVision(EDsColorVision::Deuteranopia);
```

**Reduced motion** collapses every animation to an instant state change. Widgets
read `GetMotionFast()` rather than the raw token, so one flag covers the button
press, the toggle knob, and the skeleton pulse without any of them knowing the
setting exists — and the animation timers are not registered at all rather than
running a zero-length interpolation.

**Text scale** multiplies every role in the type ramp. Layouts that size to
content survive 1.3× comfortably; fixed heights are what break, which is why
density and `bEnforceMinTouchTarget` exist alongside it.

**Density** scales control heights, spacing, and icon sizes together, so
`Spacious` is a legitimate large-targets mode as well as a 10-foot one.

**Colour vision** re-maps the five accents to a palette that stays separable
under the common dichromacies, using the Okabe–Ito set. Rarity colours are
re-mapped too, because rarity is meaning carried purely by colour. The test
suite asserts that no two accents collapse into each other under any of the
three modes.

A caveat worth stating plainly: this is a sound starting point, not a
substitute for testing with your own content. Simulated dichromacy and lived
experience are not the same thing.

## Touch and pointer targets

`Metrics.MinTouchTarget` (44px by default) is a floor, not a scale. Turn on
`bEnforceMinTouchTarget` and control heights clamp up to it without anything
shrinking — the cheapest way to make a desktop layout usable on a phone.

## For screen readers

Enable the platform layer with `Accessibility.Enable 1`, and keep
`bScreenReaderSupport` on in project settings (it is on by default).

Two things are worth knowing about the boundary:

- **The announced text is ours; the announced *type* is Slate's.** Widgets built
  on `SButton` and `SSlider` report as buttons and sliders for free. The custom
  `SDsToggle` announces as a generic control, because declaring a type means
  subclassing `FSlateAccessibleWidget` — which is on the list, not in the box.
- **`UWidget`'s accessibility properties are editor-only.** They feed a private
  `USlateAccessibleWidgetData` a plugin cannot reach from a packaged build, so
  `DsAccessibility` sets the behaviour on the Slate widget directly. That is
  what `UWidget` itself ends up doing.

## When you are building screens

The system handles the parts that generalise. These are the parts that do not:

- **Fill in `AccessibleLabel` on icon-only controls.** An icon button announces
  its `Text`, and an icon-only button has none. This is the single most common
  gap, and the one place the default cannot be right.
- **Order matters.** Focus follows widget order; a visually reordered layout
  reads in the order it was built, not the order it appears.
- **Do not rely on the ring alone for "where am I" in a long list.** Use
  `DsListView`'s selection state, which is a colour *and* a border.
- **Check your own palette.** The theme asset's details panel scores every pair
  the palette actually renders and marks the failures. A custom brand colour is
  exactly the case the shipped presets cannot vouch for.

## Checking your work

```
Ds.Gallery                  # every widget, every state, one screen
Accessibility.Enable 1      # then walk it with a screen reader
```

In C++ or Blueprint:

```cpp
const float Ratio = UDsStyleLibrary::GetContrastRatio(Foreground, Background);
const bool bPasses = UDsStyleLibrary::PassesContrastAA(Foreground, Background);
```
