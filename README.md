# Input Buffer (Geode mod)

For Geometry Dash 2.2091 and Geode 6.1.0.

## Build on your PC

1. Install the Geode CLI and SDK: https://docs.geode-sdk.org/getting-started/
2. In this folder, run `geode build`.
3. The CLI installs the `.geode` file into your game if a profile is set up.

## Build without installing anything

Push this folder to a GitHub repository. The workflow in `.github/workflows/build.yml`
builds every platform. Download "Build Output" from the Actions tab and put the
`.geode` file in your `geode/mods` folder.

## Before you change the ID

Replace `yourname` and `YourName` in `mod.json`.

## Test checklist

In the editor or practice mode, with the window set to 200 ms so it is obvious:

- [ ] Cube: tap just before landing. It should jump on landing.
- [ ] Orb: tap just before touching it. It should activate.
- [ ] Robot: a short tap still gives a short jump.
- [ ] Ship / wave: controls feel unchanged.
- [ ] Die right after a mid-air tap: the next attempt does not start holding jump.
- [ ] 2-player level: each side buffers on its own.
