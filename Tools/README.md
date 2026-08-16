# Tools

Four scripts. All pure Python 3.9+, no dependencies, no engine required — which
is the point: a contributor gets useful feedback in a second, on any machine,
without a UE installation.

| Script | What it checks | When to run it |
| --- | --- | --- |
| `lint_ds.py` | The design system's own rules, on its own source | every change |
| `validate_svg.py` | The icon set is usable by the runtime rasterizer | after touching `Resources/Icons` |
| `gen_widget_docs.py` | `docs/WIDGETS.md` matches the headers (`--check`) | after touching a widget header |
| `compare_screenshots.py` | The gallery still renders the same | after a visual change, against a fresh `Ds.Gallery shotquit` |

## lint_ds.py

Turns the rules that `AGENTS.md` states in prose into something a pull request
either passes or does not. Every rule exists because breaking it produced a real
bug, a real inconsistency, or a real review comment.

```bash
python Tools/lint_ds.py          # check
python Tools/lint_ds.py --list   # the rules, and why each one is there
```

| Rule | What it catches |
| --- | --- |
| `palette-category` | A widget that would land in the wrong designer palette group |
| `native-mirror` | An event with no C++ mirror, or a mirror that fires from fewer places than the event — a C++ listener that silently misses a path |
| `theme-binding` | `ThemeBinding.Bind` without a matching `Unbind` — a stale subscriber calling into a dead Slate tree |
| `exposed-slot` | An `.Expose()`d slot pointer a UWidget holds and never nulls — a use-after-free on the next property edit |
| `literal-color` | A colour authored in widget code instead of read from a token |
| `metric-literal` | A numeric literal in the style layer — the rule the system broke against itself in 0.1.0 |
| `broadcast-routing` | `OnThemeChanged.Broadcast()` instead of `FDsThemeEvents::Broadcast()`, which skips the revision counter |
| `shadowed-slot` | A local named `Slot`, which shadows `UUserWidget::Slot` and fails the build |
| `accessibility` | A widget that shows text and never says what it is to a screen reader |

## validate_svg.py

The icons are not imported assets — Slate rasterizes the SVG directly, and the
theme tint multiplies into whatever the file paints. Two things are therefore
load-bearing in a way that looking at the icon does not reveal: **everything is
painted white** (fill or stroke; a coloured icon ignores its tone entirely), and
**the viewBox is square** (the rasterizer sizes by it, so a non-square box
distorts the glyph at some sizes and not others).

```bash
python Tools/validate_svg.py
```

Also checks snake_case names, a size budget, and that nothing but `.svg` is in
the icon directory.

## gen_widget_docs.py

`docs/WIDGETS.md` is generated from the doc comments above each `UPROPERTY` and
`UFUNCTION`. A hand-written property reference is wrong the moment someone adds
a property and forgets the doc, which is always, eventually.

```bash
python Tools/gen_widget_docs.py          # write the file
python Tools/gen_widget_docs.py --check  # fail if it would change
```

Commit the regenerated file with the change that caused it.

## compare_screenshots.py

Golden-image regression for the gallery. `Ds.Gallery shotquit` already produces
the artefact: one PNG containing every widget in every variant. Diffing it
against a committed reference catches the class of bug that compiles perfectly
and looks wrong — the white-on-white toggle in 0.1.0 being the precedent.

```bash
# capture
UnrealEditor-Cmd <project>.uproject -game -windowed -resx=1600 -resy=1000 \
  -nosplash -unattended -nopause -ExecCmds="Ds.Gallery shotquit"

# compare
python Tools/compare_screenshots.py Saved/Screenshots/WindowsEditor/DsGallery.png \
  --reference docs/screenshots/gallery-dark.png

# accept an intended change
python Tools/compare_screenshots.py <current> --reference <ref> --update
```

Comparison is per-pixel with a per-channel tolerance (default 8) and a budget of
differing pixels (default 0.2%), because font rasterization differs by a hair
across driver versions and an exact match would cry wolf. It reads PNGs with the
standard library rather than requiring Pillow everywhere.
