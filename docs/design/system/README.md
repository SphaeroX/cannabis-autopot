The app for the self-watering cannabis pot: one plant, one pot, one owner. It is checked in passing (is the plant fine, is the tank empty) and opened properly to tune settings or run the simulation. Every screen answers "does the plant need me?" first.

## Content fundamentals

- English UI strings (Flutter localisation adds German later). Sentence case, no exclamation marks, no emoji.
- Say what the pot does and what the user should do: "Refill the tank, then press the refill button on the pot." Not "Error 3".
- Values always carry units with a space: `35 %`, `40 ml`, `30 s`, `1 482 mV`, `5 / 25 min`. Relative times for events ("6 h ago"), clock times for the light schedule ("22:00").
- Name things the way the owner sees them: tank, pump, light, refill button. Firmware terms (TankEmpty, light gate) appear only where the owner configures them.

## Visual foundations

- **Two themes, dark first.** `dark` is the grow-tent look; `light` mirrors it. The app follows the phone unless the user picks a theme under Settings › Appearance (SegmentedControl: System / Light / Dark). Every colour comes from a token; nothing is set for one theme only.
- **Colour means a domain, not decoration.** `water` = moisture, tank, pump, watering. `sun` = grow light (icon only). `leaf` = brand, primary action, healthy. `sim` = simulation mode and nothing else. `danger` = blocks watering. `warning` = degraded but running. Fills use the `-soft` partner with the strong colour as text or icon.
- **Surfaces:** `canvas` behind, `surface` cards with a 1px `border`, `surface-high` for tracks and inputs. No shadows; separation is by border and fill.
- **Type:** Manrope only. `value-display` once per screen for the hero reading; `title-lg` screen titles and tile values; `title-md` card titles, buttons and row values; `body` labels; `caption` context; `label` uppercase section and tile labels. Numbers use tabular figures.
- **Spacing:** 16px side gutter and gap between cards (`space-4`), 12px between tiles (`space-3`), 24px between settings sections (`space-6`).
- **Radii:** `radius-lg` hero cards and sheets, `radius-md` tiles, banners and settings groups, `radius-sm` inputs, `radius-full` buttons, chips, switches and segments.
- **Focus:** a solid 2px `leaf` outline, offset 2px, on every interactive element.
- **States:** offline greys values (opacity .45) and the trend line; disabled buttons sit at 40 % opacity.

## Screens

- **Status (dashboard):** header (name, connection line, StatusChip) → AlertBanner if any → MoistureCard → 2 × 2 MetricTiles (light, tank, last watering or pump, air pump) → TrendCard → sim panel in sim mode → "Water now" Button → NavBar.
- **Settings:** SettingsGroups Appearance, Watering, Light gate, Air pump, Sensor, Device. Tapping a row opens a bottom sheet with a NumberField and Cancel / Save.
- Manual watering asks for confirmation; if the pot refuses (tank empty, sensor fault) a second dialog offers the override with a `danger` button.

## Using the components

The bundle sets `window.Autopot` (React 18). On a page or Design canvas load, in order: `tokens.css`, `components/bundle.css` (it pulls Manrope from Google Fonts), then `components/bundle.js`. Put `data-theme="dark"` or `data-theme="light"` on the screen's root element to pick the theme; without it the dark values apply.

## Iconography

Line icons on a 24px grid, 2px stroke, round caps and joins, `currentColor` (Icon component). Geometry follows Lucide; `tank` is drawn for this project. Sizes: 24 default, 22 nav, 20 buttons, 18 tile bubbles, 14 inline with captions. No filled icons, no emoji. There is no logo yet: the app name is set in `title-lg`.
