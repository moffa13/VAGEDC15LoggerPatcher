# VAGEDC15LoggerPatcher

Companion tool to [VAGEDC15Logger](https://github.com/moffa13/VAGEDC15Logger).

It patches a VAG EDC15 ROM dump to add the **custom KWP2000 service (`0x28`)** that the logger
relies on for fast multi-variable RAM reads. The handler is C code compiled for the C166
architecture and grafted into the ECU's KWP2000 dispatcher.

Stock ECUs work with the logger over standard KWP1281 / KWP2000, but fast logging **requires
an ECU flashed with a binary patched by this tool.**

> ⚠️ Flashing a modified binary is at your own risk. Always keep a backup of your original
> dump, and make sure you have a way to recover the ECU (bench/boot mode) before flashing.

---

## Building

The core library is pulled from the VAGEDC15Logger repository at configure time
(CMake `FetchContent`), so the only requirement is Git access to that repository.

```bash
git clone https://github.com/moffa13/VAGEDC15LoggerPatcher.git
cd VAGEDC15LoggerPatcher
cmake -S . -B build
cmake --build build
```

Same compiler requirements as the logger: **GCC 13+**, Clang 17+, or MSVC 19.29+.

To build against a local checkout of the logger instead of fetching it:

```bash
cmake -S . -B build -DFETCHCONTENT_SOURCE_DIR_VAGEDC15LOGGER=/path/to/VAGEDC15Logger
```

---

## Usage

> The command-line interface is not finalised yet.

```bash
./VAGEDC15Patch.exe <command> [options]
```

### Commands

```text
patch --rom <file> --handler <H86_file> --handler-address <hex-address> [--dry-run]
    Patch a binary file.

rom-infos --rom <file>
    Get information about a binary file, including hook location and variable addresses.

write-ecu-config <binary-file>     
    Write ecu-specific config
```

### Examples

```bash
./VAGEDC15Patch.exe patch --rom 038906019NJ.bin --handler ddli.h86 --handler-address 0x8C420
./VAGEDC15Patch.exe rom-infos --rom 038906019NJ.bin
./VAGEDC15Patch.exe write-ecu-config 038906019NJ.bin
```


### What the patch does

1. Locates the KWP2000 dispatcher in the ROM.
2. Injects the `0x28` handler into free space.
3. Hooks the dispatcher so service `0x28` is routed to the handler.
4. TODO: Corrects the checksums so the ECU accepts the modified binary.

### Supported software

| Part number | Status | Additional Info
|---|---|---|
| 038906019NJ | Tested |
| 045906019BP | Tested | Same ram addr than 019NJ, untested on ECU
| 038906019HK | Tested, working |
| 038906012FK | Tested | Program gave no error but untested on ECU

Other EDC15 software versions are untested — the dispatcher is located per
binary, so a patch on an unknown version must be checked before flashing.

There is a lot of chances that if it works on P+, VM and some different variations, it might work on all, just like multimap.

---


## Checksum

For now, the program is injected at 0xC420 in flash (0x8C420 in ECU)
Most checksum programs don't make checksum for the 0x8000-0xFFFF range so it needs to be made manually
Otherwise ECU won't respond after flashing

## Next steps

Once the patched binary is flashed, generate the ECU config with the
(`write-ecu-config`) command and start logging — see the
[VAGEDC15Logger README](https://github.com/moffa13/VAGEDC15Logger#usage).

---

## License

Private — not for redistribution.

## Author

Moffa13 — `moffa13@moffa13.com`
