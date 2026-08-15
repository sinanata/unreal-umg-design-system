## Summary

<!-- What does this PR add or fix? Link any related issue, or the ROADMAP workstream ID (F1, P3, U4...). -->

## Screenshots

<!-- The gallery section for the new or changed widget, in every variant and state, dark and light. Broken-vs-fixed for bug fixes. -->

## Checklist

**Tooling** (no engine required — CI runs these)

- [ ] `python Tools/lint_ds.py` passes.
- [ ] `python Tools/validate_svg.py` passes.
- [ ] `python Tools/gen_widget_docs.py` re-run and `docs/WIDGETS.md` committed.

**Engine**

- [ ] Compiles clean against UE 5.8 — no new warnings (the build is warnings-as-errors).
- [ ] `Automation RunTests UmgDesignSystem` passes; new behaviour has a test.
- [ ] Both gallery smoke tests pass: `Ds.Gallery shotquit` and `Ds.Gallery shotquit light`.

**The rules**

- [ ] Values come from `UDsTheme` / `FDsStyles` — no literal colour, radius, spacing, font size, or control height in widget code. Sizes belong in `UDsTheme::Metrics`.
- [ ] Widget lifecycle contract followed: `ThemeBinding.Bind` in `RebuildWidget`, styles in `ApplyDsStyle` (which early-outs when Slate is invalid), `ThemeBinding.Unbind()` and Slate pointers reset in `ReleaseSlateResources`, palette category "Design System".
- [ ] Anything handed to a Slate setter outlives the frame — a member, or a `TSharedPtr` from `FDsStyleCache`. Exposed slot pointers nulled on release.
- [ ] Theme changes signalled through `FDsThemeEvents::Broadcast()` / `RequestBroadcast()`.
- [ ] Focus ring on anything focusable; `DsAccessibility::SetLabel` on anything that shows text, `SetDecorative` on anything that does not.
- [ ] `UDsGalleryWidget` renders the new or changed widget in all variants, sizes, and states.
- [ ] New icons are white-paint SVGs, snake_case, under `Resources/Icons/`.

**Documentation**

- [ ] `docs/` updated; `AGENTS.md` + `llms.txt` updated if this is API-facing.
- [ ] `CHANGELOG.md` entry under the unreleased section.
- [ ] Breaking changes documented in `docs/MIGRATION.md`.
- [ ] No content assets (`.uasset`), no references to a specific host project, no engine-version-gated API without a guard.
