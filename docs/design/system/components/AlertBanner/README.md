# AlertBanner

Full-width message under the header when something needs the user; never more than one per screen.

`kind="danger"` for states that block watering (tank empty, sensor fault): say what happened, that the pump is blocked, and the one physical step that fixes it. `kind="warning"` for degraded but running states (light sensor implausible, pot not reachable). Provide `title` (two or three words) and the body as `children`.
