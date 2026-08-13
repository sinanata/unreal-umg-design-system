# Theming

## The token store

`UDsTheme` (a `UDataAsset`) holds every design decision. The class defaults **are** the dark palette — a project with no theme asset and no settings renders the complete dark design system, because widgets fall back to the class default object.

### Colors

| Group | Tokens | Notes |
| --- | --- | --- |
| Accents | `Primary`, `Secondary`, `Tertiary`, `Warning`, `Danger` | Each an `FDsAccentRamp`: `Base`, `Hover`, `Press`, `Soft` (base at 16% alpha) |
| Text | `TextPrimary`, `TextSecondary`, `TextDisabled`, `TextOnAccent` | `TextOnAccent` is the ink used on accent fills (e.g. a primary button label) |
| Surfaces | `Background`, `Surface`, `SurfaceElevated`, `SurfaceHover`, `BorderColor`, `BorderStrong`, `Overlay` | `Background` is the deepest tier — screens, and the recessed fill of inputs |
| Rarity | `RarityCommon`, `RarityRare`, `RarityEpic`, `RarityLegendary` | Identical in both built-in palettes on purpose: rarity carries meaning, and meaning does not change with the lights |

### Typography

`FontFamily` (soft `UFont` reference; unset = the engine's built-in Roboto composite) plus one `FDsTypeRole` (`Size`, `Weight`, `LetterSpacing`) per role:

| Role | Size | Weight |
| --- | --- | --- |
| H1 | 26 | Bold |
| H2 | 20 | Bold |
| H3 | 16 | SemiBold |
| Body1 | 13 | Regular |
| Body2 | 11 | Regular |
| Caption | 11 | Medium (+45/1000 em tracking) |

Weights resolve against the font's typeface entry names (`"Light"`, `"Regular"`, `"Medium"`, `"SemiBold"`, `"Bold"`, `"Black"`). The engine's default composite has real Light/Regular/Medium/Bold/Black faces; it lacks SemiBold, so SemiBold maps to Bold there — assign a family with a real SemiBold face to get the exact ramp. A missing entry silently falls back to the font's first face, so name your typeface entries after `EDsFontWeight` values.

### Metrics

Radii 4/6/8/12/16 (`RadiusXS`–`XL`), spacing 4/8/12/16/20/24/32 (`Space1`–`Space8`), borders 1/2 (`BorderThin`/`BorderRegular`), motion 0.12s/0.2s (`MotionFast`/`MotionMedium`). Pills have no tokens: a pill is `height / 2` computed at draw time.

## Authoring a theme

1. Content Browser → **Miscellaneous → Data Asset → DsTheme**.
2. In the details panel, press **Apply Dark Preset** or **Apply Light Preset** to start from a built-in palette, then edit tokens.
3. Assign it in **Project Settings → Plugins → UMG Design System → Default Theme**.

Editing a theme asset broadcasts a theme-change event, so open UMG designers and running PIE sessions repaint live as you drag color pickers.

## Runtime switching

```cpp
UDsThemeSubsystem* Themes = GetGameInstance()->GetSubsystem<UDsThemeSubsystem>();
Themes->SetActiveThemePreset(EDsThemePreset::Light);   // built-in palette, no asset needed
Themes->SetActiveTheme(NightModeTheme);                // any UDsTheme asset
Themes->SetActiveTheme(nullptr);                       // back to the project default
```

Every Ds widget subscribes to `FDsThemeEvents::OnThemeChanged` while on screen and re-resolves its full style on broadcast. Blueprints can bind the subsystem's `OnThemeChanged` event instead.

Resolution order (what `UDsTheme::Resolve(Context)` returns): the context's game instance subsystem active theme → the settings default theme → the dark CDO. It never returns null.

## Cooking note (custom themes only)

`UDsSettings::DefaultTheme` is a soft reference from config, which does **not** cook the asset by itself. Reference the theme from gameplay, or add its folder to *Additional Asset Directories to Cook* / a `PrimaryAssetLabel`. If the asset is missing in a packaged build, the subsystem logs one warning at startup and the UI runs on the built-in dark palette rather than breaking. The zero-asset default flow has no cooking concerns at all.
