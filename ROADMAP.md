# Roadmap

What is planned, in what order, and why. Every workstream has an ID you can
reference in an issue or a pull request.

The plan is organised around four pillars — **flexibility**, **performance**,
**scalability**, **usability** — plus the engineering decisions that shape all
four. Items marked ✅ shipped in 0.1.1.

## The strategic position

**The tokens-and-components layer beneath CommonUI, not against it.**

CommonUI solves input routing, activatable widget stacks, and platform input.
It gives you no palette, no type ramp, and no component language. This system is
the opposite shape, so the two compose — and a studio already committed to
CommonUI should not have to choose. For a project that does not want CommonUI,
this stays the whole system.

Three audiences follow from that, in order of how cheaply they are won: solo and
small-team C++ developers who want a UI that looks finished on day one; studios
who will fork the token layer and keep the widgets; and AI-assisted developers,
where [`AGENTS.md`](AGENTS.md) and [`llms.txt`](llms.txt) are an unusual head
start.

## Decisions

| # | Decision | Where it landed |
| --- | --- | --- |
| D1 | **Engine base** | `main` targets **UE 5.8** and the descriptor says so (`"EngineVersion": "5.8.0"`). A `release/5.8` branch is cut when the base moves. No back-compat guards for older versions — they cost more than they earn at this size. |
| D2 | **API-break budget** | Spent, deliberately, in 0.1.1. Component metrics moved into tokens, styles moved behind a shared cache, the module split in three. [The migration guide](docs/MIGRATION.md) covers every break. After this release the token layer settles. |
| D3 | **CommonUI** | An optional third module that compiles to nothing when CommonUI is absent. Never a dependency. |
| D4 | **Asset-free core** | Kept. "Clone into `Plugins/` and it works" is the best differentiator the project has; demo content would spend it. Samples belong in a sibling repository. |
| D5 | **Distribution** | GitHub is the source of truth; Fab is a funnel, never a dependency. |

## Flexibility — bend without forking

| ID | Workstream | Status |
| --- | --- | --- |
| F1 | Component metrics as tokens (`FDsMetrics`): control heights, icon sizes, toggle geometry, focus ring. No numeric literals left in `FDsStyles`, enforced by lint. | ✅ |
| F2 | Theme inheritance: a `Parent` plus per-token overrides, so a brand theme declares only what differs and upstream changes still flow through. | ✅ |
| F3 | Three token tiers — primitives, semantics, components — plus `ExtraColors` / `ExtraMetrics` extension maps read through `GetColorToken` / `GetMetricToken`. | ✅ |
| F4 | Density (`Compact` / `Comfortable` / `Spacious`) and a scale multiplier across heights, spacing, and icons. | ✅ |
| F5 | Open variant registry: `UDsTheme::ButtonVariants` and `BadgeVariants` are name-addressed, so a sixth variant needs no enum edit. | ✅ |
| F6 | W3C DTCG design-token import and export, plus CSS custom properties. `Ds.Tokens.Import` / `Ds.Tokens.Export`, and buttons in the theme editor. | ✅ |
| F7 | Per-local-player themes (`UDsPlayerThemeSubsystem`), resolved ahead of the game instance — split-screen with different palettes. | ✅ |
| F8 | Reduced motion, high-contrast presets, and colour-vision remapping as theme-level switches. | ✅ |
| F9 | `UDsTheme` is a `UPrimaryDataAsset`, so the Asset Manager can cook it without the soft-reference foot-gun. | ✅ |

## Performance — pay for style once

| ID | Workstream | Status |
| --- | --- | --- |
| P1 | `FDsStyleCache`: shared, revision-keyed styles. 500 buttons build 5 styles between them instead of 500. Numbers in [docs/PERFORMANCE.md](docs/PERFORMANCE.md). | ✅ |
| P2 | Revision counter plus a cached resolve in `FDsThemeBinding`, so a restyle no longer walks `GEngine → World → GameInstance → Subsystem` per widget. | ✅ |
| P3 | The theme font resolves once per theme change rather than once per text widget per restyle. | ✅ |
| P4 | Coalesced broadcast: many token writes in a frame produce one restyle. | ✅ |
| P5 | Invalidation audit — correct invalidation reasons, no volatile widgets, active timers only while animating. | ✅ |
| P6 | Virtualized `UDsListView` / `UDsTileView` with a themed `UDsListRow`. | ✅ |
| P7 | `Ds.Bench` and published numbers, so the performance claims are falsifiable. | ✅ |
| P8 | Draw-element discipline: layer counts audited, icon brushes share the vector cache. | ✅ |

## Scalability — machinery that survives contributors

| ID | Workstream | Status |
| --- | --- | --- |
| S1 | Three modules: `UmgDesignSystem` (runtime), `UmgDesignSystemEditor`, `UmgDesignSystemCommonUI` (optional). | ✅ |
| S2 | Tier-1 CI with no engine required: convention lint, SVG validation, generated-doc check, formatting on changed hunks, hygiene gates. | ✅ |
| S3 | Tier-2 CI: build and automation suite against UE 5.8. Workflow is written and skips cleanly until a runner is configured — see below. | ⚠️ needs a runner |
| S4 | 20 headless automation tests over the resolve chain, inheritance, contrast, the style cache, the token pipeline, and a reflection-driven sweep of every widget. | ✅ |
| S5 | Golden-image regression via `Tools/compare_screenshots.py`, wired to `Ds.Gallery shotquit`. | ✅ |
| S6 | Release engineering: tag → GitHub Release, notes read from the changelog, descriptor version checked against the tag. | ✅ |
| S7 | Contribution scaffolding: this file, issue and PR templates, code of conduct, security policy. | ✅ |
| S8 | `docs/WIDGETS.md` generated from the headers, with CI failing if it drifts. | ✅ |

## Usability — shorten the distance to a finished screen

| ID | Workstream | Status |
| --- | --- | --- |
| U1 | **Window → Design System**: the gallery in an editor tab, no PIE required. | ✅ |
| U2 | Theme editor: live WCAG contrast report over every pair the palette actually renders, inheritance summary, ramp generation, token import/export. | ✅ |
| U3 | Layout primitives carrying tokens: `DsStack`, `DsGrid`, `DsSpacer`, `DsSurface`, `DsScreen`. | ✅ |
| U4 | Patterns promoted from the gallery to shipping widgets: modal, toast (+ `UDsOverlaySubsystem`), avatar, skeleton, empty state, stepper, pagination, accordion, breadcrumb, setting row, item slot. | ✅ |
| U5 | A focus system: focus-ring tokens and a visible ring on every focusable widget, distinct from hover. | ✅ |
| U6 | `DsInputPrompt` and an input-device tracker, so prompts follow what the player last pressed. | ✅ |
| U7 | Accessibility: screen-reader labels on every widget, reduced motion, text scale, minimum touch targets. | ✅ |
| U8 | Blueprint parity: a setter for every property, and `UDsStyleLibrary` covering every builder and token accessor. | ✅ |
| U9 | Localization guidance and a text-expansion audit. | ✅ |
| U10 | Onboarding: a README that scans, engineering notes moved to `docs/NOTES.md`. | ✅ |

## Deliberately not built

Saying no is part of a design system. These were considered and declined, with
the reason, so the question does not have to be re-opened:

- **`DsNumericInput`** — `DsStepper` covers bounded integers and `DsTextBox`
  covers free numeric entry. A third control would overlap both.
- **`DsSegmentedControl`** — this is `DsTabs` in its horizontal form. Shipping
  the same widget under two names makes the system look larger and feel smaller.
- **`DsTooltip`** — UMG already routes tooltips through
  `SetToolTipWidget`; a `DsCard` with `DsText` inside is the tooltip. A wrapper
  would add a name, not a capability.
- **`DsTable`** — `DsListView` with a `DsStack` row is a table, and a real table
  widget means column sizing, sorting, and header state that no game screen in
  the reference set actually needed.
- **`DsKeybindRow`** — a `DsSettingRow` with a `DsInputPrompt` as its control.
  The rebinding logic belongs to the project's input system, not here.

## Next

Nothing in this list blocks 0.1.1; these are what the release after it is for.

- **S3** — configure an engine runner so tier-2 CI runs on every pull request
  rather than locally. This is the one ⚠️ above.
- **A packaged-build pass on three platforms.** Staging is wired
  (`RuntimeDependencies`, NonUFS) and the icon path is platform-agnostic, but a
  shipped packaged game is still the honest bar and has not happened yet.
- **A samples repository** — main menu, settings screen, inventory, HUD — kept
  separate so the core stays asset-free (D4).
- **Contrast enforcement in CI**, not just in the editor: fail a build when a
  shipped preset regresses below AA.
- **A docs site** on GitHub Pages, with per-widget screenshots captured
  automatically rather than a handful maintained by hand.
