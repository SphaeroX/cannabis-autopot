# NumberField

Number input with its unit, used in the edit sheet for every numeric setting.

Provide `label`, `value`, `unit` and `helper` (the allowed range, e.g. "Allowed 5–60 s."). On a local or server validation error pass `error` instead: it replaces the helper, turns the field danger and Save stays disabled. Ranges match the firmware's config validation.
