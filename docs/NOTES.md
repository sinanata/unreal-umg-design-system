# Engineering notes

Each of these cost real debugging time. They are written down so the next person
— including the next version of the maintainer — does not spend it again.

## Slate

### `MakeBox` does not apply your brush's tint

`FSlateDrawElement::MakeBox` ignores the brush's own `TintColor`. Engine widgets
all multiply `Brush->GetTint(InWidgetStyle)` into the element tint themselves,
and raw `OnPaint` code must too. Skipping it renders every **fill** white while
**outlines** — a separate shader input — keep their colours.

That exact miss shipped in this plugin's first cut as white-on-white toggles.
The fix and the rule now live in `DsSlateDraw::DrawBrush`, which every custom Ds
paint path goes through.

### Draw elements copy brushes; widget setters retain pointers

These look similar and behave oppositely:

```cpp
FSlateDrawElement::MakeBox(Out, Layer, Geo, &LocalBrush, ...);  // safe: copies
MyImage->SetImage(&LocalBrush);                                 // NOT safe: retains
```

`FSlateBoxPayload::SetBrush` carries the comment *"Do not store the brush. It is
possible brushes are destroyed after an element is enqueued for rendering"* — it
extracts the margin, tiling, and resource handle and keeps none of the pointer.
Widget setters do the opposite: `SImage::SetImage` and
`SButton::SetButtonStyle` hold the raw pointer until they are told otherwise.

So a temporary brush is fine in `OnPaint` and fatal in a setter. Anything handed
to a setter lives in a member — or, better, in a `TSharedPtr` from
`FDsStyleCache`, which is both stable and shared.

### A UE 5.8 lifetime bug, found and fenced

`UEditableTextBox::SetWidgetStyle` points the live Slate widget at its
**argument** rather than at the copied member:

```cpp
// Engine/Source/Runtime/UMG/Private/Components/EditableTextBox.cpp:392
void UEditableTextBox::SetWidgetStyle(const FEditableTextBoxStyle& InStyle)
{
    WidgetStyle = InStyle;
    if (MyEditableTextBlock.IsValid())
    {
        MyEditableTextBlock->SetStyle(&InStyle);   // &InStyle, not &WidgetStyle
    }
}
```

Pass a temporary — as any computed-style caller would — and the next Slate
prepass reads a dead stack value. In this plugin that was a hard crash one frame
after a runtime theme switch.

`DsTextBox` keeps the cache's shared style in a member (`StyleRef`) and passes
`*StyleRef`, so the address Slate stores belongs to an object the widget keeps
alive. **If you restyle a stock `UEditableTextBox` dynamically, store your style
somewhere that outlives the call.**

### An exposed slot pointer dies with its panel

`.Expose(SlotPtr)` hands out a raw `FSlot*` owned by the panel. When
`ReleaseSlateResources` drops the panel, that pointer dangles — and
`SynchronizeProperties` runs whether or not Slate is alive, so the next property
edit writes through it.

The symptom is a fatal *"The FChildren is destroyed. You probably have 1 widget
owned by 2 different FChildren"*, which points at the panel rather than at the
stale pointer. `Tools/lint_ds.py` now fails a build for any exposed slot that a
UWidget holds and does not null in `ReleaseSlateResources`.

### `UListViewBase::RebuildWidget` is `final`

You cannot hook a list view's construction there. Override
`RebuildListWidget()` instead — the base class calls into it, and it runs before
`SListView` is handed the style members, which is exactly when the theme has to
have written them.

### `UComboBoxString::ForegroundColor` is construction-only

The header says so outright: *"this property is only set at construction and is
not modifiable at runtime."* A combo box whose foreground is
`FSlateColor::UseForeground()` therefore inherits from an ancestor forever.

Left to the viewport's default that is a mid grey — which happens to read on a
dark palette and fails WCAG badly on a light one. `DsDropdown` wraps the combo
in a foreground-propagating `SBorder` and sets that on every restyle, which is
the only way the selected value can follow a runtime theme swap.

## UMG

### Pills are computed, not tokenized

Slate's rounded-box brush takes exact corner radii, so a pill is `Height * 0.5f`
at draw time. Stylesheet systems need a stack of pill-radius workaround tokens
for the same result; here they are unnecessary, and `FDsMetrics` deliberately
has none.

### Per-state ink rides the style

`FButtonStyle`'s `NormalForeground` / `HoveredForeground` /
`PressedForeground` / `DisabledForeground`, combined with
`FSlateColor::UseForeground()` on the label and glyph, mean text and icon
colours track press, hover, and disabled with **zero bound attributes and zero
per-frame work**. This is why no Ds widget binds a colour attribute.

### One custom Slate widget where the stock one cannot

`SCheckBox` cannot vary its background by check state — its `Background*`
brushes are hover-state only — and one `FSlateBrush` cannot compose "accent box
plus tick glyph". So switch, checkbox, and radio share `SDsToggle`, a leaf
widget that paints layered rounded boxes plus the icon set's `check.svg`, and
implements hover, focus, and Space/Enter/gamepad activation directly.

### `UWidget`'s accessibility properties are editor-only

`AccessibleBehavior` and friends are `WITH_EDITORONLY_DATA`, feeding a **private**
`USlateAccessibleWidgetData`. A plugin cannot reach them from a packaged build.

The runtime path is `SWidget::SetAccessibleBehavior`, which is what `UWidget`
itself ends up calling — so `DsAccessibility` sets it on the Slate widget
directly. The reported widget *type* still comes from the underlying Slate
widget's own accessible implementation, which is why widgets built on `SButton`
and `SSlider` announce correctly for free.

### A local named `Slot` fails the build

It shadows `UUserWidget::Slot`, and warnings are errors here (`C4458`). Name it
`AddedSlot`. `Tools/lint_ds.py` checks for it.

## The system

### The CDO is the fallback theme

The dark palette lives in the `UDsTheme` constructor, so "no assets, no config"
is a fully working state — packaged builds included — and a missing or un-cooked
theme asset degrades to dark with one clear warning instead of a broken UI.

It also means `UDsTheme::Resolve` can promise never to return null, which
removes a null check from every widget in the system.

### Inheritance materializes rather than indirects

A child theme copies every non-overridden token from its parent on load and on
edit, instead of forwarding each read. Token access stays a plain field read —
no indirection in the hot path — and the trade is that a parent change needs a
re-materialize, which the editor and the subsystems already trigger.

Cycles are depth-capped rather than detected exactly: a mis-authored asset
degrades to "ignores its parent" instead of hanging the editor.

### The theme signal is global and payload-free

`FDsThemeEvents::OnThemeChanged` carries nothing. Widgets re-resolve *their own*
theme through their own world, so one broadcast restyles two PIE clients running
different themes correctly. Always signal through `FDsThemeEvents::Broadcast()`
or `RequestBroadcast()` — the revision counter that lets widgets skip redundant
work is bumped there, not by the delegate.

### `Ds.Gallery` waits for the world

`-ExecCmds` runs before the game viewport and the local player exist, so the
command retries on a short timer until both are ready instead of silently doing
nothing. `shot` / `shotquit` capture through
`FSlateApplication::TakeScreenshot` — the Slate-side capture reliably includes
UI, unlike `FScreenshotRequest`'s ShowUI path in `-game`.
