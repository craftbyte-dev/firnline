# Changes

## 0.2.0

- `wet` finds liquid water, the wetting front and capillary barriers, and `stability` now weighs
  wet snow in an isothermal pack.
- Cold content in energy and refreezing meltwater, from `temperature`, `wet` and heat runs.
- Path files may give `mu` and `md` for each segment of a PCM run.
- Station records drop snow height spikes, report gaps, show settlement and write JSON.
- The chart draws the ram profile, interfaces with five or more lemons and a grain legend.
- `ram` marks steps that disagree with hand hardness, and `check` reports them.
- Sky, precipitation and wind at the pit; ram profiles in CAAML.
- JSON for `tests`, `lemons`, `skier`, `settle`, `thermal`, `ram` and `track`.

## 0.1.0

- Pit files with site, layers, temperatures, stability tests and ram profiles, measured from the
  ground or the surface, in metric or imperial units.
- Load, test ratings, lemons, skier stability, heat conduction, settlement, one stability
  rating, weak layer tracking and avalanche size.
- Station summaries, alpha-beta runout and the PCM speed model.
- Text, CSV, JSON, SVG and CAAML output.
