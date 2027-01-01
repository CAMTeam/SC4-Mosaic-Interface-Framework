# SC4-Mosaic-Interface-Framework

**MOSAIC** (*Modular Overlay System for Appearance & Interface Customization*) is a framework for user interface mods
for SimCity 4 Deluxe / Rush Hour 1.1.641, part of the Colossus Addon Mod (CAM). It is at an early stage.

## Features

- **Population panel** (`SC4Mosaic.dll`): a dark, translucent window over the city with residents by wealth, jobs,
  education, health, life expectancy and the age distribution. A button opens and closes it. It has not been tested in
  the game yet. The game's own windows are not changed.

## Installing

1. Install `SC4RenderServices.dll` 0.9.2 or later from
   [sc4-render-services](https://github.com/caspervg/sc4-render-services/releases), with its own requirements.
2. Copy `SC4Mosaic.dll` and `SC4Mosaic.ini` to the top level of the Plugins folder, not into a subfolder.
3. Copy the `SC4Mosaic_Locale_*.dat` files anywhere in Plugins. Languages: English and Italian (machine translation);
   the others show English.

`SC4Mosaic.ini` sets the size and turns the panel off. `SC4Mosaic.log`, next to the DLL, says what was installed.

## Building

The data needs Python 3.8 or later, no other packages. `python tools/build_dat.py` builds every package from its sources
into `build/`. A package is a folder with one subfolder per entry type; every entry is a file with a matching `.TGI` file (Type, Group
and Instance in hexadecimal, one per line).

The DLL needs Visual Studio 2022 and the submodules (`git submodule update --init --recursive`):

```sh
cmake -S . -B build/dll -A Win32
cmake --build build/dll --config Release --target SC4Mosaic
```

`tests/preview.cpp` draws the panel into a picture without the game.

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
[sc4-render-services](https://github.com/caspervg/sc4-render-services), both LGPL 2.1.
