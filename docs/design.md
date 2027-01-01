# Design

Canopy looks like its name: a rainforest's roof of leaves, seen from below. Leaves are the only ornament. Everything else is plain, quiet and legible.

## Logo

`branding/leaf.svg` is a single wide leaf, arched like a canopy. It has two blades, the upper one in the light and the lower one in the shade. The gap between them is the midrib, and the point is the drip tip that lets rain run off.

`branding/leaf-white.svg` is the same in one colour, for where there is only one or where the background is a photo or a strong colour.

- Leave a quarter of its width free on every side. The files already have half of that.
- Do not use it below 16 pixels, and use the white one below 24.
- Do not turn or mirror it, outline it, give it a shadow, or change its colours. On light backgrounds use the green one.
- The name next to it is written "Canopy" in Open Sans SemiBold, never in capitals.

## Colours

| Name | Colour | Use |
| --- | --- | --- |
| Sunlit | `#45D65F` | Highlights and progress on dark backgrounds |
| Leaf | `#22B455` | The green of Canopy: large areas and pictures |
| Blade | `#15843F` | Buttons, links and selections. White text is legible on it, as it is on light backgrounds |
| Understory | `#035C31` | Shade, and headings on light backgrounds |
| Night | `#04140C` | Dark backgrounds |
| Mist | `#F1F8F2` | Light backgrounds |

Green is for what can be used or is selected, not for text in general. Text is Night on Mist, or Mist on Night. Warnings and errors keep the yellow and red that people know.

## Type

Open Sans for everything, and Noto Sans Mono for code and terminals. Both are under the SIL Open Font License.

## Shapes

Corners are rounded by 8 pixels, and by more for larger areas. Lines are thin. Surfaces over the wallpaper are slightly translucent, like a leaf against the light, as long as text on them stays legible.

## Wallpaper

`branding/wallpaper.py` draws the wallpaper as an SVG, and with `--dark` the version behind the boot menu. Each species follows the logo: two blades along a curved midrib, one brighter than the other. Leaves grow from plants, in layers that get brighter towards the viewer, and all share one light from above. To change the picture, change `PLANTS`. Single leaves that do not belong to a plant look out of place.

## Where it is used

| Place | Source |
| --- | --- |
| Boot menu | `packages/bootloader/theme.txt`, and `packages/bootloader/build.sh` for its pictures and fonts |
| Desktop | `packages/recipes/cosmic/canopy-theme` |
| fastfetch | `patches/fastfetch` |
| Kernel, while starting | `packages/kernel/build.sh`, with the white logo |
