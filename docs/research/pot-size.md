# Research: Pot Size and Root Development

> When to read: before changing soil volume, pot proportions or tank size.

Status: 2026-11-07. Decision: **~3 L soil, legacy proportions kept** (see `docs/hardware.md`).

## Findings

- **Root-zone volume limits growth.** A meta-analysis of 65 pot-size studies across many
  species found that root restriction is a key driver of plant growth in containers;
  larger pots give more biomass on average ([Poorter et al., "Pot size matters"][poorter]).
- **No controlled cannabis pot-size trial was found.** The figures below come from grower
  and retailer sources, not peer-reviewed trials ([Bio365][bio365], [Lighthouse Genetics][lighthouse]).
- **Typical grower recommendations:**
  - Autoflower indoors: 7–11 L (≈ 2–3 gal) ([GrowDiaries][growdiaries], [ILGM][ilgm]).
  - Large or photoperiod plants: 15–20 L and up ([FloraFlex][floraflex]).
  - Bigger pots hold more wet substrate, so overwatering risk rises with pot size.
- **Fabric/air pots** are often recommended for root aeration. This project is 3D-printed and
  instead relies on a 30+ mm air gap and a clay-pebble drainage layer.

## Implication for this project

- The legacy design had 1.9 L soil (≈ 1.6 L substrate after drainage). That is well below
  the usual recommendation.
- The user deliberately chose a **small plant** (2–4 L class) with the legacy proportions,
  scaled to **~3 L soil**. Expect a smaller plant and more frequent watering cycles.
  The tank grows with the pot (~1.6 L).
- **Water budget estimate (not measured):** a small flowering plant can take 0.3–1 L/day.
  A 1.6 L tank lasts a few days in flower. The "tank empty" alarm is a normal operating event.
- Pot height matters for drainage: taller pots have a smaller saturated fraction at the
  bottom (perched water table). Keep the soil container at least as tall as it is wide.

## Sources

[poorter]: https://www.researchgate.net/publication/236645802_Pot_size_matters_a_meta-analysis_of_the_effects_of_rooting_volume_on_plant_growth
[bio365]: https://bio365.com/cannabis-cultivation-myths-bigger-is-better-when-it-comes-to-container-size/
[lighthouse]: https://lighthousegenetics.com/cannabis-pot-size/
[growdiaries]: https://growdiaries.com/journal/best-container-sizes-for-autoflowering-cannabis
[ilgm]: https://ilovegrowingmarijuana.com/growing/autoflower-pot-size
[floraflex]: https://floraflex.com/EU/blog/post/selecting-the-right-container-size-for-maximum-cannabis-yields

---
Maintenance: update when new evidence or a measured water budget is available.
