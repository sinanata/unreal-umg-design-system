# Unreal UMG Design System

[![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.8-black?logo=unrealengine&logoColor=white)](https://www.unrealengine.com)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
[![PRs welcome](https://img.shields.io/badge/PRs-welcome-brightgreen.svg)](CONTRIBUTING.md)

**The design language layer UMG doesn't ship with** — design tokens, 40+ themed
C++ widgets, 216 vector icons, live theming, focus and screen-reader support.
Zero content assets: clone it into `Plugins/`, and every colour, radius,
spacing, and font-size decision is already made and consistent.

It sits *under* CommonUI rather than against it. CommonUI solves input routing
and activatable stacks and gives you no design language; this is the opposite
shape, so the two compose — and if you don't use CommonUI, this is the whole
system.

> **Using Unity?** There is a Unity version of the same approach from the same author: [unity-ui-toolkit-design-system](https://github.com/sinanata/unity-ui-toolkit-design-system)

![The gallery in motion: live palette swapping, tabbed panels, drag & drop, range sliders, auto-hiding scrollbars - every frame is C++ widgets re-theming in place.](docs/screenshots/gallery-preview.gif)

| Dark (default) | Light |
| --- | --- |
| ![Gallery, dark theme](docs/screenshots/gallery-dark.png) | ![Gallery, light theme](docs/screenshots/gallery-light.png) |

Every screenshot is the same widget tree — the whole thing repaints through one
theme call, in **1.4 ms across 500 widgets** ([numbers](docs/PERFORMANCE.md)).

## Install

The repo **is** the plugin. Clone it into your project's `Plugins/` folder:

```powershell
cd YourProject
git clone https://github.com/sinanata/unreal-umg-design-system Plugins/UmgDesignSystem
```

Or as a submodule, to keep it updatable:

```bash
git submodule add https://github.com/sinanata/unreal-umg-design-system Plugins/UmgDesignSystem
```

Regenerate project files, build, launch. The plugin is `EnabledByDefault`, so
there is nothing to switch on.

**Requirements:** Unreal Engine **5.8**, and a project that can compile plugins
(any project with a `Source/` folder). No dependencies beyond engine modules.

## See it in 10 seconds

**Window → Design System** opens the gallery in an editor tab — every widget in
every variant, all 216 icons, the palette shelf, composed patterns. No Play, no
console.

During play, `Ds.Gallery` does the same over the viewport.

## Quick start

**In the designer:** drop widgets from the **Design System** palette category.
A login form is a `DsCard` containing two `DsTextBox`es, a `DsCheckBox` +
`DsText` row, and a `DsButton` — no styling work at all, and it already honours
dark, light, high contrast, and whatever density the player chose.

**From C++:**

```cpp
UDsButton* Button = WidgetTree->ConstructWidget<UDsButton>(UDsButton::StaticClass());
Button->Variant = EDsButtonVariant::Primary;   // Secondary / Tertiary / Ghost / Danger
Button->Size = EDsControlSize::Large;
Button->Icon = TEXT("check");                  // optional, 216 names
Button->SetText(LOCTEXT("Save", "Save"));
Button->OnClicked.AddDynamic(this, &UMyScreen::HandleSave);   // needs a UFUNCTION
Button->OnClickedNative.AddLambda([this] { HandleSave(); });  // needs nothing
```

Every event has that `...Native` mirror beside it, because a screen holding a
list of controls cannot tell which one fired without a `UFUNCTION` per row —
where a lambda simply captures the row.

**Themes and accessibility at runtime:**

```cpp
UDsThemeSubsystem* Themes = GetGameInstance()->GetSubsystem<UDsThemeSubsystem>();
Themes->SetActiveThemePreset(EDsThemePreset::Light);  // whole UI repaints
Themes->SetTextScale(1.3f);                           // so does this
Themes->SetColorVision(EDsColorVision::Deuteranopia);
```

**Overlays, without building a dialog system:**

```cpp
UDsOverlaySubsystem* Overlays = GetGameInstance()->GetSubsystem<UDsOverlaySubsystem>();
Overlays->ShowToast(EDsSeverity::Success, LOCTEXT("Saved", "Progress saved"), FText::GetEmpty());
Overlays->ShowConfirm(LOCTEXT("Leave", "Leave the match?"), Body, Yes, No,
                      EDsButtonVariant::Danger);
```

## What's in it

**Tokens.** One `UDsTheme` holds every colour ramp, surface tier, text style,
radius, spacing, component metric, and motion duration. Themes **inherit** — a
brand theme declares only what differs, and upstream changes flow through
instead of drifting. Three tiers (primitives → semantics → components) mean a
project extends the system rather than forking it.

**40+ widgets** under a "Design System" palette category: buttons, text, icons,
cards, badges, tabs, toggles, checkboxes, radios, sliders, range sliders,
progress bars, text boxes, text areas, search boxes, dropdowns, scroll boxes,
dividers, spinners, drag & drop — plus layout primitives (`DsStack`, `DsGrid`,
`DsSpacer`, `DsSurface`, `DsScreen`), overlays (`DsModal`, `DsToast`),
virtualized lists (`DsListView`, `DsTileView`), and the patterns every game
rebuilds by hand: avatars, skeletons, empty states, steppers, pagination,
accordions, breadcrumbs, setting rows, item slots, input prompts.

**216 MIT SVG icons** rasterized at runtime by Slate's vector cache — crisp at
any DPI, no textures to import, addressed by name with an editor dropdown.

**Focus and accessibility, on by default.** Every focusable control draws a
focus ring distinct from hover. Every widget labels itself for a screen reader.
All four shipped palettes clear WCAG AA — asserted in the test suite, not
assumed. Reduced motion, text scale, density, and colour-vision remapping are
single switches that reach every widget.
→ [docs/ACCESSIBILITY.md](docs/ACCESSIBILITY.md)

**A design-token pipeline.** Import and export
[W3C DTCG](https://tr.designtokens.org/format/) JSON, or emit CSS custom
properties, so a design tool and the game share one source of truth.

**A theme editor that checks your work.** The theme asset's details panel scores
every text-on-surface and ink-on-accent pair against WCAG, live, as you drag a
colour.

## Documentation

| | |
| --- | --- |
| [Widgets](docs/WIDGETS.md) | Every widget and property — generated from source |
| [Theming](docs/THEMING.md) | The token model, inheritance, density, the token pipeline |
| [Architecture](docs/ARCHITECTURE.md) | Modules, resolution, the restyle contract |
| [Accessibility](docs/ACCESSIBILITY.md) | What you get free, what you switch on, what stays yours |
| [Performance](docs/PERFORMANCE.md) | Measured numbers, and how to reproduce them |
| [Icons](docs/ICONS.md) | The set, naming, adding your own |
| [Localization](docs/LOCALIZATION.md) | Text expansion, RTL, CJK fonts |
| [Engineering notes](docs/NOTES.md) | The bugs that shaped the design |
| [Migrating from 0.1](docs/MIGRATION.md) | Every break in 0.1.1, and why |
| [Roadmap](ROADMAP.md) | What is planned, and what was deliberately not built |

## Verification status

Compiled with zero warnings against UE **5.8.1** (source build). **26 automation
tests** run headless over the theme resolve chain, inheritance, WCAG contrast on
every shipped preset, the style cache, the design-token round trip, and a
reflection-driven sweep that constructs, restyles, theme-swaps, and tears down
every widget in the plugin. `Tools/lint_ds.py` enforces the system's own rules on
its own source.

Rendering is verified by screenshot in dark, light, and the ported palettes;
runtime theme switching is exercised end to end. **A full packaged-build pass has
not shipped a game yet** — staging is wired and the icon path is
platform-agnostic, but that bar has not been cleared. Issues welcome.

## Using an AI coding assistant?

This repo ships [`AGENTS.md`](AGENTS.md) and [`llms.txt`](llms.txt) so Copilot,
Cursor, Codex, and Claude Code use the `Ds` widgets and the theme API correctly
instead of hand-rolling styles.

## Credits & licence

MIT — see [LICENSE](LICENSE). The 216 SVG icons are MIT too: use them, ship them,
modify them freely.

Made by [Sinan Ata](https://github.com/sinanata). The design language and the
icon set were born in **[Leap of Legends](https://leapoflegends.com)** — a
cross-platform multiplayer game live on
[Steam](https://store.steampowered.com/app/2269500/),
the [App Store](https://apps.apple.com/us/app/leap-of-legends/id6761757484), and
[Google Play](https://play.google.com/store/apps/details?id=com.exceptionly.leapoflegends).
If this saved you time: star the repo, and shout out
[@sinanata](https://x.com/sinanata).
