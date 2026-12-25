# Changelog

All notable changes to this project will be documented in this file.
Format: [Keep a Changelog](https://keepachangelog.com/en/1.1.0/); versioning: [SemVer](https://semver.org/).

## [0.1.3] - 2026-12-25

### Added

- **Type that is set, not only sized.** `FDsTypeRole` gains `bAllCaps`, `Slant` and
  `ShadowOffset` (over the new `TextShadow` colour): capitals, a forward lean and a
  hard block behind the letters, role by role. `UDsText::bAsWritten` keeps the case
  of words that are somebody's own.
- **`UDsTheme::Label` - how controls are labelled.** Buttons, tabs, badges, chips,
  steppers and toasts read one role instead of asking for bold: weight, case, lean,
  tracking, and a size that is a percentage of each control's own.
- **Plates that lean.** `Metrics.PlateSlant` leans the box behind a button, an active
  tab and a badge (`SDsPlate`), and its focus ring; `Metrics.PillRoundness` says how
  round a pill is, from a pill to a square end.
- **`EDsControlSize::XLarge`** - 64 px with an H1 label, for a title screen.
- **`bed`, `table`, `drawers` - furniture by kind.** For the aisles of a shop, the
  tabs of a storage screen or the shelf of a room planner. The bed and the table top
  are solid, the chest of drawers is an outline like `safe`, and each is told apart
  from `seat`, `safe` and `window` at 16 px.
- **`blood` - bleeding.** A drop and a second one falling: what a body loses, apart from
  `droplet`, which is water. Solid, and fills as a meter like `heart`.
- **`UDsIconMeter` - an icon that fills.** The glyph is drawn whole and dim, and
  again in its accent, clipped to how full it is: a heart that drains, a magazine
  that empties. The level eases to its target, what was just lost lingers for a
  beat in a paler tone, and under `LowThreshold` the glyph takes the danger tone
  and beats. `GlyphStart` / `GlyphEnd` say where the artwork sits in its box, so
  "half" is half of the heart rather than half of the square round it.
- **`UDsRing` - time as a picture.** A ring that closes clockwise round an icon:
  a hold, a cooldown, a countdown. `bCounterClockwise` drains it instead;
  `bIndeterminate` turns it when the length of the wait is not known.
- **`UDsPips` - a count as a shape.** A row of one glyph lit from the left. The
  value may be fractional and the pip it lands in is part filled, so the row can
  run down like a timer. Lit pips can carry a motion; unlit ones never move.
- **`UDsWorldMarkerLayer` - widgets that stay on things in the world.** Add any
  widget as a marker, give it a world location, and the layer projects it through
  the owning player's camera every frame and follows it with a critically damped
  step. Off screen a marker is hidden or held at the edge with its bearing
  reported, which is the difference between a prompt and a guide.
- **`UDsGlass` - a surface made of glass.** What is behind it shows through,
  blurred, under a wash of its tier's colour - and it is lit: the sky on its upper
  part, the shade at its foot and a line of light along its top, where a border
  would have been (`SDsGlassPane`, four quads a pane). No outline by default. A
  `UDsSurface` in every other respect, so a panel becomes glass by changing its
  class. `bBlurBackground` off is the same lit pane without the pass, for a slot,
  a chip or a row of them. Where the background cannot be blurred a pane takes a
  little more of its colour (`GlassFallbackOpacity`) and stays see-through: it
  never becomes an opaque card. `GlassGloss` is how strong the light is.
- **`UDsInputPrompt::KeyboardIcon`** draws a mouse button or a letterless key
  instead of spelling it (`mouse_left`, `key_shift`).
- **`EDsIconMotion`** - Pulse, Blink, Spin, Swing, Bob, Shake - so a state can be
  read from how an icon moves. Every one of them stops under reduced motion.
- **Eighty-seven icons** for what a game says without words: using the world,
  locks and the law, the body, vehicles, weapons and kit, places and work, keys
  and mouse buttons. `ear` (something was heard), `siren_off` (a chase called off:
  the dome hollow, the slash across it -- a slash over a solid glyph is lost in it)
  and `home_occupied` (somebody is at home) are the last three of them. With `blood`
  and the furniture above, the set is 216.
- `DsMotion` (public): the fill rectangle, the damped follow and the edge clamp as
  pure functions, with tests that state them as numbers.
- `FDsMetrics` gained the meter, ring, pip and glass tokens.

### Fixed

- **A theme set while the game was loading kept the engine's font.** The font family
  is loaded the first time a widget asks for it, also while other assets stream in;
  only a theme that is itself being loaded waits.
- `UDsDropdown` sets its value and its rows in the theme's own body-1 - face, case and
  lean - and follows a theme swap; they were the default theme's.
- **`UDsTabs` cut its longest label.** An even split of a strip that is only as wide as
  its labels leaves the longest one short. A label that does not fit its share now
  takes the width it needs and the others share the rest; where every label fits, the
  tabs are as even as they were.
- **A box's outline fades with its widget.** Slate draws a rounded box's outline
  at the outline colour's own alpha whatever the widget's render opacity or tint
  is, so a key chip, a field or a filled button faded out with its panel kept a
  full-strength border round nothing until the panel was collapsed.
  `FDsStyles::MakeRoundedBrush` now sets the engine's one switch for it
  (`bUseBrushTransparency`) wherever that is exact - an opaque fill with an
  opaque outline (`FDsStyles::OutlineFadesWithWidget`). A hairline over a clear
  or tinted fill, and a tinted hairline, are unchanged: collapse those when they
  are gone, or draw the frame yourself.

### Changed

- **Every icon was redrawn to one hand**: a 24-unit box, 2-unit lines with round
  caps and joins, solids for things with mass and outlines for frames and signs.
  Every name the set had is still there, and each still means what it meant, with
  two pictures changed because they said what another icon already said: `speak`
  is a speech bubble (it was `sound`'s loudspeaker again) and `fire` is a fire on
  its logs (it was `flame` again). See [docs/ICONS.md](docs/ICONS.md).
- `Tools/validate_svg.py` also holds the 24-unit box and the stroke weights.

## [0.1.2] - 2026-08-19

### Added

- **A `ticket` icon**, bringing the set to 125. Stroke-drawn, with the notched
  waist and perforation a ticket is recognised by — there was no glyph for
  admission at all, and the nearest neighbours (`key`, `cards`) both say
  something else.
- **The gallery's palette shelf is public API.** `Widgets/DsGalleryPalettes.h`
  moved out of `Private`, gained `UMGDESIGNSYSTEM_API` on `Get` and
  `ApplyToTheme`, and picked up `Find(Name)` so a game names a palette rather
  than indexing a list that is sorted alphabetically and will grow. The header's
  own claim was that re-theming is one call; a claim only the in-plugin gallery
  could make was a demo rather than an API. The core still reads none of them and
  the built-in presets are still the defaults.
- **`UDsStepper::ValuePrefix` / `ValueSuffix`**, drawn inside the well either
  side of the number — `$`, `%`, `kg`. A unit rendered as a separate label
  beside the control stops belonging to the value the first time somebody
  rearranges the row, and a bare number on a control that spends money reads as
  a quantity. Both ride into the screen-reader announcement too.

## [0.1.1] – 2026-08-16

Built and verified against Unreal Engine 5.8.1.

The release that spends the API-break budget, deliberately and in one go, so the
token layer can settle. Most projects will not notice: the breaks are in the
style layer, which only custom widgets and hand-styled stock widgets touch. See
[docs/MIGRATION.md](docs/MIGRATION.md) for every one of them.

### Added

**Flexibility**

- **Component metrics are tokens.** `FDsMetrics` on `UDsTheme` holds control
  heights, icon sizes, input heights, toggle and radio geometry, tab and nav
  heights, scrollbar thickness, focus-ring width and offset, minimum touch
  target, and overlay widths. `FDsStyles` no longer contains a single numeric
  literal, which is enforced by `Tools/lint_ds.py`.
- **Theme inheritance.** A theme may declare a `Parent` and override only what
  differs; everything else is materialized from the chain, so upstream palette
  changes flow through instead of leaving a copy to drift. Cycles are
  depth-capped rather than fatal.
- **Three token tiers** — primitives, semantics, components — plus
  `ExtraColors` / `ExtraMetrics` extension maps and `GetColorToken` /
  `GetMetricToken`, so a project adds tokens without touching plugin source.
- **Density and scale.** `EDsDensity` (Compact / Comfortable / Spacious), a
  `ScaleMultiplier`, and `bEnforceMinTouchTarget` scale control heights,
  spacing, and icon sizes together.
- **Open variant registries.** `UDsTheme::ButtonVariants` and `BadgeVariants`
  are name-addressed; a sixth variant needs no enum edit and no fork. Register
  with `UDsStyleLibrary::RegisterButtonVariant`, use via
  `UDsButton::CustomVariant`.
- **W3C design-token pipeline** (`FDsTokenIO`): import and export
  [DTCG](https://tr.designtokens.org/format/) JSON, or emit CSS custom
  properties. Console commands `Ds.Tokens.Export` / `Ds.Tokens.Import`, and
  buttons on the theme asset. Import is additive by key.
- **A C++ mirror on every event.** Six of the twenty-one events a Ds widget owns
  carried a native delegate beside the dynamic one; all twenty-one do now, each
  named after its event - `OnClicked` and `OnClickedNative`. A dynamic delegate
  binds a `UFUNCTION` and nothing else, which is fine for one control on a screen
  and awkward for a list of them: telling which row fired means a member per row
  or a lookup by widget pointer, where a lambda simply captures it. The new
  `native-mirror` lint rule fails a missing mirror *and* a mirror that fires from
  fewer places than the event it shadows - a radio unchecked by its own group is
  such a place, and a listener that missed it would see two options come on and
  none go off. Widgets whose event comes from the stock widget underneath
  (`DsSlider`, `DsDropdown`) have neither.
- **Per-local-player themes** (`UDsPlayerThemeSubsystem`), resolved ahead of the
  game instance — split-screen with different palettes or accessibility.
- **Accessibility as theme switches**: reduced motion, text scale, two
  high-contrast presets, and colour-vision remapping (Okabe–Ito) that keeps the
  five accents separable under the common dichromacies.
- `UDsTheme` is now a `UPrimaryDataAsset`, so the Asset Manager can cook a theme
  referenced only from project settings.

**Performance**

- **`FDsStyleCache`** — shared, revision-keyed styles. 500 buttons build 5 style
  objects between them instead of 500, and the shared reference doubles as the
  stable storage Slate's pointer-retaining setters require. Measured numbers in
  [docs/PERFORMANCE.md](docs/PERFORMANCE.md).
- **`FDsThemeBinding`** — the theme half of the widget lifecycle in one member.
  Owns the subscription and caches the resolved theme against a revision
  counter, so a no-op `SynchronizeProperties` costs an integer comparison
  instead of a walk through `GEngine → World → GameInstance → Subsystem`.
- **Coalesced restyles** (`FDsThemeEvents::RequestBroadcast`): many token writes
  in one frame produce one restyle at the end of it.
- The theme font resolves once per theme change rather than once per text widget
  per restyle.
- **`Ds.Bench [count]`** — times construction and restyle and reports
  style-cache hits, misses, and live entries.

**New widgets**

- **Layout primitives**: `DsStack` (orientation + gap token), `DsGrid`
  (wrapping, gutter token), `DsSpacer`, `DsSurface` (tier / radius / inset),
  `DsScreen`.
- **Overlays**: `DsModal` (scrim that swallows input, Escape cancels, Enter
  confirms, focus lands on the affirmative action), `DsToast` (severity carried
  as stripe, icon, and wording), and `UDsOverlaySubsystem` to host and time them.
- **Virtualized lists**: `DsListView`, `DsTileView`, and `DsListRow` — the entry
  base that handles the frame, selection, hover, and focus so a row author only
  builds contents.
- **Patterns promoted from the gallery**: `DsAvatar`, `DsSkeleton`,
  `DsEmptyState`, `DsStepper`, `DsPagination`, `DsAccordion`, `DsBreadcrumb`,
  `DsSettingRow`, `DsItemSlot`.
- **`DsInputPrompt`** plus `FDsInputDevice`, a Slate input pre-processor that
  tracks what the player last actually pressed — not whether a pad is attached —
  and broadcasts only when the answer changes.

**Focus and accessibility**

- A **focus ring on every focusable widget**, drawn from its own `FocusRing`
  token so it stays visible against every surface and every accent fill. Hover
  and focus are now distinct states; `SDsToggle` previously collapsed both into
  one visual, which left gamepad users unable to see where they were.
- **Screen-reader labels on every widget** via `DsAccessibility`, using the
  `SWidget` runtime path (`UWidget`'s accessibility properties are editor-only
  and feed a private object a plugin cannot reach).
- `UDsTheme::ContrastRatio` and `UDsStyleLibrary::PassesContrastAA`.

**Editor**

- **Window → Design System** — the gallery in a dock tab, no PIE required.
- A **theme details panel** with a live WCAG contrast report over every pair the
  palette actually renders, an inheritance summary, ramp generation from base
  colours, and token import/export.

**Engineering**

- Split into three modules: `UmgDesignSystem` (runtime),
  `UmgDesignSystemEditor`, and the optional `UmgDesignSystemCommonUI`, which
  compiles to nothing when CommonUI is absent and never becomes a dependency.
- **26 headless automation tests** covering the resolve chain, inheritance,
  presets, density, reduced motion, WCAG contrast on every shipped preset,
  colour vision, the accessibility layer, font fallback, token extensions, the
  style cache, the icon registry, the design-token round trip, and a
  reflection-driven sweep that constructs, restyles, theme-swaps, and tears down
  every widget in the plugin.
- **`Tools/lint_ds.py`** enforces the system's own rules on its own source;
  `Tools/validate_svg.py` checks the icon set; `Tools/gen_widget_docs.py`
  generates `docs/WIDGETS.md` and `--check` fails if it drifts;
  `Tools/compare_screenshots.py` gives the gallery a golden-image regression.
- `"EngineVersion": "5.8.0"` in the descriptor, which was previously absent — so
  nothing could warn about a mismatch.
- New docs: `ACCESSIBILITY.md`, `PERFORMANCE.md`, `LOCALIZATION.md`,
  `MIGRATION.md`, `NOTES.md`, and `ROADMAP.md`.
- Four new icons: `minus`, for `DsStepper`; and `fist`, `dodge`, and `fallen`,
  for combat scoreboards. The set could already count a blow dealt (`sword`,
  `axe`) and a blow blocked (`shield`), but had nothing for one thrown
  bare-handed, one slipped, or one that put somebody on the floor.

### Changed

- `FDsStyles` geometry functions take the theme: `GetButtonHeight(Theme, Size)`,
  `GetIconSize(Theme, Size)`, `GetTextBoxHeight(Theme)`,
  `GetTextAreaMinHeight(Theme)`. Sizes are tokens now, so they need to know
  which theme.
- `UDsProgressBar::BarHeight` and `UDsDivider::Thickness` default to `0`,
  meaning "take the theme's value".
- `UDsTabs` builds its tabs from `SDsButton` rather than `SButton`, so a tab
  strip — often the first thing a gamepad lands on — gets a focus ring.
- The switch knob's fill and ring are tokens (`KnobFill`, `KnobRing`) rather
  than literals in the style layer.
- README trimmed to a scan; the engineering notes moved to `docs/NOTES.md`,
  where they read as depth rather than length.

### Fixed

- **A gamepad did nothing until you clicked with a mouse.** A UMG widget added
  to the viewport does not take focus - the viewport keeps it and `SViewport`
  swallows navigation as game input - so every control on the screen sat there
  inert. `Ds.Gallery` now hands focus to the first control on open, through the
  input mode: setting focus directly is not enough, because `SetInputMode`
  applies its own focus later in the frame and takes it straight back. The new
  `DsFocus` header does this for any screen.
- **Directional navigation could not reach past the fold.** Slate searches the
  hit-test grid, the grid only holds what was painted, and a scroll box culls
  everything past its edges - so pressing down at the last control on screen
  found nothing, and the box could not scroll to reveal more because focus
  could not move. `SDsScrollBox` now answers up and down over its own content:
  nearest by geometry while it can see where it is, tree order across the fold,
  scrolling each destination into view. Sections with nothing focusable in them
  contribute no candidates and are skipped without ending the chain. Measured
  on the gallery: down walks from the header to the last section and up walks
  back, with no dead ends.
- **A focusable scroll region trapped navigation.** With focus on the box
  itself, Slate looked for something below a rect covering the whole page. The
  region now steps into its content, and `FocusMode` (default `Auto`) makes it
  a stop only when nothing inside it can take focus - the rule that gets a wall
  of text scrolled by a stick without adding a stop that shows nothing.
- **The range slider's second thumb was unreachable with a gamepad.** Tab
  reached it; a controller has no Tab, and giving up/down to the slider would
  cost the only way out of the row. **Accept** now swaps the active thumb where
  it stands, on every device.
- **Drag and drop was mouse-only.** A controller cannot drag, so `FDsDragCarry`
  adds the accessible equivalent: Accept lifts a chip, any direction moves
  between drop zones - which join the navigation chain only while something is
  in hand, because the chips live *inside* the zones and no directional search
  will land on its own parent - and Accept puts it down. Back cancels. The same
  `OnItemDropped` fires, so a project that handled a mouse drop already handles
  this.
- **Two focus rings, on different curves.** Slate paints a focus rectangle of
  its own from `SWidget::Paint` on every focusable widget - `FAppStyle`'s
  `"FocusRectangle"`, the editor's blue at the editor's corner radius - and it
  landed *inside* the Ds ring on a curve that did not match, which is the
  stepped, notched corners a focused button showed. Every Ds control now answers
  `OnQueryShowFocus` with `false`; stock-Slate controls get the same by sitting
  inside an `SDsFocusRing`, which draws no ring of its own when `RingWidth` is 0.
  The dropdown gained a real ring in the process - its closed field had no
  focused state at all.
- **The focus ring sat flush against the control.** `Offset` reads as the gap
  between the control and the ring, the way `outline-offset` does and the way
  `SDsRangeSlider::ComputeDesiredSize` already reserved room for, but the ring
  box grew by the offset alone - so the stroke consumed the gap and the corner
  arcs fought the control's own. It now grows by gap + stroke and stays
  concentric.
- **The focus chain looked like it stopped at the last visible control.**
  Slate's `ScrollWhenFocusChanges` defaults to `NoScroll`, so tabbing past the
  bottom of a page moved focus onward while the page stayed put - reported as
  the chain breaking at the gallery's text area, which is simply the last
  control above the fold. `UDsScrollBox` now scrolls the focused widget into
  view, with a space-4 margin, animated unless the theme asks for reduced motion.
- **Scroll regions could not be reached without a mouse.** `SScrollBox` is never
  focusable unless something calls `SetIsFocusable`, so a scroll area whose
  content held nothing focusable - a wall of text, a log - was unreachable by
  keyboard or gamepad. `UDsScrollBox` is focusable by default (`bIsFocusable`)
  and wears a focus ring while the region itself holds focus.
- **The range slider always focused its upper thumb.** It now starts on the
  lower one, and tab moves lower -> upper -> out, because a range is two sliders
  wearing one track. The nudge moved from `OnKeyDown` to `OnNavigation`, which
  is where `SSlider` does it and what makes a gamepad's d-pad and stick work as
  well as the arrow keys; navigation is consumed only when the value actually
  moves, so a thumb parked at its limit lets the user navigate out.
- **The focus ring painted a solid block over the control it marked.** The tint
  handed to `FSlateDrawElement::MakeBox` *is* a rounded box's fill — the outline
  is a separate shader input taken from the brush — and `DsFocusRing::Paint`
  passed the ring colour as that tint. Every focused toggle, checkbox, radio,
  slider, range slider, tab, and button wore an opaque focus-coloured rectangle
  instead of a ring around it. The fill is now transparent (Slate only culls a
  transparent tint when the outline is transparent too) and the widget style's
  opacity is folded into the outline, so a fading control fades its ring.
- **A theme's colours never reached buttons or badges.** `ButtonVariants` and
  `BadgeVariants` are derived from the accent, surface, and text tokens, but
  nothing re-derived them after a token write: `RefreshDerived` only ran when a
  registry was *empty*. A palette swap therefore repainted every card, label,
  and input while every button kept the colours of the preset it started from —
  visible on the gallery's palette shelf, on a details-panel edit, on
  `Ds.Tokens.Import` (whose comment already claimed the re-seed), and on a child
  theme that overrides an accent. `RefreshDerived` now re-derives both
  registries, overwriting the built-in entries in place and leaving both a
  project's own variant names and a registry the theme (or an ancestor) authors
  untouched.
- **Accent-filled controls could land on an unreadable ink.** Which of
  `TextOnAccent` / `TextPrimary` reads on a saturated fill is a property of the
  palette; the built-ins are hand-paired and all clear 3:1, but an imported
  palette makes no such promise — one of the gallery's own showcase palettes put
  a 1.6:1 label on its secondary button. The seeded variants now fall back to
  the other ink token when the preferred one fails the WCAG floor for UI text.
  A no-op on all four built-in presets, which is asserted by a test.
- **A toggle's cross-fade popped its outline in at full strength.** The element
  tint never reaches a rounded box's outline, so the accent-coloured edge of a
  switch track or checkbox arrived on the first frame of an animation that was
  still fading the fill in. `DsSlateDraw::DrawBrush` now fades the outline with
  it.
- **Dropdown text was unreadable on light palettes.** `UComboBoxString` fixes
  its `ForegroundColor` at construction and `UseForeground()` therefore
  inherited the viewport's default mid-grey — which happens to read on dark and
  fails WCAG badly on white. `DsDropdown` now wraps the combo in a
  foreground-propagating border it updates on every restyle.
- **`DsSearchBox` wrote through a dangling slot pointer.** Exposed
  `SHorizontalBox::FSlot*` members survived `ReleaseSlateResources`, so the next
  `SynchronizeProperties` wrote into a destroyed panel — a fatal *"The FChildren
  is destroyed"*. Found by the new `ConstructAll` test on its first run; the
  lint rule that prevents a repeat came from the same afternoon.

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
