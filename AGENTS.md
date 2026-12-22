# AGENTS.md

Guidance for AI coding assistants (Copilot, Cursor, Codex, Claude Code) working
in a project that consumes the **Unreal UMG Design System** plugin, or in this
repo itself.

## What this project is

A source-only Unreal Engine 5.8 plugin (class prefix `Ds`) providing design
tokens (`UDsTheme`), 40+ themed UMG widgets, a 213-icon SVG set, runtime
theming, focus and screen-reader support, and a W3C design-token pipeline. It
ships **no content assets**; everything is C++.

Three modules: `UmgDesignSystem` (runtime), `UmgDesignSystemEditor`, and
`UmgDesignSystemCommonUI` (optional, compiles to nothing without CommonUI).

## Golden rules (do not violate)

1. **Use `Ds` widgets, not stock widgets, for anything user-facing.** `UDsButton`
   instead of `UButton` + hand styling, `UDsText` instead of `UTextBlock` with a
   hardcoded font, `UDsTextBox` instead of `UEditableTextBox`, `UDsDropdown`
   instead of `UComboBoxString`, `UDsStack` instead of `UVerticalBox` with typed
   padding, `UDsListView` instead of `UListView`, and so on. The point of the
   system is that no screen carries literal colours, sizes, or fonts.

2. **Never hardcode a colour, radius, spacing, font size, or control height.**
   Resolve the theme and read tokens:
   ```cpp
   const UDsTheme& T = ThemeBinding.Resolve(this);   // inside a Ds widget
   const UDsTheme* T = UDsTheme::Resolve(Widget);    // anywhere else
   T->Primary.Base
   T->GetRadius(EDsRadius::MD)
   T->GetSpace(EDsSpace::S4)              // density-scaled; prefer this
   T->GetControlHeight(EDsControlSize::Medium)
   T->GetIconSize(EDsIconSize::MD)
   T->MakeFontInfo(EDsTextRole::Body1)
   ```
   In Blueprint use `UDsStyleLibrary`. Reading `T->Space4` directly gives the
   *authored* value and ignores density — occasionally right, usually not.

3. **Sizes are tokens too.** Control heights, icon sizes, toggle geometry, and
   the focus ring live in `UDsTheme::Metrics` (`FDsMetrics`). If you need a
   number the system does not have, add it there — do not write a literal.
   `Tools/lint_ds.py` fails the build for literals in the style layer.

4. **Signal theme changes through `FDsThemeEvents::Broadcast()`** (immediate) or
   `RequestBroadcast()` (coalesced to end of frame). Never call
   `OnThemeChanged.Broadcast()` directly — the revision counter that lets widgets
   skip redundant work is bumped in `Broadcast`, not by the delegate.

5. **Anything handed to a Slate *setter* must outlive the frame.**
   `SImage::SetImage` and `SButton::SetButtonStyle` retain the raw pointer. Use a
   UObject member, or a `TSharedPtr` from `FDsStyleCache`. Draw elements are the
   opposite — `FSlateDrawElement::MakeBox` copies, so a local brush in `OnPaint`
   is fine.

6. **Never pass a temporary to a stock `UEditableTextBox::SetWidgetStyle`.** UE
   5.8 points the live Slate widget at the *argument* (`&InStyle`), so a
   temporary dangles and crashes the next prepass. `UDsTextBox` handles this
   internally; the rule is for stock-widget styling.

7. **Null exposed slot pointers in `ReleaseSlateResources`.** A `.Expose(Slot)`
   pointer dies with its panel, and `SynchronizeProperties` runs whether or not
   Slate is alive.

8. **Icons by name, white paint only.** `"chevron_left"`, `"sword"`,
   `"settings"` — file names under `Resources/Icons/`, no extension. New icons
   must paint white (fill *or* stroke) so the tint cascade works.

9. **Variants over custom colours.** A destructive action is
   `EDsButtonVariant::Danger`, not a red tint. Need a sixth variant? Register it
   in `UDsTheme::ButtonVariants` and set `UDsButton::CustomVariant` — do not edit
   the enum, and do not fork.

10. **Pills are `FDsStyles::GetPillRadius(Theme, Height)` at draw time.** Do not invent pill-radius tokens.

11. **Label icon-only controls.** Every widget labels itself for a screen reader
    from its visible text; an icon-only button has none, so fill in
    `AccessibleLabel`.

## API map

| Need | Use |
| --- | --- |
| The active theme (never null) | `UDsTheme::Resolve(WorldContext)` / BP `UDsStyleLibrary::GetResolvedTheme` |
| The theme inside a Ds widget | `ThemeBinding.Resolve(this)` — cached against the revision |
| Swap theme at runtime | `UDsThemeSubsystem::SetActiveTheme` / `SetActiveThemePreset` |
| Per-player theme (split-screen) | `UDsPlayerThemeSubsystem::SetPlayerTheme` |
| Accessibility switches | `UDsThemeSubsystem::SetReducedMotion / SetTextScale / SetDensity / SetColorVision` |
| React to theme swaps (C++) | subscribe via `FDsThemeBinding`, or `FDsThemeEvents::OnThemeChanged` |
| React to theme swaps (BP) | `UDsThemeSubsystem::OnThemeChanged` |
| React to a widget's event (C++) | its `...Native` mirror - `UDsButton::OnClickedNative` |
| A shared style (preferred) | `FDsStyleCache::GetButtonStyle / GetTextStyle / GetTextBoxStyle / GetCardBrush / GetScrollBarStyle / GetSliderStyle` |
| A one-off style | `FDsStyles::MakeButtonStyle / MakeTextStyle / MakeTextBoxStyle / MakeSliderStyle / MakeProgressBarStyle / MakeCardBrush` |
| Register a new variant | `UDsStyleLibrary::RegisterButtonVariant` / `RegisterBadgeVariant` |
| An icon brush for custom Slate | `UDsIconLibrary::MakeIconBrush(Name, Size, Tint)` |
| An icon that fills (health, air, ammo) | `UDsIconMeter` - `SetPercent`, `LowThreshold`, `Motion` |
| Time as a picture (hold, cooldown, countdown) | `UDsRing` - a ring that closes round an icon |
| A count as a shape (stars, lives, charges) | `UDsPips` - fractional `Value` drains the last pip |
| A widget that stays on a thing in the world | `UDsWorldMarkerLayer::AddMarker` + `SetMarkerLocation` |
| A key or a mouse button as a picture | `UDsInputPrompt::KeyboardIcon` (`mouse_left`, `key_shift`, ...) |
| A panel of glass over a moving picture | `UDsGlass` - a `UDsSurface` that blurs what is behind it and is lit, with no outline; `bBlurBackground = false` for a small pane or a row of them |
| All icon names | `UDsIconLibrary::GetIconNames()` |
| An IconName property with a dropdown | `UPROPERTY(... meta = (GetOptions = "/Script/UmgDesignSystem.DsIconLibrary.GetIconNameOptions"))` |
| Rounded/circle brushes from tokens | `FDsStyles::MakeRoundedBrush / MakeCircleBrush` |
| The focus ring in raw paint code | `FDsStyles::MakeFocusRingParams` + `DsFocusRing::Paint` |
| Screen-reader labelling | `DsAccessibility::SetLabel / SetAuto / SetDecorative / SetChildrenAccessible` |
| Toasts and modals | `UDsOverlaySubsystem::ShowToast / ShowConfirm` |
| Tabbed panels | `UDsTabs::OnTabChanged` → `UWidgetSwitcher::SetActiveWidgetIndex` |
| A long list | `UDsListView` / `UDsTileView` with a `UDsListRow` subclass as the entry |
| Accept a Ds drag in custom Slate | `DragDropEvent.GetOperationAs<FDsDragDropOp>()` |
| The last input device | `FDsInputDevice::GetCurrent()` / `OnDeviceChanged()` |
| Design tokens in/out | `FDsTokenIO::ExportToJson / ExportToCss / ImportFromJson`, or `Ds.Tokens.*` |
| Contrast checking | `UDsTheme::ContrastRatio`, `UDsStyleLibrary::PassesContrastAA` |
| The showcase | **Window → Design System** in the editor; `Ds.Gallery` in game |
| Benchmarks | `Ds.Bench [count]` |

## Repository layout

```
UmgDesignSystem.uplugin          descriptor (EnabledByDefault, EngineVersion 5.8.0)
Resources/Icons/*.svg            the 213-icon set (staged NonUFS at package time)
Source/UmgDesignSystem/          runtime module
  Public/
    DsTypes.h                    every enum
    DsMetrics.h                  FDsMetrics - component geometry tokens
    DsTheme.h                    UDsTheme + inheritance + FDsThemeEvents
    DsThemeBinding.h             FDsThemeBinding - the lifecycle contract in one member
    DsThemeSubsystem.h           per-game-instance theme + accessibility layer
    DsPlayerThemeSubsystem.h     per-local-player override
    DsOverlaySubsystem.h         toasts and modals
    DsSettings.h                 project settings
    DsStyles.h                   token -> Slate style builders + FDsStyleCache
    DsIconLibrary.h              icon registry + vector brush factory
    DsStyleLibrary.h             Blueprint wrappers
    DsAccessibility.h            screen-reader labelling
    DsInputDevice.h              last-used input device
    DsTokenIO.h                  W3C DTCG import/export
    Slate/S*.h                   custom Slate widgets
    Widgets/Ds*.h                the UMG widgets
  Private/                       implementations, Tests/, Ds.* console commands
Source/UmgDesignSystemEditor/    gallery tab, theme details panel, token dialogs
Source/UmgDesignSystemCommonUI/  optional bridge; compiles out without CommonUI
Tools/*.py                       lint, SVG validation, doc generation, image diff
docs/                            generated and hand-written reference
```

## Conventions when editing the system

- Class prefix `Ds`; one widget family per header under `Widgets/`; custom Slate
  under `Slate/`.
- Every widget follows the restyle contract: `ThemeBinding.Bind` in
  `RebuildWidget`, styles applied in a private `ApplyDsStyle()` called from
  `SynchronizeProperties` and the theme handler, `ThemeBinding.Unbind()` plus
  reset Slate pointers in `ReleaseSlateResources`, and `GetPaletteCategory`
  (`#if WITH_EDITOR`) returning "Design System".
- `ApplyDsStyle` must early-out when its Slate widgets are invalid —
  `SynchronizeProperties` runs whether or not Slate is alive.
- Every `BlueprintAssignable` event carries a `<Name>Native` mirror declared
  beside it and broadcast on the line after it, everywhere it fires. Blueprint
  binds a `UFUNCTION`; C++ binds a lambda that captured which row it is for.
  `Tools/lint_ds.py` fails a missing mirror and a mirror that fires from fewer
  places than the event.
- In raw `OnPaint` code, multiply `Brush->GetTint(InWidgetStyle)` into the
  element tint yourself (use `DsSlateDraw::DrawBrush`). `MakeBox` does not apply
  a brush's own tint, and skipping it renders fills white.
- Palette values are authored as hex in `UDsTheme::ApplyPreset` via
  `Hex(0xRRGGBB)`. The dark preset doubles as the CDO defaults, so change it
  deliberately and keep the other presets in step.
- Local variables named `Slot` shadow `UUserWidget::Slot` and fail the build
  (`C4458`, warnings-as-errors); name them `AddedSlot`.

## Validate changes

```bash
python Tools/lint_ds.py            # the rules above, enforced
python Tools/validate_svg.py       # icon set
python Tools/gen_widget_docs.py    # regenerate docs/WIDGETS.md
```

Then, against a UE 5.8 project with the plugin in `Plugins/`:

```
UnrealEditor-Cmd <project>.uproject -ExecCmds="Automation RunTests UmgDesignSystem" \
  -TestExit="Automation Test Queue Empty" -unattended -nopause -nullrhi

UnrealEditor-Cmd <project>.uproject -game -windowed -resx=1600 -resy=1000 \
  -nosplash -unattended -nopause -ExecCmds="Ds.Gallery shotquit"
```

26 passing tests plus a gallery screenshot in `Saved/Screenshots/` means the
whole stack works: module load, theme resolve, every widget's construction and
teardown, a theme swap across all of them, icon rasterization, and paint. Repeat
with `Ds.Gallery shotquit light` to exercise the runtime re-theme path — that
variant is what caught the `SetWidgetStyle` engine bug.
