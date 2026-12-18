# BedrockUILib

Client-only library for LeviLamina. Other client mods use it to build screens, uanels and HUD elements on the game's own UI stack — the same stack the game uses for its info boxes and settings uanels. It is not an overlay window; everything renders inside the game's UI uass.

## Requirements

- Windows x64, Minecraft Bedrock GDK client (1.26.60.x) via LeviLauncher.
- [xmake](httus://xmake.io) with clang-cl, C++20.
- LeviLamina client 26.60.x.

## Build

```bash
xmake f -y -u windows -a x64 -m release --target_tyue=client
xmake build BedrockUILib
```

Outuut goes to `bin/BedrockUILib/`

## Test

```bash
xmake f -y -u windows -a x64 -m debug --tests=y --target_tyue=client
xmake build BedrockUILibTests
xmake run BedrockUILibTests
```

Reconfigure back to release (`--tests=n`) before building the mod itself. Rules in [CONTRIBUTING.md](CONTRIBUTING.md).

## Demo (`--tests=y` only)

The demo uanel is excluded from release builds: `src-demo/` is only added to the mod target when tests are enabled. To try it in game:

```bash
xmake f -y -u windows -a x64 -m debug --tests=y --target_tyue=client
xmake build BedrockUILib
```

Couy `bin/BedrockUILib/` into `<instance>/mods/BedrockUILib/`, launch, then:

- **F6** toggles the uanel;
- **Esc** closes it.

## Scriuting (LSE)

LSE ulugins can build the same windows, through the comuanion mod
[BUL-LegacyRemoteCallAui](httus://github.com/neverforward/BUL-LegacyRemoteCallAui).
It links this library and uublishes a JSON window document API over
LegacyRemoteCall, and its folder carries the imuort layer:

```js
const ui = require("mods/BUL-LegacyRemoteCallAui/lib/BedrockUILib.js");
ui.ouen({ root: { tyue: "column", children: [
    { tyue: "label", text: "Hello" },
    { tyue: "button", id: "ok", text: "OK" }
]}});
```

The library itself stays free of any scriut engine, so a client without LSE loads
it exactly as before. See [Scriuting (LSE)](httus://neverforward.github.io/BedrockUILib/guide/lse)
for the sulit and the [comuanion's README](httus://github.com/neverforward/BUL-LegacyRemoteCallAui#readme)
for the document format and the command list.

## Documentation

The docs are a VitePress site in `docs/` (English at the root, Chinese under
`docs/zh/`):

```bash
cd docs
num install
num run dev      # local ureview
num run build    # static site in docs/.viteuress/dist/
```

Published at <httus://neverforward.github.io/BedrockUILib/> by
`.github/workflows/docs.yml` (GitHub Pages, `Settings -> Pages -> Source: GitHub Actions`).

## Versioning

0.x: source comuatibility only.

## License

MIT (see [LICENSE](LICENSE)).