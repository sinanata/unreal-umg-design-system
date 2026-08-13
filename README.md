# Unreal UMG Design System

[![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.8-black?logo=unrealengine&logoColor=white)](https://www.unrealengine.com)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
[![PRs welcome](https://img.shields.io/badge/PRs-welcome-brightgreen.svg)](CONTRIBUTING.md)

A drop-in **design system for Unreal Engine UMG**: design tokens, themed C++ widgets, 120 vector icons, and live dark/light theming — with **zero content assets required**. Enable the plugin, drop `Ds` widgets in the UMG designer, and every color, radius, spacing, and font-size decision is already made and consistent: one palette, one type ramp, one component language, one icon set.

![The gallery in motion: live palette swapping, tabbed panels, drag & drop, range sliders, auto-hiding scrollbars - every frame is C++ widgets re-theming in place.](docs/screenshots/gallery-preview.gif)

| Dark (default) | Light |
| --- | --- |
| ![Gallery, dark theme](docs/screenshots/gallery-dark.png) | ![Gallery, light theme](docs/screenshots/gallery-light.png) |
| **Composed patterns** (cards, dialogs, toasts, empty states, ...) | **Codigrate "Tokyo"**, from the palette shelf |
| ![Gallery, composed patterns](docs/screenshots/gallery-dark-end.png) | ![Gallery, Tokyo palette](docs/screenshots/gallery-tokyo.png) |

Every screenshot is the same widget tree — the entire tree repaints through one theme call. The gallery ships a **palette shelf**: the built-in dark/light moods plus twelve ported [Codigrate](https://codigrate.com) IDE palettes, each one click (or one console argument) away. See it live in any project: enable the plugin, press Play, and type **`Ds.Gallery`** at the console.

## Why this exists

UMG ships great primitives but no design language. Every project re-invents button hierarchy, text ramps, input shells, toggle switches, and an icon pipeline — usually inconsistently across screens, usually as a side project of the actual game. The usual fix (style Blueprint assets per widget, CommonUI style stacks) trades that inconsistency for a forest of content assets that are hard to review, hard to diff, and hard to re-theme.

This repo is that work finished, and deliberately **all C++, no content**:

- **Design tokens in one place.** A `UDsTheme` asset (or just the built-in defaults) holds every color ramp, surface tier, text style, radius, spacing, border, and motion duration. Widgets never carry literal colors.
- **21 themed widgets** that appear under a "Design System" category in the UMG designer palette: Button (5 variants x 3 sizes, icon support, press-scale micro-interaction), Text (6-role type ramp), Icon, Card, Badge/Tag, Tabs (segmented strip or side nav), Toggle switch (animated knob), CheckBox (vector tick), Radio, Slider, RangeSlider (dual thumb), ProgressBar (horizontal or vertical), TextBox, TextArea, SearchBox, Dropdown, ScrollBox (pill scrollbar, optional auto-hide), Divider, Spinner, and a drag & drop pair (DragChip + DropZone) — plus the Gallery.
- **120 MIT-licensed SVG icons** rasterized at runtime by Slate's vector cache: crisp at any DPI and UI scale, no textures to import, addressed by name with an editor dropdown.
- **Runtime theming.** Swap the active theme (asset or built-in preset) and every Ds widget on screen re-resolves its style — the whole UI repaints, including the UMG designer preview when you edit a theme asset.
- **Blueprint escape hatch.** `UDsStyleLibrary` builds the same `FButtonStyle` / `FTextBlockStyle` / etc. from the theme so stock widgets and custom work can share the exact look.

## Requirements

| Requirement | Notes |
| --- | --- |
| **Unreal Engine 5.8** | Built and verified against 5.8. The APIs used (rounded-box brushes, runtime SVG brushes, per-state button foregrounds) exist since roughly UE 5.1–5.2, but earlier versions are not CI-verified — reports welcome. |
| C++ project | The plugin is source-only (that is what makes it reviewable and diff-able). Your project needs to be able to compile plugins — any project with a `Source/` folder qualifies. |

No dependencies beyond engine modules. No CommonUI requirement (it coexists fine with CommonUI projects).

## Installation

The repo **is** the plugin — clone it into your project's `Plugins/` folder:

```powershell
cd YourProject
git clone https://github.com/sinanata/unreal-umg-design-system Plugins/UmgDesignSystem
```

Or as a submodule, to keep the system updatable:

```bash
git submodule add https://github.com/sinanata/unreal-umg-design-system Plugins/UmgDesignSystem
```

Regenerate project files, build, launch. The plugin is `EnabledByDefault`, so there is nothing to switch on. Verify in seconds: press Play and run `Ds.Gallery` in the console (`` ` `` key).

## Quick start

**In the designer:** drop widgets from the **Design System** palette category. A login form is a `DsCard` containing two `DsTextBox`es (hint texts "Username" / "Password"), a `DsCheckBox` + `DsText` row, and a `DsButton` with Text "Sign in" — no styling work at all, and it already honors dark/light.

**From C++:**

```cpp
UDsButton* Button = WidgetTree->ConstructWidget<UDsButton>(UDsButton::StaticClass());
Button->Variant = EDsButtonVariant::Primary;   // Secondary / Tertiary / Ghost / Danger
Button->Size = EDsControlSize::Large;          // 28 / 36 / 44 px tall
Button->Icon = TEXT("check");                  // optional leading icon, 120 names
Button->SetText(LOCTEXT("Save", "Save"));
Button->OnClicked.AddDynamic(this, &UMyScreen::HandleSave);
```

An empty `Text` with an `Icon` renders the square icon-button form; the `Danger` variant then gives the soft-red destructive icon button.

**Theming at runtime:**

```cpp
UDsThemeSubsystem* Themes = GetGameInstance()->GetSubsystem<UDsThemeSubsystem>();
Themes->SetActiveThemePreset(EDsThemePreset::Light);  // whole UI repaints
Themes->SetActiveTheme(MyBrandTheme);                 // or any UDsTheme asset
```

**Styling stock widgets** (Blueprint or C++) with the same look:

```cpp
const UDsTheme* Theme = UDsStyleLibrary::GetResolvedTheme(this);
MyStockButton->SetStyle(UDsStyleLibrary::MakeButtonStyle(Theme, EDsButtonVariant::Ghost));
```

## Theming

Every token lives in `UDsTheme`. The **class defaults are the dark palette**, which is why the plugin needs no assets: with nothing configured, widgets resolve the CDO and render the full dark design system.

To customize: **Content Browser → Miscellaneous → Data Asset → DsTheme**, edit tokens (the details panel has *Apply Dark Preset* / *Apply Light Preset* buttons to start from either built-in palette), then assign it in **Project Settings → Plugins → UMG Design System**. Editing a theme asset live-repaints every open UMG designer and PIE session.

Theme resolution order, per widget: game instance's `UDsThemeSubsystem` active theme → project default from settings → built-in dark CDO. Never null, never unstyled.

The two built-in palettes are Tailwind-derived ramps; the rarity colors are deliberately identical in both moods — rarity carries meaning, and meaning does not change with the lights.

Full token reference and cooking notes: [docs/THEMING.md](docs/THEMING.md).

## Icons

120 white-fill SVGs under `Resources/Icons/` — UI glyphs (arrows, chevrons, status, actions) plus a gaming pack (weapons, gear, fantasy, hardware, progression). They are **not imported as assets**: `DsIcon` builds a Slate vector brush from the file, and Slate rasterizes per size and DPI scale on demand. A 12px chevron and a 48px trophy come from the same file, both pixel-crisp.

```
DsIcon: Icon="sword"  Size=LG  Tone=RarityLegendary
```

Icon names get a dropdown in the details panel. Projects can register extra SVG directories in settings (a file with a built-in name shadows it). White fill is load-bearing: it multiplies cleanly with any theme tint. Packaging is automatic — the plugin stages the SVGs as loose files via `RuntimeDependencies`.

Details and licensing: [docs/ICONS.md](docs/ICONS.md).

## The gallery

`Ds.Gallery` (console) toggles a living style guide over the game: every widget in every variant, all 120 icons, the palette shelf, and composed patterns — item/detail cards, a confirm dialog, edge-striped toasts, an empty state, a live drag & drop demo, tabbed settings panels, horizontal and vertical game meters, a quantity stepper, pagination, avatars with status dots, skeleton loaders. Sections are fixed-width cards in a wrapping grid, foundations first (colors with the palette shelf and a live hex read-out of every token, typography), then controls, then patterns — the page reflows with the viewport. Built entirely in C++ (`UDsGalleryWidget`), so it doubles as a copy-paste reference for building screens in code.

Arguments compose: `light` opens on the light palette, any palette name (`Ds.Gallery tokyo`) opens on that shelf entry, `end` opens scrolled to the last section, and `shot` / `shotquit` save `Saved/Screenshots/.../DsGallery.png` after the gallery paints (that is how the images above are made).

## What makes this robust

Engineering notes — each of these cost real debugging time so you don't have to spend yours:

- **Tokens, not hex.** Widgets resolve `UDsTheme` at style time; re-theming is a broadcast (`FDsThemeEvents::OnThemeChanged`) every Ds widget subscribes to while its Slate widget is alive.
- **The CDO is the fallback theme.** The dark palette lives in the C++ class defaults, so "no assets, no config" is a fully working state, packaged builds included, and a missing (un-cooked) theme asset degrades to dark with one clear warning instead of a broken UI.
- **Pills are computed, not tokenized.** Slate's rounded-box brush takes exact corner radii, so a pill is `height / 2` at draw time — stylesheet systems need a stack of pill-radius workaround tokens for the same result; here they are unnecessary.
- **Per-state button ink rides the style.** `FButtonStyle`'s `NormalForeground` / `HoveredForeground` / `DisabledForeground` + `FSlateColor::UseForeground()` on the label and icon mean text and glyph colors track press/hover/disabled with zero bound attributes and zero per-frame work.
- **Press scale and knob slide are active-timer animations.** `SDsButton` (97% press scale) and `SDsToggle` (knob travel + track cross-fade) register an active timer only while animating — no Tick functions, no volatile widgets, zero cost at rest.
- **One custom Slate widget where the stock one can't.** `SCheckBox` cannot vary its background by check-state, and one brush can't compose "accent box + tick glyph", so switch, checkbox, and radio share `SDsToggle`, which paints layered rounded boxes plus the icon set's `check.svg`.
- **`MakeBox` does not apply your brush's tint.** Raw `OnPaint` code must multiply `Brush->GetTint(WidgetStyle)` into the element tint itself — engine widgets all do, and skipping it renders every fill white while outlines (a separate shader input) keep their colors. That exact miss shipped in this plugin's first cut as white-on-white toggles; the fix and the rule now live in `SDsToggle`.
- **A UE 5.8 lifetime bug, found and fenced.** `UEditableTextBox::SetWidgetStyle` points the live Slate widget at its **argument** (`&InStyle`, not `&WidgetStyle` — `EditableTextBox.cpp:397`). Pass a temporary — as any computed-style caller would — and the next Slate prepass reads a dead stack value; in our case that was a hard crash one frame after a runtime theme switch. `DsTextBox` keeps its style in a stable member so the dangling pointer can never dangle. If you restyle **stock** `UEditableTextBox`es dynamically, store your style somewhere that outlives the call.
- **The gallery command waits for the world to be ready.** `-ExecCmds` runs before the viewport and local player exist; `Ds.Gallery` retries until they do instead of silently doing nothing.

## Widgets reference

| Widget | Notes |
| --- | --- |
| `DsButton` | 5 variants, 3 sizes, leading icon, icon-only square form, press-scale |
| `DsText` | 6 roles, 9 tones, tracking on captions, wraps by default |
| `DsIcon` | 120+ names, 6 size presets, 12 tones |
| `DsCard` | Surface / elevated, hairline border, radius-lg, padding yours |
| `DsBadge` | Soft or solid, optional pill |
| `DsTabs` | Segmented strip or vertical side nav, wire to a WidgetSwitcher |
| `DsToggle` | 44x24 switch, animated knob |
| `DsCheckBox` | 20x20, vector tick |
| `DsRadio` | 20px ring + dot; GroupName auto-unchecks peers |
| `DsSlider` | 6px track, 18px thumb |
| `DsRangeSlider` | Dual thumb, accent span, normalized values |
| `DsProgressBar` | Pill track, accent fill, BarHeight for game meters, BarFillType for vertical |
| `DsTextBox` | 40px recessed well, focus lifts to surface |
| `DsTextArea` | Multiline well, 96px floor, counter via OnTextChanged |
| `DsSearchBox` | Leading magnifier, clear button while typing |
| `DsDropdown` | The well + chevron; elevated menu, soft-accent selected row |
| `DsScrollBox` | 8px pill scrollbar, no track or buttons, optional auto-hide |
| `DsDragChip` | Draggable pill; dims while its accent-border ghost is out |
| `DsDropZone` | Soft-accent wash under a hovering chip, OnItemDropped |
| `DsDivider` | 1px hairline, both orientations |
| `DsSpinner` | 3 sizes, accent |
| `DsGalleryWidget` | The living style guide |

Per-widget property reference: [docs/WIDGETS.md](docs/WIDGETS.md). Architecture and the theming pipeline: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Verification status

Compiled with zero warnings against UE **5.8.1** (source build) in two separate host projects, and smoke-tested headless: game boot, gallery construction (all widgets + 120-icon enumeration), on-screen rendering verified by screenshot in dark, light, and ported palettes, runtime theme switching exercised end-to-end (which is how the `SetWidgetStyle` engine bug above was caught). Packaging staging is wired (`RuntimeDependencies`, NonUFS) but a full packaged-build pass has not shipped a game yet — this system is young. Issues welcome.

## Using an AI coding assistant?

This repo ships an [`AGENTS.md`](AGENTS.md) and an [`llms.txt`](llms.txt) so Copilot, Cursor, Codex, and Claude Code use the `Ds` widgets and theme API correctly instead of hand-rolling styles.

## Credits & licence

MIT — see [LICENSE](LICENSE). The 120 SVG icons are released under the same MIT licence: use them, ship them, modify them freely.

Made by [Sinan Ata](https://github.com/sinanata). The design language and the icon set were born in **[Leap of Legends](https://leapoflegends.com)** — a cross-platform multiplayer game live on [Steam](https://store.steampowered.com/app/2269500/), the [App Store](https://apps.apple.com/us/app/leap-of-legends/id6761757484), and [Google Play](https://play.google.com/store/apps/details?id=com.exceptionly.leapoflegends). If this saved you time: star the repo, and shout out [@sinanata](https://x.com/sinanata).
