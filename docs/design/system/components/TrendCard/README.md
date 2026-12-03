# TrendCard

The last 24 h of soil moisture on the dashboard, a teaser for the History tab.

Provide `series` (evenly spaced % values, oldest first), `threshold` (dashed line), `waterAt` (indices of watering events, drawn as dots under the line) and `night` (`[start, end]` as fractions of the width, the dark phase band). `muted` greys the line when the data is stale.
