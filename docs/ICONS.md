# Icons

## How they work

The 125 SVGs under `Resources/Icons/` are **files, not assets**. `UDsIconLibrary::MakeIconBrush` builds an `FSlateBrush` with `ESlateBrushImageType::Vector` pointing at the file, and Slate's vector-graphics cache rasterizes it per requested size and per DPI scale (`FSlateSVGRasterizer`, nanosvg under the hood). Results:

- A 12px chevron and a 48px trophy come from the same file, both crisp.
- UI scale / DPI changes re-rasterize automatically.
- Nothing to import, reimport, or set compression on; adding an icon is dropping a file.

`UDsIcon` is the widget form: `Icon` (name), `Size` (XS 12 / SM 16 / MD 20 / LG 24 / XL 32 / XXL 48 or `CustomSize`), `Tone` (text tints, accents, rarity). Buttons take a leading `Icon` by name; with empty text they become square icon buttons.

## Naming

Icon name = file name without extension: `arrow_down`, `chevron_left`, `flag_checkered`, `vr_headset`. `UDsIconLibrary::GetIconNames()` enumerates the set at runtime; icon-name properties get an editor dropdown via
`meta = (GetOptions = "/Script/UmgDesignSystem.DsIconLibrary.GetIconNameOptions")`.

## White paint is load-bearing

Every shipped SVG paints white — as a `fill`, a `stroke`, or both. The rasterized bitmap is then multiplied by the widget's tint: text-secondary at rest, variant inks inside buttons, rarity colors, anything. A black-fill SVG multiplies to black regardless of tint; if an icon renders as a black square, that is why. Recolor the source to white, not the tint.

Fills and strokes are equally fine — the tint applies to the rasterized result, not to a paint attribute, so an outline icon tints exactly like a solid one. Seven of the shipped icons (`clock`, `gem`, `monitor`, `mouse`, `power`, `snowflake`, `swords`) are stroke-drawn for exactly that reason.

`python Tools/validate_svg.py` checks this, along with the square viewBox the rasterizer sizes by, snake_case naming, and a size budget. Run it before opening a pull request and a coloured icon cannot ship by accident.

## Project icons

Add directories in **Project Settings → Plugins → UMG Design System → Additional Icon Directories** (relative to the project root, e.g. `UI/Icons`). Files there join the set; a file named like a built-in (`star.svg`) **shadows** the built-in, which is the supported way to rebrand individual glyphs without forking the plugin.

## Packaging

The plugin's build rules stage `Resources/Icons/*.svg` as loose files (`RuntimeDependencies`, NonUFS) — packaged builds work with no extra setup. Project icon directories are your own responsibility: add them to *Additional Non-Asset Directories To Copy* in the project's packaging settings.

Dedicated servers skip rasterization entirely (the rasterizer is compiled out under `UE_SERVER`); icon code is safe to run there and simply draws nothing.

## Adding one

One file is the whole contribution: a white-paint SVG with a square `viewBox`, snake_case name, dropped in `Resources/Icons/`. Run `python Tools/validate_svg.py`, and the icon appears in every dropdown in the editor with no registration step.

There is an [issue template](../.github/ISSUE_TEMPLATE/new_icon.yml) if you would rather propose one than draw it.

## Licensing

The icon set is MIT, same as the code — originally drawn for and shipped in a commercial cross-platform game, free to use, ship, and modify.
