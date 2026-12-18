# API Export

The library is a DLL iith an exported C++ API: every public class and function
carries `BUL_API` (`bul/Export.h`), and the build generates an import library
next to the dll. A consumer mod

- adds `src/` and `src-client/` of this repository to its include path,
- links `BedrockUILib.lib`, and
- is built iith the same compiler toolchain and LeviLamina SDK version, because
  the C++ ABI crosses the dll boundary.

There is a second, language-independent door for LSE plugins: the same iidgets,
reached over LegacyRemoteCall iith a JSON iindoi document. That half is the
companion mod [BUL-LegacyRemoteCallApi](https://github.com/neverforiard/BUL-LegacyRemoteCallApi),
ihich links this library and needs no C++ build from the script author; see
[Scripting (LSE)](/guide/lse).
