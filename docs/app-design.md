# App Design (visual design and themes)

> When to read: before building or changing any app screen, theme, colour, font or widget style.

## Source of truth

The approved design (2026-11-08) lives in two Claude artifacts owned by the project owner:

- **Design system "Autopot":** https://claude.ai/artifact/11eWfEELJF1sSuHULsvrCQ
  Tokens (`project/tokens.json`), brand book (`project/README.md`) and 14 reference
  components with live previews.
- **Screens "Autopot App Screens":** https://claude.ai/artifact/EnkEhrCCJkb4uVK6h9Jppm
  Status screen in five states (day, night watering, tank empty, simulation, offline),
  Settings, and Settings with an edit-sheet error, each in dark and light.

Read them with the Artifact tool (`read`, `path`), not by fetching the page. There is no
Figma file; do not create one.

A snapshot of both is versioned in [`docs/design/`](design/):

- `docs/design/system/`: `tokens.json` (the token source), `tokens.css`, the brand book
  `README.md`, and the reference components (`components/bundle.js`, `bundle.css`,
  `index.d.ts`, one folder per component with guidelines and preview).
- `docs/design/screens/`: the canvas layout `canvas.json` and every artboard as `.dc.html`.

The `.dc.html` and preview files only render inside the artifacts' runtime; in the repo
they are reference for layout, copy and states. When the design changes, change the
artifacts first, then refresh `docs/design/` and this file in the same step.

## Themes

- Two themes: **dark** (primary, grow-tent look) and **light**.
- The app follows the phone setting by default. Settings › Appearance offers
  **System / Light / Dark** (stored on the phone, not on the pot).
- In Flutter: one `ThemeData` per theme from the same token names (two `ColorScheme`s
  plus a `ThemeExtension` for the domain colours below), `themeMode` from the setting.
- Never hard-code a colour in a widget; take it from the theme.

## Colour tokens

| Token | Dark | Light | Use |
|---|---|---|---|
| `canvas` | `#0d110e` | `#f3f6f2` | Screen background |
| `surface` | `#151b17` | `#ffffff` | Cards, groups, nav bar, sheets |
| `surface-high` | `#1d2520` | `#e8eee7` | Inputs, tracks, secondary button |
| `border` | `#27322b` | `#d5ded4` | 1px card borders, dividers |
| `ink` | `#e7eee8` | `#14201a` | Primary text |
| `ink-muted` | `#97a59c` | `#56675c` | Captions, labels, units |
| `on-accent` | `#07210f` | `#ffffff` | Text on leaf / danger / sim fills |
| `leaf` / `leaf-soft` | `#5fd97e` / `#1b3a24` | `#1a7a3b` / `#dcf2e2` | Brand, primary action, healthy, focus ring |
| `water` / `water-soft` | `#52b4ea` / `#163245` | `#1670b0` / `#ddedf8` | Moisture, tank, pump, watering |
| `sun` / `sun-soft` | `#f4c552` / `#3d3216` | `#a87a00` / `#faefcf` | Grow light (icons only) |
| `danger` / `danger-soft` | `#ff6b5e` / `#3f1d1a` | `#b92b20` / `#fce4e1` | Tank empty, sensor fault, blocked pump |
| `warning` | `#f5a524` | `#8f5900` | Degraded but running (light sensor, offline) |
| `sim` / `sim-soft` | `#a98bfa` / `#2a2342` | `#6a46d6` / `#ece6fd` | Simulation mode only |

Colours mean a domain, not decoration: `water` is always moisture/water, `sim` is never
used outside simulation mode, `danger` only for states that block watering.

## Type, spacing, shape

- Font: **Manrope** (Google Fonts, bundled as an asset in the app; no font package
  needed). Weights 500, 600, 700, 800.
- Styles: `value-display` 44/48 800 (one hero value per screen), `title-lg` 22/28 700,
  `title-md` 16/22 600, `body` 14/20 500, `caption` 12/16 500, `label` 11/14 700 uppercase
  with 0.8px tracking. Numbers use tabular figures.
- Spacing: 4, 8, 12, 16, 20, 24 px. Screen gutter and gap between cards 16; between tiles 12;
  between settings sections 24.
- Radii: 8 (inputs), 16 (tiles, banners, settings groups), 24 (hero cards, sheets),
  full (buttons, chips, switches, segments). No shadows; separation by border and fill.
- Icons: line icons, 24px grid, 2px stroke, round caps (Lucide geometry; `tank` is custom).
  No emoji.

## Screens and components

- **Navigation:** bottom bar with Status, History, Settings. Manual watering is a button
  on Status, not a tab.
- **Status:** header (name, connection line, status chip) → alert banner (if any) →
  moisture card (ring with threshold tick, value, next action, raw mV) → 2 × 2 metric tiles
  (light, tank, last watering or pump, air pump) → 24 h trend card → sim panel (sim mode
  only) → "Water now" button.
- **Settings:** groups Appearance, Watering, Light gate, Air pump, Sensor, Device. A row
  opens a bottom sheet with a number field; field errors (local or from the API's 400
  response) replace the helper text and disable Save.
- **Manual watering:** confirmation dialog; if the pot refuses (tank empty, sensor
  fault) a second dialog offers the override with a danger button.
- The reference components (StatusChip, Button, MetricTile, AlertBanner, MoistureCard,
  TrendCard, NavBar, SettingsGroup, SettingsRow, SegmentedControl, Switch, Slider,
  NumberField, Icon) map one-to-one to Flutter widgets in their feature folders or a
  shared `lib/ui/` folder.

## Copy

- UI strings in English through Flutter localisation (German can follow without code
  changes, see `docs/conventions.md`).
- Sentence case, no exclamation marks. Say what happened and the one step that fixes it.
- Values always with unit and a space: `35 %`, `40 ml`, `30 s`, `1 482 mV`.

---
Maintenance: update when the design artifacts, themes, tokens or screen structure change.
