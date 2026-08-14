# GitHub Copilot instructions

This repository follows the cross-tool `AGENTS.md` standard. Read [`/AGENTS.md`](../AGENTS.md) for the full guide: the `Ds` class prefix, the token rules, the widget lifecycle contract, the smoke-test commands, and the pull-request checklist. [`/llms.txt`](../llms.txt) is the condensed API map.

The rules that matter most:

- Use `Ds` widgets, not stock widgets, for anything user-facing: `UDsButton` instead of `UButton` + hand styling, `UDsText` instead of `UTextBlock`, `UDsTextBox` instead of `UEditableTextBox`, `UDsDropdown` instead of `UComboBoxString`, and so on.
- Never hardcode a color, radius, spacing, or font size. Resolve the theme and read tokens: `const UDsTheme* T = UDsTheme::Resolve(Widget);` then `T->Primary.Base`, `T->RadiusMD`, `T->Space4`, `T->MakeFontInfo(EDsTextRole::Body1)`. In Blueprint use `UDsStyleLibrary`.
- Variants over custom colors. A destructive action is `EDsButtonVariant::Danger`, not a red tint on Primary; status text is a `DsText` tone, not `SetColorAndOpacity` with a literal.
- Every widget follows the same lifecycle contract: subscribe to `FDsThemeEvents::OnThemeChanged` in `RebuildWidget`, apply styles in a private `ApplyDsStyle()` called from `SynchronizeProperties` and the theme handler, unsubscribe and reset Slate pointers in `ReleaseSlateResources`, and override `GetPaletteCategory` (`#if WITH_EDITOR`) to return "Design System".
- Slate style structs and brushes handed to Slate by pointer live as stable members of the UObject, never as locals. In particular, never pass a temporary to a stock `UEditableTextBox::SetWidgetStyle` — UE 5.8 points the live Slate widget at the *argument*, so a temporary dangles and crashes the next prepass.
- In raw `OnPaint` code, multiply `Brush->GetTint(InWidgetStyle)` into the element tint yourself: `FSlateDrawElement::MakeBox` does not apply the brush's own tint, and skipping it renders every fill white while outlines keep their colors.
- Icons by name, white-fill only. `UDsIcon` / `UDsButton::Icon` take snake_case file names under `Resources/Icons/` without the extension (`"chevron_left"`, `"sword"`). Black-fill SVGs render black regardless of tint.
- Every widget, variant, and state must be rendered in `UDsGalleryWidget`. The gallery is the test suite: `Ds.Gallery shotquit` and `Ds.Gallery shotquit light`.
- The repo ships no content assets and contains no host project. No `.uasset`, ever — palettes are hex in `UDsTheme::ApplyPreset`, styles are builders, the gallery is code. Validate by cloning into a separate UE 5.8 C++ project's `Plugins/` folder and building the editor target.
- Local variables named `Slot` shadow `UUserWidget::Slot` and fail the build (`C4458` + warnings-as-errors); name them `AddedSlot` or similar.
