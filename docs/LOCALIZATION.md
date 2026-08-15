# Localization

Every string the system shows is an `FText`. That is table stakes. What follows
is the part that actually breaks: layouts that were sized against English.

## Text expansion

German runs 30–40% longer than English; Russian and Finnish are worse for single
words. The failure is not that text overflows — Slate wraps or clips — but that
a control sized to its English label stops lining up with its neighbours.

**What the system does.** Buttons, badges, tabs, and rows size to their content
and take their padding from the spacing scale, so they grow with the string
rather than clipping it. Nothing in the shipped widgets has a fixed width.

**What you have to do.** Two habits cover almost all of it:

- Let rows fill. `DsSettingRow` reserves a fixed column for its control and
  gives the label the rest, which is the right way round: the control is the
  thing whose width you know.
- Do not put a fixed `WidthOverride` on a button. If a row of buttons must be
  even, put them in a `DsStack` with `FillSize` slots instead.

**Check it early.** Unreal ships pseudo-localization for exactly this:

```
-LocalizationPseudoLocale
```

Or from the console during play:

```
Localization.PseudoLocalize 1
```

Pseudo-localized text is expanded and bracketed, so a layout that will break in
German breaks in front of you in English.

## Right-to-left

Slate handles RTL text runs and mirrors flow when the culture is RTL. Two things
in this system need thought:

- **Leading icons** are on the left because that is where "leading" is in LTR.
  A `DsButton` with an icon mirrors along with its layout; a hand-built row
  using a `DsStack` mirrors too, because it uses the box panel rather than
  absolute positions.
- **Chevrons point somewhere.** `chevron_right` in a breadcrumb means "deeper",
  which is *left* in an RTL culture. If you ship RTL, swap the separator icon
  based on `FInternationalization::Get().GetCurrentCulture()`. The system does
  not do this for you, because it cannot know whether your chevron means
  direction or hierarchy.

## Fonts and scripts

The theme's `FontFamily` is a composite `UFont`. Unset, it resolves to the
engine's Roboto composite, which covers Latin, Greek, and Cyrillic — and does
**not** cover CJK, Thai, Arabic, or Hebrew.

To ship those scripts:

1. Create a composite font asset in the Content Browser.
2. Give it a default typeface plus sub-typefaces per character range, with a
   font that covers each script.
3. Name the typeface entries after `EDsFontWeight` values — `Regular`,
   `Medium`, `SemiBold`, `Bold` — so the type ramp's weights resolve. A missing
   entry silently falls back to the font's first face, which is the usual reason
   a "bold" heading looks regular in one language and not another.
4. Assign it to `UDsTheme::FontFamily`.

The font resolves once per theme change rather than once per text widget, so a
composite with many sub-typefaces costs nothing at style time.

## Tracking is a Latin assumption

`Caption` carries `LetterSpacing = 45` (~0.5px at 11px), which reads as
deliberate in Latin and as broken in scripts that join. If you ship Arabic or an
Indic script, set `Caption.LetterSpacing = 0` in a child theme for those
cultures — that is one overridden token, and the rest of the palette keeps
inheriting.

## Numbers, dates, and plurals

Use `FText::AsNumber`, `FText::AsDate`, and `FText::Format` with named
arguments. The widgets that show numbers — `DsStepper`, `DsPagination`,
`DsItemSlot` — already do, so a count renders with the culture's own separators
without anything being asked of you.

Do not concatenate translated fragments. `FText::Format` with a full sentence in
the source string is the only thing that survives a language where the word
order differs.

## Checklist for a localized screen

- [ ] Every visible string is an `FText`, not an `FString`.
- [ ] `AccessibleLabel` values are `LOCTEXT` too — a screen reader reads them.
- [ ] No fixed widths on anything containing translated text.
- [ ] Pseudo-localized once, and looked at.
- [ ] A composite font assigned if you ship a non-Latin script.
- [ ] Chevron direction checked if you ship RTL.
