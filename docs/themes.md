# How to make a theme

This is about the colours, the font and the layout. [theme-icons.md](theme-icons.md) is about the icons.

A theme is one text in a `.dat`. No code and no tools other than a `.dat` editor such as *Reader* are needed.

1. Copy `SC4Mosaic_Theme_Light.dat` and give the copy a name of your own.
2. Open it in the editor and open its only entry (LTEXT, Type `0x2026960B`, Group `0xDFA10FE8`).
   **Keep the Type and the Group**: MOSAIC finds the theme by them. **Give it a random Instance of its own**, and keep that in later
   versions. When two themes have the same Instance, the player sees only the one that the game loads last.
3. Change the text, also the `name`, which the player sees in the list. Save, and put the file into the Plugins folder.
4. Start the game and choose the theme: *MOSAIC settings* in the menu of the toolbar, or in the toolbar of the region view.
   The choice works at once and stays. Only a new or changed file needs a restart.

The tool of [theme-icons.md](theme-icons.md) makes the `.dat` from a text file, with an Instance that comes from the `name`.

`SC4Mosaic.log`, next to `SC4Mosaic.dll`, says which themes were found and lists the lines with a mistake. A mistake only affects
its own line.

## The text

One value in a line. Lines that begin with `;` are notes. Leave out what you do not want to change. This is a whole theme:

```
name = Orange
accent = #FF8800
```

A colour is `#RRGGBB`. Two more digits say how solid it is, from `00` (not seen) to `FF` (nothing shines through): `#121316E8`.
Without them it stays as solid as in MOSAIC. A note needs a line of its own, and short forms such as `#F80` are not read.

| Name | What it colours | MOSAIC |
|---|---|---|
| `panel` | the ground of windows, bars and menus | `#121316E8` |
| `status` | the ground of the bar at the bottom | `#0C0D0FEC` |
| `header` | the title of a window, and tips | `#22242AF4` |
| `card` | buttons, fields and rows in a window | `#FFFFFF0C` |
| `edge` | the frame of windows and buttons | `#60626A78` |
| `line` | lines between rows, the ground of bars and sliders | `#FFFFFF24` |
| `strong` | titles and values | `#FFFFFF` |
| `text` | other texts | `#CED0D6` |
| `quiet` | notes, and what cannot be used | `#9699A1` |
| `accent` | what is chosen or can be moved, names of windows | `#68C4EC` |
| `open` | a button that is down or has its menu open | the accent, `46` |
| `folder` | a card that opens more cards | the accent, `22` |
| `hover` | the thing below the mouse | `#FFFFFF28` |
| `icon` | the light parts of the icons, always solid | `#E8EAF0` |
| `good`, `bad` | income and expenses, values that rise and fall | `#70D682`, `#FF8A7C` |
| `score-low`, `score-middle`, `score-high` | the bars of the opinion polls | `#E85C4F`, `#EDC757`, `#70D17D` |
| `demand-r`, `demand-c`, `demand-i` | the demand in the bar at the bottom | `#60C854`, `#5C94F0`, `#E8C840` |
| `age-children`, `age-teens`, `age-adults`, `age-seniors` | the ages in the population panel | `#4092D0`, `#96C8E8`, `#60BA4A`, `#ACB84A` |

`font` is the name of a font file of Windows, from `C:\Windows\Fonts`, such as `verdana.ttf`. When the player does not have it,
or when it cannot be used, MOSAIC uses Segoe UI. `name` is for the list in the game.

## The layout

A theme can also say where things are. What it leaves out stays where MOSAIC has it, the first value of each row.

| Name | What it moves | Values |
|---|---|---|
| `status-bar` | the bar with the date, the demand and the funds | `bottom`, `top` |
| `toolbar` | the buttons of the tools | `bottom`, `bottom-left`, `bottom-right`, `top`, `top-left`, `top-right` |
| `map` | the small map | `bottom-right`, `top-left`, `top-right` |
| `population` | the population panel, until the player moves it. The data views are at the other side | `left`, `right` |

```
name = Everything at the top
status-bar = top
toolbar = top-left
population = right
```

The rest follows by itself: the menu of a tool, the budget, the graphs and the buildings open beside the toolbar, and the headlines go
to the edge without it. Windows of the game move out of the way of the bars. The map cannot be at the bottom left, because the game
opens windows of its own there. On a screen that is narrower than the toolbar, its left and right make no
difference. The bars of the region view follow too.

The player can put the bars and the map at the top or at the bottom in *MOSAIC settings*. Then only the sides are those of the theme, but a map at the bottom is
always at the right.

## Good to know

- Windows that MOSAIC draws over an original one are never transparent: query windows, dialogs, advisors, news and others.
- On a light `panel` the lists, texts and graphs of the game become dark by themselves. Choose dark colours for `strong`, `text`,
  `quiet` and `icon`.
- The colours of the zones, of the data views and of the graphs belong to the game. A theme can also have
  [icons of its own](theme-icons.md).
