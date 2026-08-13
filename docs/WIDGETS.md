# Widgets

All widgets live under the **Design System** category in the UMG designer palette, are fully usable from C++ and Blueprint, and restyle themselves on theme changes. Properties listed are the design-system ones; inherited stock properties (visibility, tooltips, `SetIsEnabled`, ...) all work as usual.

## DsButton

The workhorse. `Text`, `Variant` (Primary / Secondary / Tertiary / Ghost / Danger), `Size` (Small 28 / Medium 36 / Large 44), `Icon` (optional leading glyph, 14px with a 6px gap). Events: `OnClicked`, `OnPressed`, `OnReleased`, `OnHovered`, `OnUnhovered`.

- Empty `Text` + an `Icon` = the square icon button (neutral chrome, 20px glyph).
- Icon-only + `Danger` = the destructive icon button (soft red fill, red border and glyph).
- Pressing scales the button to 97% (95% icon-only) over `MotionFast` — every input path (mouse, touch, keyboard, gamepad accept) animates identically.
- Label and icon ride the style's per-state foreground: primary carries `TextOnAccent` ink, the saturated fills carry `TextPrimary`, disabled grays out — no configuration.

## DsText

`Role` (H1..Caption) + `Tone` (Default / Primary / Secondary / Disabled / OnAccent / Success / Warning / Danger / Info). `Default` resolves the role's natural color: supporting roles (Body2, Caption) read secondary, the rest primary. Wraps by default, because prose should; uncheck `AutoWrapText` for labels sitting next to fixed-size siblings.

## DsIcon

`Icon` (name with dropdown), `Size` preset or `CustomSize`, `Tone` (Default = text-secondary, the passive state). See [ICONS.md](ICONS.md).

## DsCard

A `Border` subclass: themed rounded surface (radius-lg, hairline border), `bElevated` for one tier up. Padding defaults to 16 and stays yours to edit. Put any layout inside.

## DsBadge

`Text`, `Variant` (Neutral / Success / Info / Special / Warning / Danger), `bSolid` (accent fill + on-accent ink instead of soft fill + accent ink), `bPill` (full pill corners, tag/chip form). 22px tall, caption-size bold with tracking.

## DsTabs

A tab strip in two orientations. `TabLabels`, optional `TabIcons`, `Orientation`, `ActiveIndex`, `OnTabChanged` (plus `OnTabChangedNative` in C++). Horizontal: 32px pill tabs sharing the width of a 4px-padded elevated container, active tab in the accent with on-accent ink. Vertical (side nav): 40px items with 18px leading icons stacked in a surface panel; the active item wears a soft accent wash with accent ink and a bold label. The strip only owns which tab is active — pair it with a `WidgetSwitcher` (or any panel logic) for tabbed panels, as the gallery's Tabbed Panels and Vertical Tabs cards demonstrate.

## DsToggle / DsCheckBox / DsRadio

All three wrap the same custom Slate control. `bIsChecked`, `SetIsChecked`, `OnCheckStateChanged`.

- **DsToggle**: 44x24 pill switch; the knob slides and the track cross-fades to the accent over `MotionFast`.
- **DsCheckBox**: 20x20 rounded box; fills with the accent and fades in a 12px vector tick (`check.svg`).
- **DsRadio**: 20px ring whose border adopts the accent while an 8px dot scales in. Input only switches it ON; radios sharing a `GroupName` inside the same widget tree uncheck each other automatically.
- Keyboard: focusable, Space/Enter/gamepad-accept toggle. Hover and focus brighten the border.

Pair with a `DsText` label in a horizontal box (the controls ship bare by design).

## DsSlider

Stock `Slider` behavior with the system look: 6px pill track (surface-elevated), 18px circular thumb in `TextPrimary` so it inverts cleanly between themes.

## DsRangeSlider

A dual-thumb slider on the same geometry: 6px pill track, an accent fill spanning the two 18px thumbs. `LowerValue` / `UpperValue` (normalized 0..1; lower can never pass upper), `SetValues`, `OnValuesChanged`. Dragging grabs the nearest thumb; with keyboard focus the arrow keys nudge the thumb moved last.

## DsProgressBar

Pill track and fill; `Accent` picks the fill ramp (health = Primary, XP = Secondary, danger = Danger...) and `BarHeight` its thickness — 8 is the ds-progress bar, 10/20/24 are the game-meter sizes. `SetPercent` as usual. For a vertical meter, set the stock `BarFillType` to `BottomToTop`; `BarHeight` then reads as the bar's width.

## DsTextBox

Stock `EditableTextBox` (hint text, password, commit events) in a 40px recessed well: deepest-surface fill that lifts to `Surface` with an accent border on focus, border-strong on hover, gray in read-only. Height is enforced by an internal wrapper so font metrics can't drift it.

## DsTextArea

Stock `MultiLineEditableTextBox` in the same recessed well with uniform padding and a 96px floor that grows with content. For a character counter, bind `OnTextChanged` to a `DsText` caption below it — the gallery's Inputs card shows the pattern.

## DsSearchBox

The input well with an always-visible 18px magnifier on the left and a clear button that appears on the right while a term is entered. `HintText`, `GetText` / `SetText`, `OnTextChanged`, `OnTextCommitted`. The well border brightens on hover and lifts to surface with an accent border while the field has focus.

## DsDropdown

Stock `ComboBoxString` (options, `SetSelectedIndex`, selection events) wearing the well as its closed state, with a 12px chevron. The open menu is an elevated card: rows wash surface-hover on hover and soft accent when selected.

## DsDivider

1px hairline in the border color. `Orientation`, `Thickness`.

## DsSpinner

Self-animating circular throbber, accent-tinted, `Size` Small/Medium/Large (~20/30/44px).

## DsScrollBox

A vertical scroll container (one child) wearing the system scrollbar: an 8px pill thumb in border-strong that brightens under the cursor, no track, no arrow buttons. `bAutoHideScrollbar` fades the bar out when idle and back in on scroll or hover. `ScrollToStart` / `ScrollToEnd`. The gallery's own page scroller is one.

## DsDragChip / DsDropZone

The drag & drop pair. `DsDragChip` is a draggable 24px pill (`ItemId`, `Label`, optional 14px `Icon`, `bAccented` for the soft-accent equipped look): picking it up dims the chip to 35% and floats a ghost of it — the chip on an elevated surface with a 2px accent border at 92% opacity. `DsDropZone` is a surface panel (one content slot) that washes soft accent under a hovering chip and fires `OnItemDropped(Zone, ItemId, Chip)` on release. The zone only reports; what happens to the item (reparent, swap, spawn) stays the consumer's decision — the gallery moves the chip into the receiving zone. Custom Slate drop targets can accept chips by checking for `FDsDragDropOp`.

## DsGalleryWidget

The living style guide — every widget above in every variant, all icons, the palette shelf (dark, light, and twelve ported Codigrate IDE palettes), and composed patterns: item and detail cards, a confirm dialog, edge-striped toasts, an empty state, a live drag & drop demo, tabbed settings panels (horizontal and side-nav), horizontal and vertical game meters, a stepper, pagination, avatars with status dots, skeleton loaders, and scrollbar demos (always-visible and auto-hiding). Sections are fixed-width cards in a wrapping grid — foundations first (colors with the palette shelf and a live hex read-out of every token, typography), then controls, then patterns — so the page reflows with the viewport. Spawn it from code (`CreateWidget<UDsGalleryWidget>`), drop it in a screen, or toggle it with the `Ds.Gallery` console command. Arguments compose: `light`, any palette name (`tokyo`, `sakura`, ...), `end` (open scrolled to the bottom), `shot` / `shotquit` (capture `Saved/Screenshots/.../DsGallery.png` for docs).
