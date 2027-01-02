# Query windows of plugins

MOSAIC draws the query windows of plugins in its own style. The original window stays below and does the work, so nothing has to be
changed and nothing depends on MOSAIC. This page says what becomes of a window, and how its creator can choose.

## Your choice: one hidden text

Add a text to the UI script of your window that is not visible, with a caption for MOSAIC. Without MOSAIC the player never sees it.
Copy this line into the `CHILDREN` of the window, beside its other controls:

```
<LEGACY clsid=GZWinText iid=IGZWinText area=(0,0,1,1) fillcolor=(0,0,0) caption="mosaic: header=2A6FB0" winflag_visible=no winflag_enabled=no winflag_moveable=no winflag_sizeable=no winflag_sortable=no winflag_pbuff=no winflag_pbufftrans=yes winflag_pbufferase=yes winflag_pbuffvid=no winflag_alphablend=no winflag_acceptfocus=no winflag_mousetrans=no winflag_ignoremouse=yes font=GenBodyMedium align=lefttop notify=no wrapped=no opaque=no forecolor=(0,0,0) bkgcolor=(0,0,0) gutters=(0,0) textoffsets=(0,0) >
```

| In the caption | What MOSAIC does |
|---|---|
| `header=2A6FB0` | fills the band behind the title with this colour, for example one for each type of building. The title becomes white or black, whichever can be read. A window without a title shows nothing of it. Write six digits without `#`: the game uses it for values in captions. |
| `background=own` | keeps the pictures, rectangles and lines behind the controls, and the colours of your texts. For windows with a design of their own. |
| `window=original` | leaves the window to the game: the player sees the original. Other choices beside it do nothing. |

Several are possible, with a semicolon between them: `mosaic: header=2A6FB0; background=own`. MOSAIC writes to `SC4Mosaic.log` what it
does not know, and when it cannot keep a background.

With `background=own`:

- texts are drawn by MOSAIC with its font, which is wider than that of the game: leave some room;
- buttons and sliders are those of MOSAIC, on a ground that hides the picture. Check boxes have the colour of their text;
- pictures, filled windows (`fill=yes`) and rectangles together must cover more than half of the window, and no picture may be larger
  than 1024 by 1024 pixels. Otherwise the window looks as without `background=own`, so that its texts can be read;
- pictures become larger with the other windows on a large screen;
- a band for the title is only drawn together with `header`.

## Without it

| In the script | In MOSAIC |
|---|---|
| A text or field at the top: less than 20 pixels from the edge and 22 to 40 high | the title, with a band behind it |
| Texts up to 26 pixels high | rows with a line below. Names at the left, values aligned to the right |
| Colours of texts | light. Strong red and green stay red and green |
| A button (`GZWinBtn`, `style=standard`) with `fill=no` and without an image | a text with its tip |
| Other buttons, `style=radiocheck` | flat buttons and check boxes |
| A picture over more than half of the window, or with controls inside it | not shown: do not draw texts into it |
| Other pictures | as they are. Large drawings without colours on (222, 232, 227), the ground of the original windows, become dark |
| `GZWinFlatRect` | not shown |
| Lists and pages of text | drawn by the game and made dark. They, or the window around them, need `winflag_pbuff=yes`; else the player sees the original |
