# SC4-Mosaic-Interface-Framework

**MOSAIC** (*Modular Overlay System for Appearance & Interface Customization*) is a framework for user interface mods
for SimCity 4 Deluxe / Rush Hour 1.1.641, part of the Colossus Addon Mod (CAM). It is at an early stage.

## Features

- **City interface**: a toolbar and a status bar at the bottom of the screen instead of the original toolbars. The
  toolbar has the zones, roads, rails, services, god tools, views and the game menu. The status bar has the speed, date,
  demand, mayor rating, funds and population. Before a city is founded, it has the terrain tools.
- **Buildings**: one window with the buildings, networks and plants of the original menus, those of plugins too, by
  category and with a search. It finds words of the name in any order, without capitals and accents.
- **Submenus**: the window shows the submenus of the [Submenus DLL](https://github.com/memo33/submenus-dll), with their icons, and
  puts the buildings into them by the same rules. Install that mod to have them: its files contain the submenus.
- **God and emergency tools**: mountains, valleys, animals and disasters in windows of their own; the ground, signs and labels,
  police and fire engines from the toolbar.
- **Graphs and opinion polls**: the polls have a window of their own. All graphs of the game are in another one, those of
  [SC4SIM](https://github.com/CAMTeam/SC4-System-Integration-Module) and of other plugins with a *Graph Button Cell* too. The mouse shows
  the values of every month; a click on a name hides its line.
- **Data views**: a list of all data views with the legend and, if wanted, the window with the map of the city, those of
  [SC4 Data View Extensions](https://github.com/0xC0000054/sc4-data-view-extensions) and of other plugins with a *Data View Button Cell* too.
- **Small map**: terrain, water, zones and networks, and the colours of the data view that is shown. A click moves the view. The button in the toolbar hides it.
- **Budget**: taxes, departments, ordinances, loans and the deals with neighbour cities in one window. The ordinances
  that bring money and the ones that cost money are in two lists. The departments have all their lines, as in the
  original; a click on the name of one with an arrow sets the funding of each school, hospital, station or power plant.
  The departments that plugins add with
  [sc4-custom-budget-departments](https://github.com/0xC0000054/sc4-custom-budget-departments) are shown too.
  All amounts can be seen for a month or for a year. The links to the budget in the messages of the advisors open this
  window on the right page. *Original interface* in the game menu brings the original window back.
- **Query windows and dialogs**: the query windows of the game and of plugins, its questions and its simple option windows,
  in the same style. The original stays below and does the work. Lists and long texts are drawn by the game and
  shown in dark colours.
  The windows of plugins need no change for this: their texts with a tip stay texts, and large drawings without
  colours on the light background of the original windows become dark too. Other pictures stay as they are.
  Their creators can choose a colour for the title, keep their own background or keep the original window:
  [for creators](https://github.com/CAMTeam/SC4-Mosaic-Interface-Framework/blob/staging/docs/query-windows.md).
- **Advisors, news, building styles, My Sims and vehicles**: the windows of the city view are drawn in the same style over the
  original, which does the work. Only the original window of the budget stays as it is. Their buttons have the flat icons of
  MOSAIC, which a theme can replace. The headlines are at the top of the screen.
- **Moving windows**: hold a window of MOSAIC by its title. Most windows of the game can be held
  wherever there is nothing to use; the headlines stay.
- **Region view**: the same bars as in a city. The toolbar creates, loads and deletes regions, shows the names and boundaries of the
  cities, the satellite view and the transportation map, and has the photos, the settings and the game menu. The status bar has the
  name, the population, the jobs and the number of cities of the region. A click on a city shows its window.
- **Population panel**: residents by wealth, jobs, education, health, life expectancy and the age distribution. A click on
  the population opens it.

All are drawn by `SC4Mosaic.dll`. The original toolbars are hidden, not removed: *Original interface* in the game menu
of the toolbar brings them back. Tutorials point at the original
buttons: play them with the original interface.

## Installing

1. Install `SC4RenderServices.dll` 0.9.2 or later from
   [sc4-render-services](https://github.com/caspervg/sc4-render-services/releases), with its own requirements.
2. Copy `SC4Mosaic.dll` and `SC4Mosaic.ini` to the top level of the Plugins folder, not into a subfolder.
3. Copy the `SC4Mosaic_Locale_*.dat` files anywhere in Plugins. Languages: English and Italian (machine translation);
   the others show English.
4. `SC4Mosaic_Theme_Light.dat` is not needed: it is a theme to choose, see *Themes*.

`SC4Mosaic.ini` sets the size and turns the city interface, the region view or the population panel off. `SC4Mosaic.log`, next to the DLL, says what was installed.

### Themes

A theme is a `.dat` that changes the colours, the transparency, the font, the icons and the layout of MOSAIC. Copy as many as you
like into the Plugins folder, start the game and choose one in *MOSAIC settings*: in the menu of the toolbar, as god and as mayor, or
in the toolbar of the region view. It changes at once, and the choice is kept in `SC4Mosaic_Choices.ini`, next to the DLL.
The same window has the *Position of the bars*: as the theme, at the top or at the bottom. Choose *Top* when the game runs in a window
without borders and the taskbar of Windows lies over it: then the map goes to the top too, and the windows that
open at the lower edge leave the space of the taskbar free. A dialog, or a window that you have moved, can still be there.

Without the city interface or the region view of MOSAIC (`SC4Mosaic.ini`) the settings are not there either. `SC4Mosaic_Theme_Light.dat` is an
example. [How to make a theme](https://github.com/CAMTeam/SC4-Mosaic-Interface-Framework/blob/staging/docs/themes.md), and
[icons for it](https://github.com/CAMTeam/SC4-Mosaic-Interface-Framework/blob/staging/docs/theme-icons.md).

## Building

The data needs Python 3.8 or later, no other packages. `python tools/build_dat.py` builds every package from its sources
into `build/`. A package is a folder with one subfolder per entry type; every entry is a file with a matching `.TGI` file (Type, Group
and Instance in hexadecimal, one per line).

The DLL needs Visual Studio 2022, Python and the submodules (`git submodule update --init --recursive`):

```sh
cmake -S . -B build/dll -A Win32
cmake --build build/dll --config Release --target SC4Mosaic
```

`tests/preview.cpp` draws the windows into pictures without the game.

The colours of the windows are in the palette of `src/core/Theme.h`, and `tests/test_palette.py` checks that no window has its own.
Only the coloured parts of the icons and what follows the game, such as zones and graphs, have other ones.

The icons are the SVG files of `icons/`; `src/icons/IconSet.h` says what they may use. The build puts them into the DLL.

## Contributing

Work goes into `staging`, the default branch; `master` only receives `staging` for releases. Contributors and coding
agents follow [`AGENTS.md`](AGENTS.md). The workflows in `.github/workflows`:

- `build.yml` builds the DLL and every package; `tests.yml` runs the tests;
- `pr-checks.yml` checks the description, commits and files of every pull request into `staging`;
- `release.yml` runs for a `vMAJOR.MINOR.PATCH` tag on a commit of `master` that matches `VERSION`, builds and attests
  the zip with [sc4-dll-actions](https://github.com/memo33/sc4-dll-actions) and leaves it in a draft release;
- `sc4pac.yml` updates the [sc4pac](https://memo33.github.io/sc4pac/) channel when a release is published. It is off
  until the repository variable `SC4PAC_ASSET_ID` and the secret `SC4PAC_FORK_TOKEN` (environment `sc4pac`) are set.

Anyone can check a download:

```sh
gh attestation verify SC4-Mosaic-v0.1.0.zip --repo CAMTeam/SC4-Mosaic-Interface-Framework \
  --deny-self-hosted-runners --signer-repo memo33/sc4-dll-actions \
  --signer-digest c7aa3d2d748a9bd52a573a79f1f6ba78dde6f25f
```

## License

[GNU Lesser General Public License v2.1](LICENSE). SimCity 4 and its original files belong to Electronic Arts and are not
included.
`SC4Mosaic.dll` contains code of [gzcom-dll](https://github.com/SC4SDK/gzcom-dll) and
[sc4-render-services](https://github.com/caspervg/sc4-render-services), both LGPL 2.1, and of
[NanoSVG](https://github.com/memononen/nanosvg) (zlib licence).

The submenus follow the format and the rules of the [Submenus DLL](https://github.com/memo33/submenus-dll) by memo33 (LGPL 3.0).
MOSAIC has its own code for them.
