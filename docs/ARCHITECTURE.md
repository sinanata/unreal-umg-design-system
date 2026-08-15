# Architecture

## The pipeline

```
UDsTheme (tokens)          the single source of truth; CDO defaults = dark palette
      |                    three tiers: primitives -> semantics -> components
      |                    a theme may inherit from a Parent and override deltas
      |
FDsStyles (builders)       tokens -> FButtonStyle / FTextBlockStyle / brushes ...
      |                    the stylesheet layer, as C++ builders. No literals.
      |
FDsStyleCache              shared, revision-keyed styles: 500 buttons, 5 styles
      |
Ds widgets                 resolve theme (cached), take a shared style, hand
      |                    Slate a pointer that outlives the frame
      |
FDsThemeEvents             one global broadcast, one revision bump; every
                           on-screen widget re-resolves through its own world
```

## Three modules

| Module | Type | What lives there |
| --- | --- | --- |
| `UmgDesignSystem` | Runtime | Tokens, styles, every widget, the icon library, the token pipeline, `Ds.*` console commands. Ships to a console untouched. |
| `UmgDesignSystemEditor` | Editor | The gallery dock tab, the theme details panel with its contrast report, the token import/export dialogs. |
| `UmgDesignSystemCommonUI` | Runtime, optional | The CommonUI bridge. Compiles to nothing when CommonUI is absent. |

The runtime module knows nothing about the editor — that is what lets it ship
unchanged to a packaged build. Everything that only makes sense with an editor
open lives in the second module, which is why it exists at all.

The third module always builds and contributes nothing unless the host project
has CommonUI enabled (`WITH_DS_COMMONUI`, detected in `Build.cs`). No UCLASS
crosses that boundary — the bridge takes and returns `UObject*` — so Unreal
Header Tool never has to reason about a class that may or may not compile.

## Theme resolution

`UDsTheme::Resolve`, never null, in order:

1. The widget's owning local player (`UDsPlayerThemeSubsystem`) — split-screen
   with per-player palettes or accessibility.
2. The game instance's `UDsThemeSubsystem` active theme, including any
   accessibility layer.
3. `UDsSettings::DefaultTheme` — also the editor and UMG-designer path.
4. The `UDsTheme` CDO, which is the built-in dark palette.

Because step 4 always exists, `Resolve` can promise never to return null — which
removes a null check from every widget in the system, and makes "no assets, no
config" a fully working state rather than a degraded one.

## The restyle contract

Every widget follows the same three steps, and `Tools/lint_ds.py` fails a build
when one is missing:

- **`RebuildWidget`** — build Slate, then `ThemeBinding.Bind(this, &UX::HandleThemeChanged)`.
- **`ApplyDsStyle`** (private) — `ThemeBinding.Resolve(this)`, build or fetch
  styles, push them through the widget's setters. Called from
  `SynchronizeProperties` and from the theme handler.
- **`ReleaseSlateResources`** — reset Slate pointers, null any exposed slot
  pointers, `ThemeBinding.Unbind()`.

`FDsThemeBinding` owns the subscription *and* caches the resolved theme against
`FDsThemeEvents::GetRevision()`. A `SynchronizeProperties` that changes nothing
therefore costs an integer comparison rather than a walk through
`GEngine → World → GameInstance → Subsystem`.

## Stable storage for Slate

Slate consumes several styles **by pointer** — `SButton::SetButtonStyle(const
FButtonStyle*)`, `SImage::SetImage(const FSlateBrush*)` — and keeps that pointer
until told otherwise. Anything handed to a setter must outlive the frame.

Two shapes satisfy that:

- A **member** on the UObject (`IconBrush`, `StyleStorage`) — what a
  per-instance brush uses.
- A **`TSharedPtr` from `FDsStyleCache`** — what every shared style uses. The
  reference keeps the object alive even after a cache flush, and the same object
  serves every widget with the same `(theme, variant)`.

Draw elements are the opposite: `FSlateDrawElement::MakeBox` copies what it
needs, so a local brush in `OnPaint` is fine. The distinction, and the crash
that taught it, are in [NOTES.md](NOTES.md).

## Why the custom Slate widgets

- **`SDsButton`** (`SButton` subclass) — `Press()`/`Release()` are the single
  funnel every input path goes through, so overriding them gives mouse, touch,
  keyboard, and gamepad the same 97% press-scale feedback. It also paints the
  focus ring, rather than being wrapped in one, so adding focus support did not
  change any button's layout footprint.
- **`SDsToggle`** (`SLeafWidget`) — `SCheckBox` cannot vary its background by
  check state, and one brush cannot compose "accent box + tick glyph". Switch,
  checkbox, and radio are one widget in three modes because they differ only in
  geometry and the top layer.
- **`SDsRangeSlider`** (`SLeafWidget`) — two thumbs and an accent span; its focus
  ring marks the thumb the arrow keys will move, not the whole track.
- **`SDsSkeleton`** (`SLeafWidget`) — a pulse that stops its own timer when the
  theme says motion is off.
- **`SDsFocusRing`** (`SCompoundWidget`) — for widgets built from stock Slate,
  where overriding `OnPaint` is not an option. Reserves no layout space.

Animations register a Slate active timer only while running. No `Tick`, no
volatile widgets, nothing at rest.

## Icons at runtime

An `FSlateBrush` with `ImageType == Vector` routes through
`FSlateVectorGraphicsCache`, which rasterizes the SVG per (path, size, DPI) into
atlased textures. The cache is keyed by value, so brushes can be rebuilt freely
on theme changes.

Files are enumerated once per session — invalidated when settings change — from
the plugin's `Resources/Icons` plus any project-registered directories, with
later directories shadowing earlier names. On a dedicated server the rasterizer
compiles out and everything else no-ops safely.

## Input device tracking

Slate reports whether a gamepad is *attached*, which is the wrong question: many
keyboard players have one plugged in. What a prompt needs is what the player
last pressed, and nothing in the engine answers that without CommonUI.

So `FDsInputDevice` registers one Slate input pre-processor at module startup,
classifies each event, and broadcasts **only when the answer changes** — which
is what lets a screen full of `DsInputPrompt`s restyle exactly once when someone
picks up a pad.

## The gallery and `Ds.Gallery`

`UDsGalleryWidget` builds its whole tree in C++, which keeps the repo asset-free
and doubles as reference code for building screens programmatically. Sections are
fixed-width cards in a wrapping grid so the page reflows with the viewport.

The console command copes with real startup order: `-ExecCmds` fires before the
game viewport and local player exist, so it retries on a short timer until both
are ready. In the editor the same widget is hosted in a dock tab
(**Window → Design System**) against the editor world, with no PIE required.

## No content assets, on purpose

Everything a content asset would hold lives in C++ instead: the dark palette in
the `UDsTheme` constructor, light and the high-contrast variants as presets,
styles as builders, the showcase as code.

Consequences: the repo diffs like code, `git clone` into `Plugins/` is the entire
install, nothing can fail to cook, and "works with zero configuration" is
literally the default state rather than a first-run wizard.
