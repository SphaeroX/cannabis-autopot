# StatusChip

The pot's overall state, top right of the dashboard header; exactly one per screen.

Provide `state`: `ok` (leaf), `watering` (water), `alarm` (danger), `sim` (sim), `offline` (muted). The label defaults to the state's English name; pass `children` for the localized text. Keep it to one or two words, the component sets capitals.
