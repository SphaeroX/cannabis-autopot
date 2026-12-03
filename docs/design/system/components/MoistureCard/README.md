# MoistureCard

The dashboard's hero: soil moisture as a ring plus the big number; always the first card.

Provide `value` (0–100 %), `threshold` (the "water below" setting, drawn as a tick on the ring), `note` (what the controller does next) and `raw` (mV, so the user can compare with calibration). `tone` colours ring and icon: `water` normally, `danger` in TankEmpty, `sim` in simulation, `muted` when offline; `noteTone` colours the note the same way.
