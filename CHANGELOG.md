# Changelog

All notable changes to this project will be documented in this file.
Format: [Keep a Changelog](https://keepachangelog.com/en/1.1.0/); versioning: [SemVer](https://semver.org/).

## [0.1.0] – 2026-08-13

Initial release, built and verified against Unreal Engine 5.8.1.

### Added

- **Theme core**: `UDsTheme` token asset (accent ramps, surface tiers, text colors, rarity, 6-role type ramp, radii, spacing, borders, motion) with the dark palette as class defaults and dark/light presets as one-click details-panel actions; `UDsThemeSubsystem` for runtime theme swapping with a global change broadcast; `UDsSettings` (Project Settings → Plugins → UMG Design System) for the project default theme and extra icon directories.
- **Widgets** (UMG palette category "Design System"): `DsButton` (5 variants × 3 sizes, leading icon, icon-only forms, press-scale micro-interaction on every input path, native click delegate), `DsText`, `DsIcon`, `DsCard`, `DsBadge`, `DsTabs` (segmented strip or vertical side nav with optional icons, pairs with a WidgetSwitcher for tabbed panels), `DsToggle` (animated switch), `DsCheckBox` (vector tick), `DsRadio` (ring + dot, `GroupName` auto-unchecks peers across the widget tree), `DsSlider`, `DsRangeSlider` (dual-thumb, accent span, normalized values), `DsProgressBar` (`BarHeight` for game meters, `BarFillType` for vertical bars), `DsTextBox`, `DsTextArea` (multiline well with a 96px floor), `DsSearchBox` (always-visible magnifier, trailing clear button while typing), `DsDropdown` (input-well closed state, elevated menu with soft-accent selection), `DsScrollBox` (8px pill scrollbar with no track or buttons, optional auto-hide fade), `DsDivider`, `DsSpinner`, and a drag & drop pair — `DsDragChip` (draggable pill that dims behind its accent-border ghost) + `DsDropZone` (soft-accent wash on hover, `OnItemDropped` event; item handling stays with the consumer, custom Slate targets can check `FDsDragDropOp`).
- **Icons**: the 120-icon MIT SVG set, rasterized at runtime by Slate's vector cache (crisp at any DPI), name-addressed with editor dropdowns, project-extendable and shadowable via settings, staged automatically for packaged builds.
- **Gallery**: `UDsGalleryWidget`, a fully C++-built living style guide organized as a wrapping grid of fixed-width section cards (foundations, then controls, then patterns), covering every widget plus composed patterns (item/detail cards, confirm dialog, edge-striped toasts, empty state, game meters, stepper, pagination, avatars with status dots, skeleton loaders), a palette shelf — dark, light, and twelve ported Codigrate IDE palettes — and a live token read-out whose hex values track the active theme. The `Ds.Gallery` console command opens it with composable arguments (`light`, a palette name like `tokyo`, `end`, `shot`, `shotquit`) and waits for the viewport/local player on startup.
- **Blueprint API**: `UDsStyleLibrary` style builders and theme access; `UDsIconLibrary` icon queries and brushes.
- **Docs**: README, AGENTS.md + llms.txt for AI assistants, THEMING / ICONS / WIDGETS / ARCHITECTURE.

### Fixed (workaround for an engine issue)

- `DsTextBox` stores its computed style in stable member storage because UE 5.8's `UEditableTextBox::SetWidgetStyle` points the live Slate widget at the function **argument** (`&InStyle`) instead of the copied member — with a temporary style that dangles and crashes the next Slate prepass (reproduced via runtime theme switching, `Ds.Gallery shotquit light`).
- `SDsToggle` multiplies each brush's `GetTint` into the `MakeBox` element tint — Slate does not apply a brush's `TintColor` on its own in raw paint code, which rendered the first cut's toggle/checkbox fills white while only the outlines carried color. The knob also gained a faint dark ring so it stays visible on the light theme's near-white off-track.
