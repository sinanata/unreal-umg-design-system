# Theming

Every visual decision in the system is a token on `UDsTheme`. Widgets never
carry a literal — and the style layer does not either, which is enforced by
`Tools/lint_ds.py` rather than by good intentions.

## Three tiers

The split is what lets a project extend the system instead of forking it.

| Tier | What it is | Where |
| --- | --- | --- |
| **1. Primitives** | Raw named colours as a design tool exports them (`green.500`). Nothing reads these directly. | `Primitives` map |
| **2. Semantics** | What the design system *means*: `Primary`, `Surface`, `TextPrimary`. This is what widgets read. | Named fields |
| **3. Components** | The numbers and colour sets that make a control a control: heights, icon sizes, button variants. | `Metrics`, `ButtonVariants`, `BadgeVariants` |

Projects add their own at tier 1 and 3 without touching plugin source:

```cpp
Theme->ExtraColors.Add(TEXT("hud.threat.high"), UDsTheme::Hex(0xFF0055));
Theme->ExtraMetrics.Add(TEXT("hud.reticle.size"), 24.0f);

const FLinearColor Threat = Theme->GetColorToken(TEXT("hud.threat.high"));
const float Reticle = Theme->GetMetricToken(TEXT("hud.reticle.size"));  // density-scaled
```

### Derived tier-3 tokens

`ButtonVariants` and `BadgeVariants` are *derived* from tier 2 — a primary
button is the `Primary` ramp plus `TextOnAccent`, a ghost button is
`BorderColor` plus `TextPrimary`. Buttons read the registry, not the accent, so
a raw write to a tier-2 token does not reach them on its own:

```cpp
Theme->Primary = Ramp(0xFF6B35, ...);
Theme->RefreshDerived();          // re-derives the registries from the new tokens
FDsThemeEvents::RequestBroadcast();
```

Presets, inheritance, details-panel edits, and `Ds.Tokens.Import` all run
`RefreshDerived` for you. Re-deriving overwrites the built-in entries only —
variants a project registered under its own names survive untouched — and a
registry the theme (or an ancestor) authors is left alone entirely, which is
what makes `RegisterButtonVariant` and a hand-edited map stick.

## The token store

### Colours

- **Accents** — `Primary`, `Secondary`, `Tertiary`, `Warning`, `Danger`. Each is
  a ramp: `Base` / `Hover` / `Press` plus a 16%-alpha `Soft` for chips, badges,
  and selected rows.
- **Text** — `TextPrimary`, `TextSecondary`, `TextDisabled`, and `TextOnAccent`
  (the ink that sits on an accent fill).
- **Surfaces** — `Background` (deepest: screen, and the recessed fill of inputs),
  `Surface`, `SurfaceElevated`, `SurfaceHover`, `BorderColor`, `BorderStrong`,
  and `Overlay` for the scrim behind a modal.
- **Focus** — `FocusRing`, deliberately separate from the accents so it stays
  visible on every surface *and* on a filled Primary or Danger button.
- **Controls** — `KnobFill` and `KnobRing` for the switch knob.
- **Rarity** — `RarityCommon` / `Rare` / `Epic` / `Legendary`. Identical in the
  built-in dark and light palettes: rarity carries meaning, and meaning does not
  change with the lights.

### Typography

`FontFamily` is a composite `UFont`. Unset, the engine's Roboto composite stands
in, which ships Light / Regular / Medium / Bold / Black — so weights work with
no configuration. Name your own font's typeface entries after `EDsFontWeight`
values.

Six roles — `H1`, `H2`, `H3`, `Body1`, `Body2`, `Caption` — each carrying size,
weight, and tracking. `TextScale` multiplies all six for accessibility.

A role can also say how it is *set*: `bAllCaps` draws it in capitals however its
text was written, `Slant` leans the letters forward by an angle, and
`ShadowOffset` puts a hard block of `TextShadow` behind them, as a share of the
size. All three are off in the built-in presets. `UDsText::bAsWritten` keeps the
case of words that are somebody's own - a message, a code to copy.

`Label` is the seventh entry: how a control's own label is set - a button, a tab,
a badge, a stepper's value. Every control keeps its own label size, so `Label.Size`
is a percentage of it, and `Label.LetterSpacing` is added to what the control asks
for. In code, `MakeLabelFont(ControlSize)` and `FDsStyles::SetLabelStyle`.

### Metrics

Component geometry lives in `Metrics` (`FDsMetrics`): control heights per size,
icon sizes, text-box and text-area heights, toggle and radio geometry, tab and
nav heights, scrollbar thickness, focus-ring width and offset, minimum touch
target, toast and modal widths.

These were literals inside the style layer in 0.1.0, which is precisely why
density, touch targets, and a console scale were impossible.

### Radii, spacing, borders, motion

Radii `XS`…`XL` (4/6/8/12/16). Spacing `S1`…`S8` (4/8/12/16/20/24/32). Borders
`BorderThin` and `BorderRegular`. Motion `MotionFast` and `MotionMedium`.

A pill's radius is **not** a token: Slate's rounded-box brush takes exact radii, so
it is worked out at draw time - `FDsStyles::GetPillRadius(Theme, Height)`, half the
height times `Metrics.PillRoundness` (1 is a pill, 0 a square end).

### Plates

`Metrics.PlateSlant` leans the plate behind a button, an active tab and a badge
forward by an angle, its focus ring with it; what is written on it stays as it was
set. Layout does not change: the plate overhangs its own box by half its height
times the angle's tangent, which a control's padding is there to take. A theme
whose type leans gives its plates the same angle.

## Density and scale

```cpp
Theme->Density = EDsDensity::Spacious;   // 0.875x / 1.0x / 1.125x
Theme->ScaleMultiplier = 1.1f;           // on top, for per-platform tuning
Theme->bEnforceMinTouchTarget = true;    // clamp heights up to MinTouchTarget
```

Read scaled values through the accessors — `GetControlHeight`, `GetIconSize`,
`GetSpace`, `ScaleMetric`. Reading a field directly (`Theme.Space4`) gives the
authored value and ignores density, which is occasionally what you want and
usually not.

Radii deliberately do not scale: a compact button should be shorter, not
squarer.

## Inheritance

A theme may declare a `Parent` and override only what differs. Everything else
is materialized from the chain, so an upstream palette change flows through
instead of leaving a copy to drift.

```cpp
Brand->Parent = DarkPreset;
Brand->Primary = Ramp(0xFF6B35, ...);
Brand->MarkTokenOverridden(GET_MEMBER_NAME_CHECKED(UDsTheme, Primary));
Brand->MaterializeFromParent();
```

In the editor this is automatic: editing a property in the details panel marks
it overridden. **Clear Overrides** drops back to the parent wholesale, and the
details panel says how many tokens the theme authors itself.

Cycles are depth-capped rather than detected exactly — a mis-authored asset
degrades to "ignores its parent" instead of hanging the editor.

## Authoring a theme

**Content Browser → Miscellaneous → Data Asset → DsTheme.**

The details panel gives you four things a property grid does not:

- **A contrast report** over every text-on-surface and ink-on-accent pair the
  palette actually renders, scored against WCAG 2.1 and updated live as you drag
  a colour.
- **An inheritance summary** — what this theme authors versus inherits.
- **Preset buttons** — dark, light, and both high-contrast variants.
- **Generate Ramps From Base Colors** — set five `Base` colours, press once, and
  hover/press/soft are derived along the curve the built-in palettes use.

Assign it in **Project Settings → Plugins → UMG Design System**, or swap it at
runtime.

## Runtime switching

```cpp
UDsThemeSubsystem* Themes = GetGameInstance()->GetSubsystem<UDsThemeSubsystem>();
Themes->SetActiveThemePreset(EDsThemePreset::Light);   // whole UI repaints
Themes->SetActiveTheme(MyBrandTheme);                  // or any asset
```

Accessibility options layer on top as a transient child theme, so they survive a
later palette swap instead of freezing a copy of today's colours:

```cpp
Themes->SetReducedMotion(true);
Themes->SetTextScale(1.3f);
Themes->SetDensity(EDsDensity::Spacious);
Themes->SetColorVision(EDsColorVision::Deuteranopia);
```

For split-screen, `UDsPlayerThemeSubsystem` overrides per local player and
resolves ahead of the game instance.

**Resolution order**, per widget, never null: local-player override → game
instance's active theme → project default from settings → the `UDsTheme` CDO,
which is the built-in dark palette.

## The design-token pipeline

The palette round-trips through the
[W3C design-token format](https://tr.designtokens.org/format/), so a design tool
and the game can share one source of truth:

```
Ds.Tokens.Export MyTheme.json     # DTCG document
Ds.Tokens.Export MyTheme.css      # CSS custom properties
Ds.Tokens.Import MyTheme.json
```

The same three actions are buttons on the theme asset. Import is **additive by
key**: tokens the file contains are applied and marked overridden, tokens it
omits are left alone — so a partial file from a designer who only changed the
brand colour does exactly that.

## Cooking

`UDsTheme` is a `UPrimaryDataAsset`, so adding it to an Asset Manager primary
asset type (or a `PrimaryAssetLabel`) is enough to cook a theme referenced only
from project settings. If the asset is missing in a packaged build the system
logs one clear warning and falls back to the built-in dark palette rather than
breaking your UI.

The `FontFamily` reference is soft. If your theme is only referenced from
settings, make sure the font is cooked too.
