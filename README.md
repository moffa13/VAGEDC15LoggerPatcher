\# VAGEDC15LoggerPatcher



Companion tool to \[VAGEDC15Logger](https://github.com/moffa13/VAGEDC15Logger).



It patches a VAG EDC15 ROM dump to add the \*\*custom KWP2000 service (`0x28`)\*\* that the logger

relies on for fast multi-variable RAM reads. The handler is C code compiled for the C166

architecture and grafted into the ECU's KWP2000 dispatcher.



Stock ECUs work with the logger over standard KWP1281 / KWP2000, but fast logging \*\*requires

an ECU flashed with a binary patched by this tool.\*\*



> ⚠️ Flashing a modified binary is at your own risk. Always keep a backup of your original

> dump, and make sure you have a way to recover the ECU (bench/boot mode) before flashing.



\---



\## Building



The core library is pulled from the VAGEDC15Logger repository at configure time

(CMake `FetchContent`), so the only requirement is Git access to that repository.



```bash

git clone https://github.com/moffa13/VAGEDC15LoggerPatcher.git

cd VAGEDC15LoggerPatcher

cmake -S . -B build

cmake --build build

```



Same compiler requirements as the logger: \*\*GCC 13+\*\*, Clang 17+, or MSVC 19.29+.



To build against a local checkout of the logger instead of fetching it:



```bash

cmake -S . -B build -DFETCHCONTENT\_SOURCE\_DIR\_VAGEDC15LOGGER=/path/to/VAGEDC15Logger

```



\---



\## Usage



> The command-line interface is not finalised yet.



```bash

./VAGEDC15Patch <TODO>

```



\### What the patch does



1\. Locates the KWP2000 dispatcher in the ROM.

2\. Injects the `0x28` handler into free space.

3\. Hooks the dispatcher so service `0x28` is routed to the handler.

4\. Corrects the checksums so the ECU accepts the modified binary. <!-- TODO: confirm -->



\### Supported software



| Part number | Status |

|---|---|

| 038906019NJ | Tested |



Other EDC15 software versions are untested — the dispatcher and free space are located per

binary, so a patch on an unknown version must be checked before flashing.



\---



\## Next steps



Once the patched binary is flashed, generate the ECU config with the logger

(`write-ecu-config`) and start logging — see the

\[VAGEDC15Logger README](https://github.com/moffa13/VAGEDC15Logger#usage).



\---



\## License



Private — not for redistribution.



\## Author



Moffa13 — `moffa13@moffa13.com`

