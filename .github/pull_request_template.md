## Summary

<!-- What does this PR add or fix? Link any related issue. -->

## Screenshots

<!-- The gallery section for the new or changed widget, in every variant and state, dark and light. Broken-vs-fixed for bug fixes. -->

## Checklist

- [ ] Compiles clean against UE 5.8 — no new warnings (the build is warnings-as-errors).
- [ ] Values come from `UDsTheme` / `FDsStyles`; no literal color, radius, spacing, or font size in widget code.
- [ ] Widget lifecycle contract followed: subscribe in `RebuildWidget`, style in `ApplyDsStyle`, unsubscribe + reset Slate pointers in `ReleaseSlateResources`, palette category "Design System".
- [ ] Slate style structs and brushes live in stable members — nothing handed to Slate by pointer is a local or a temporary.
- [ ] `UDsGalleryWidget` renders the new or changed widget in all variants, sizes, and states.
- [ ] New icons are white-fill SVGs, snake_case, under `Resources/Icons/`.
- [ ] Both smoke tests pass: `Ds.Gallery shotquit` and `Ds.Gallery shotquit light`; screenshots attached for visual changes.
- [ ] `docs/` updated (THEMING / ICONS / WIDGETS / ARCHITECTURE) and, if API-facing, `AGENTS.md` + `llms.txt`.
- [ ] `CHANGELOG.md` entry under the unreleased section.
- [ ] No content assets (`.uasset`), no references to a specific host project, no engine-version-gated API without a guard.
