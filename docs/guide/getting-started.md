# Getting started

BedrockUILib is [LeviLamina](https://github.com/LiteLDev/LeviLamina\)'s client UI library.

## Development Requirements

- Windows x64, Minecraft Bedrock GDK client (1.26.60.x) via LeviLauncher.
- [xmake](https://xmake.io) with clang-cl, C++20.
- LeviLamina client 26.60.x.

## Build

```bash
xmake f -y -p windows -a x64 -m release --target_type=client
xmake build BedrockUILib
```

The mod is written to `bin/BedrockUILib/`.

## Test

```bash
xmake f -y -p windows -a x64 -m debug --tests=y --target_type=client
xmake build BedrockUILibTests
xmake run BedrockUILibTests
```

The project rules are in
[CONTRIBUTING.md](https://github.com/neverforward/BedrockUILib/blob/main/CONTRIBUTING.md).

## Demo

```bash
xmake f -y -p windows -a x64 -m debug --tests=y --target_type=client
xmake build BedrockUILib
```

Copy `bin/BedrockUILib/` into `<instance>/mods/BedrockUILib/`, launch, then:

- **F6** Open Demo page

## API export

The library is a DLL with an exported C++ API (`bul/Export.h`): a consumer mod
includes `src/` and `src-client/`, links `BedrockUILib.lib` next to the built
dll, and is built with the same compiler toolchain and LeviLamina SDK version,
because the C++ ABI crosses the dll boundary. See
[API export](/components/api-export) for the details.

## Documentation map

| Document                                            | What it answers                                                                                                       |
| --------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------- |
| [Components](/components/)                          | The widget kit: layout, fields, every control, the style layers and the declarative spec tree.                        |
| [Scripting (LSE)](/guide/lse)                       | The same widgets from a JavaScript, Lua or Python plugin: the JSON window document, events and commands.              |
| [Architecture](/architecture)                       | The module map, the input/cursor/text constraints and what is unit-tested versus verified in game.                    |

## License

MIT (see [LICENSE](https://github.com/neverforward/BedrockUILib/blob/main/LICENSE)).
