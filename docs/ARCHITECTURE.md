# Architecture

## The pipeline

```
UDsTheme (tokens)          the single source of truth; CDO defaults = dark palette
      |
FDsStyles (builders)       tokens -> FButtonStyle / FTextBlockStyle / brushes ...
      |                    (the system's stylesheet layer, expressed as C++ builders)
Ds widgets                 resolve theme, build style, hand stable pointers to Slate
      |
FDsThemeEvents             one global broadcast; every on-screen widget re-resolves
```

**Theme resolution** (`UDsTheme::Resolve`, never null): the widget's game instance `UDsThemeSubsystem` active theme → `UDsSettings::DefaultTheme` → the `UDsTheme` CDO. The subsystem is per-game-instance, so two PIE clients can run different themes; the broadcast is global and payload-free, and each widget re-resolves through its own world, so a shared signal still restyles each instance correctly.

**Restyle contract** (every widget follows it):

- `RebuildWidget`: build Slate, subscribe to `FDsThemeEvents::OnThemeChanged`.
- `ApplyDsStyle` (private): resolve theme, build styles into **stable member storage**, push via the widget's setters. Called from `SynchronizeProperties` and the theme handler (the handler only when the Slate widget is alive).
- `ReleaseSlateResources`: unsubscribe, reset Slate pointers.

Stable member storage matters because Slate consumes several styles **by pointer** (`SButton::SetButtonStyle(const FButtonStyle*)`, `SImage::SetImage(const FSlateBrush*)`). Members like `ButtonStyle` / `IconBrush` / `StyleStorage` exist precisely so those pointers outlive the frame — see the `UEditableTextBox::SetWidgetStyle` note in the README for what happens when a temporary sneaks in.

## Why the custom Slate widgets

- **`SDsButton`** (SButton subclass): `Press()`/`Release()` are the single funnel for every input path, so overriding them gives the 97% press-scale micro-interaction to mouse, touch, keyboard, and gamepad alike. The animation is an active timer registered only while animating — no Tick, no volatile widgets, zero cost at rest. Render-transform pivot is centered at construction.
- **`SDsToggle`** (SLeafWidget): `SCheckBox` cannot vary its background by check-state (its `Background*` brushes are hover-state-only), and one `FSlateBrush` cannot compose "accent box + tick glyph". A leaf widget paints layered rounded boxes (off-state always, on-state cross-fading in) plus the knob / vector tick, animates a single 0..1 progress with an active timer, and implements hover, focus, Space/Enter/gamepad toggling directly. Switch and checkbox are one widget in two modes because they differ only in geometry and the top layer.

## Icons at runtime

`FSlateBrush` with `ImageType == Vector` routes through `FSlateVectorGraphicsCache`, which rasterizes the SVG file per (path, size, DPI scale) into atlased textures. The cache is keyed by value, so brushes can be rebuilt freely on theme changes. Files are enumerated once per session (invalidated when settings change) from the plugin's `Resources/Icons` plus project-registered directories, later directories shadowing earlier names. On dedicated servers the rasterizer compiles out; everything else no-ops safely.

## The gallery and Ds.Gallery

`UDsGalleryWidget` builds its whole tree in C++ (`Initialize` → `WidgetTree->ConstructWidget<...>`), which keeps the repo asset-free and doubles as reference code for building screens programmatically. Each section is a fixed-width `DsCard` in a wrapping grid (16px gutters from the wrap box's inner slot padding, cards top-aligned), titled with a caption-size bold tracked label; the section bodies dogfood the same `AddRow`/`AddWrapRow` helpers a game screen would use. The `Ds.Gallery` console command copes with real startup order: `-ExecCmds` fires before the game viewport and local player exist, so the command retries on a short timer until both are ready, then adds the gallery, shows the cursor, and switches to game-and-UI input (restoring on close). `shot`/`shotquit` capture via `FSlateApplication::TakeScreenshot` — the Slate-side capture that reliably includes UI, unlike `FScreenshotRequest`'s ShowUI path in `-game`.

## No content assets, on purpose

Everything a content asset would hold lives in C++ defaults instead: the dark palette in the `UDsTheme` constructor, light as a preset function, styles as builders, the showcase as code. Consequences: the repo diffs like code (reviewable PRs, no binary churn), `git clone` into `Plugins/` is the entire install, nothing can fail to cook, and "works with zero configuration" is literally the default state rather than a first-run wizard.
