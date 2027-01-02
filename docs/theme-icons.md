# The icons of a theme

A theme can have icons of its own, as SVG files. They are for the toolbar, its menus, the bar at the bottom, the list of the
buildings and the windows of the game, such as the advisors. Icons that the theme does not have stay those of MOSAIC, so one icon is enough. A `.dat` can have icons only, without
colours.

## With the tool

This needs [Python](https://www.python.org/) 3.8 or later and a copy of this repository.

1. Make a folder, such as `MyTheme`. Put a `theme.txt` into it (see [themes.md](themes.md)) if you want other colours.
2. Put your `.svg` files into `MyTheme/icons`. The name of a file says which icon it replaces: `fire.svg` is the one of the fire
   brigade. The folder [icons](../icons) has all icons of MOSAIC, which are a good start.
3. Run `python tools/build_theme.py MyTheme`. It checks most of this and writes `MyTheme.dat`. The
   size, the points and the places of the shapes are checked in the game: see the log below.
4. Copy `MyTheme.dat` into the Plugins folder, restart the game and choose the theme in *MOSAIC settings*.

## With a .dat editor

Every icon is an LTEXT with the whole text of the SVG file: Type `0x2026960B`, and the Instance of the table below. Its Group is the
Instance of the theme that it belongs to. With the Group `0x8F24023E` it belongs to no theme and is there with every theme that has
no icon of its own for it, without a choice of the player.

## What an SVG may have

- A `viewBox`, best a square such as `0 0 24 24`: the icons of MOSAIC have it. They are shown 20 to 40 pixels high, so few and
  simple shapes look best.
- Filled and stroked shapes in plain colours: `path`, `rect`, `circle`, `ellipse`, `line`, `polyline`, `polygon` and groups.
- Colours as `#RGB`, `#RRGGBB`, `rgb(1, 2, 3)` or `none`. `currentColor`, which many free icons have, is the light colour below.
- No gradients, pictures, `<style>` sheets, masks or clipping. Turn texts into paths. Save as *plain SVG* in Inkscape, after
  *Clean Up Document*.
- Lines have no dashes, and their ends and corners can look a little different from a browser.
- No holes: put a shape of another colour on top.
- Up to 600 points, 300 of them in one filled shape, and 60000 characters. Every line or curve has three points. The icons of
  MOSAIC have up to 87. Nothing may be far outside of the picture.

Two colours have a meaning: `#E8EAF0` takes the colour `icon` of the theme, and when that is dark, `#3A3E48` and `#303338` become
light, for details on it. All other colours stay as they are.

The licence of an icon from somewhere else must allow that you share it.

`SC4Mosaic.log`, next to `SC4Mosaic.dll`, says how many icons were replaced, and why one could not be used. MOSAIC then shows its own.

The crosses and arrows in the new windows of MOSAIC and the person in the population panel are not icons and only follow the colours.

## Names

| Icon | Instance |
|---|---|
| `addsim` | `0xD59D0C4B` |
| `advisors` | `0x83CB4FF0` |
| `airport` | `0x96972CB0` |
| `album` | `0x64FB286C` |
| `animals` | `0xED88E86A` |
| `back` | `0x5BB421A2` |
| `boundaries` | `0xFEBDB93F` |
| `budget` | `0x39BAA088` |
| `buildingstyles` | `0xDD4E7B6F` |
| `bulldoze` | `0xC9D7D6FC` |
| `camera` | `0x9EBE984E` |
| `civic` | `0xCE861995` |
| `close` | `0x27CB3B23` |
| `collapse` | `0x5CC648DE` |
| `dataviews` | `0x20CB1431` |
| `day` | `0xE44F21FD` |
| `dayandnight` | `0x122CA040` |
| `deleteregion` | `0xD81613B6` |
| `dezone` | `0xA0EC349C` |
| `disasters` | `0xAA7E5ADF` |
| `edges` | `0x3596845D` |
| `education` | `0x90AB5B95` |
| `emergency` | `0x75463942` |
| `erode` | `0x019FB038` |
| `evict` | `0xB4FB9826` |
| `expand` | `0xF7FAAEE1` |
| `fire` | `0x8EAB16D9` |
| `fireengine` | `0x12522CC7` |
| `fireplane` | `0x2D856A19` |
| `foundcity` | `0xE4EC4030` |
| `god` | `0x481B9EFD` |
| `goto` | `0xF5A30FE6` |
| `graphs` | `0x2BF1C3DC` |
| `grid` | `0xAF871A91` |
| `health` | `0x6B98ED8F` |
| `helicopter` | `0xB38C6BF0` |
| `highway` | `0x93FF431C` |
| `home` | `0xD2C8C28E` |
| `importcity` | `0xBCD47A3B` |
| `job` | `0xDDD42FDC` |
| `labels` | `0xBDDA148A` |
| `landmark` | `0xCB872EF5` |
| `landscape` | `0x20B9B4F2` |
| `level` | `0x9B99E7DD` |
| `lower` | `0xB51D04BA` |
| `map` | `0xDFA2EFB1` |
| `menu` | `0x99E4DD3A` |
| `microphone` | `0x562B1149` |
| `mood` | `0xFB84BDFE` |
| `mysims` | `0xD23EC693` |
| `newregion` | `0x73187129` |
| `news` | `0x4BC7BC46` |
| `night` | `0xE6DE9F61` |
| `obliterate` | `0x56EBBA62` |
| `options` | `0xEF286CA5` |
| `original` | `0xA92B8B72` |
| `pause` | `0x7084D38D` |
| `people` | `0x963335EE` |
| `plants` | `0x8167E133` |
| `police` | `0xE2C119FB` |
| `policecar` | `0x15BBA1FB` |
| `polls` | `0x59B88E11` |
| `profile` | `0x4674CAEE` |
| `query` | `0xF8CE75E3` |
| `quit` | `0x47878736` |
| `rail` | `0x8BA3B8F9` |
| `raise` | `0x5EF9ED23` |
| `refresh` | `0xD4F26634` |
| `region` | `0x031AFE7D` |
| `removesign` | `0xD25B5A1C` |
| `reward` | `0x73985CDA` |
| `roads` | `0x210F9138` |
| `rotateleft` | `0x75D95587` |
| `rotateright` | `0x75A875B8` |
| `routequery` | `0x1C833DE2` |
| `satellite` | `0xBEBEACEA` |
| `save` | `0xCCFF7E48` |
| `screen` | `0x55C54C11` |
| `seaport` | `0xD9B4B287` |
| `sign` | `0x0CBC8BA4` |
| `smooth` | `0x0174F6AF` |
| `snapshot` | `0x2AA38B8D` |
| `sound` | `0x0E0D9594` |
| `speed1` | `0x1CBA5BA3` |
| `speed2` | `0x1DBA5D36` |
| `speed3` | `0x1EBA5EC9` |
| `terraform` | `0x9ACCE517` |
| `terraineffects` | `0x2CD20970` |
| `themes` | `0x76B22013` |
| `transit` | `0x0F5E0B54` |
| `udriveit` | `0x50CD4825` |
| `utilities` | `0x29E3B8D7` |
| `valley` | `0x309B1B82` |
| `waste` | `0x7F46ACB5` |
| `water` | `0x49C69A10` |
| `zones` | `0xD10AA5DC` |
| `zoomin` | `0xE7D418FD` |
| `zoomout` | `0x470A6186` |
