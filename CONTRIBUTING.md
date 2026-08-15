# Contributing

Issues and PRs welcome. The system is three small modules and reads in an
afternoon; [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) is the map.

## Ground rules

- **Tokens, not literals.** Any new visual decision goes through `UDsTheme` +
  `FDsStyles`. That includes *sizes*: control heights, icon sizes, and component
  geometry live in `UDsTheme::Metrics`. If a widget needs a raw number, that
  number probably wants to be a token.
- **Stay asset-free.** No `.uasset` in this repo. Palettes are hex in
  `UDsTheme::ApplyPreset`, styles are builders, the showcase is code.
- **Established values are a deliberate set.** The dark palette, the type ramp,
  component geometry, and the icon names form one coherent language. Changing an
  existing value is fine — say so, and why, in the PR.
- **Follow the widget lifecycle contract.** `ThemeBinding.Bind` in
  `RebuildWidget`, styles in a private `ApplyDsStyle()` that early-outs when
  Slate is invalid, `ThemeBinding.Unbind()` plus reset Slate pointers in
  `ReleaseSlateResources`, palette category "Design System".
- **Accessibility is not a follow-up.** A new interactive widget gets a focus
  ring and a screen-reader label in the same PR that adds it.
- **Icons are white-paint SVGs**, snake_case, under `Resources/Icons/` — one
  file is the whole contribution.

`python Tools/lint_ds.py --list` prints these as enforced rules.

## Before you open a PR

```bash
python Tools/lint_ds.py
python Tools/validate_svg.py
python Tools/gen_widget_docs.py     # commit the regenerated docs/WIDGETS.md
```

Then, in a UE 5.8 C++ project with this repo in `Plugins/`:

```
# build
<Engine>/Engine/Build/BatchFiles/Build.bat <Project>Editor Win64 Development -Project=<path>.uproject

# 20 automation tests, headless
UnrealEditor-Cmd <project>.uproject -ExecCmds="Automation RunTests UmgDesignSystem" \
  -TestExit="Automation Test Queue Empty" -unattended -nopause -nullrhi

# the gallery, in both moods
UnrealEditor-Cmd <project>.uproject -game -windowed -resx=1600 -resy=1000 \
  -nosplash -unattended -nopause -ExecCmds="Ds.Gallery shotquit"
UnrealEditor-Cmd <project>.uproject -game -windowed -resx=1600 -resy=1000 \
  -nosplash -unattended -nopause -ExecCmds="Ds.Gallery shotquit light"
```

Exit 0 plus screenshots in `Saved/Screenshots/` means the whole stack works:
module load, theme resolve, every widget's construction and teardown, a theme
swap across all of them, icon rasterization, and paint. The `light` run is what
caught the `SetWidgetStyle` engine bug — run it.

CI runs the first block on every PR. The second block needs an engine, so it
runs on a self-hosted runner where one is configured; until then it is on you,
and attaching the screenshots is how a reviewer knows you ran it.

## Adding a widget

1. Header in `Source/UmgDesignSystem/Public/Widgets/`, implementation in
   `Private/Widgets/`. One family per file — `DsToggle.h` holding switch,
   checkbox, and radio is the pattern.
2. Follow the lifecycle contract. Copy the closest existing widget; they are all
   the same shape on purpose.
3. Every size, colour, and duration from a token.
4. Focus ring if it takes focus; `DsAccessibility::SetLabel` if it shows text,
   `SetDecorative` if it does not.
5. Render it in `UDsGalleryWidget` — the gallery is the test suite a human runs.
6. Regenerate `docs/WIDGETS.md`.

## Adding an icon

One white-paint SVG under `Resources/Icons/`, snake_case, square viewBox.
`python Tools/validate_svg.py` checks the rest. There is an
[issue template](.github/ISSUE_TEMPLATE/new_icon.yml) if you would rather
propose than build.

## PR checklist

- [ ] `Tools/lint_ds.py`, `validate_svg.py`, and `gen_widget_docs.py --check` pass.
- [ ] Compiles clean against UE 5.8 — no new warnings (warnings are errors).
- [ ] Automation tests pass; new behaviour has a test.
- [ ] Both gallery smoke tests pass; screenshots attached for visual changes.
- [ ] New tokens, widgets, or APIs documented in `docs/`, and in `AGENTS.md` +
      `llms.txt` if they are API-facing.
- [ ] `CHANGELOG.md` entry under the unreleased section.
- [ ] Breaking changes documented in `docs/MIGRATION.md`.
- [ ] No content assets, no host-project references, no engine-version-gated API
      without a guard.
