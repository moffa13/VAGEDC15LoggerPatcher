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

Same compiler requirements as the logger: **GCC 13+**, **Clang 17+** or **MSVC 19.29+**.

To build against local checkouts instead of fetching them (each option can be used on its own):
 
```bash
cmake -S . -B build \
    -DFETCHCONTENT_SOURCE_DIR_VAGEDC15LIB=/path/to/VAGEDC15Lib \
    -DFETCHCONTENT_SOURCE_DIR_VAGEDC15CHECKSUM=/path/to/VAGEDC15Checksum
```

---

## Usage

> The command-line interface is not finalized yet.

```bash
./VAGEDC15Patch.exe <command> [options]
```

### Commands

```text
patch --rom <file> --handler <H86_file> --handler-address <hex-address> --var-buffer-addr <hex-address> [--dry-run] [--no-checksum]
    Patch a binary file. The checksum is corrected unless --no-checksum is given.

rom-infos --rom <file>
    Get information about a binary file (hook location, variable addresses, ...).

checksum <binary-file> [--out <file>]
    Calculate the checksum of an EDC15 file. With --out, write the corrected file to <file>.

write-ecu-config <binary-file>
    Write the ECU-specific config used by the logger.
```

### Examples

```bash
./VAGEDC15Patch.exe patch --rom 038906019NJ.bin --handler ddli.h86 --handler-address 0x8C420 --var-buffer-addr 0xD6E0
./VAGEDC15Patch.exe rom-infos --rom 038906019NJ.bin
./VAGEDC15Patch.exe checksum 038906019NJ.bin --out 038906019NJ.cs.bin
./VAGEDC15Patch.exe write-ecu-config 038906019NJ.bin
```

### Choosing `--var-buffer-addr`

The handler stores the list of variables to log in a RAM buffer. `--var-buffer-addr` sets
where this buffer lives, and **it must point to a RAM range that the stock software never
uses**. If it overlaps a variable used by the ECU, the ECU will behave unpredictably or crash.

There is no universal address: it depends on the software version. To find a free range,
load the ROM in a disassembler (IDA, Ghidra, ...) and look for a RAM area with **no
references** (no reads or writes anywhere in the code). The value in the example (`0xD6E0`)
is only valid for 038906019NJ.

The free range must be large enough for everything you plan to log. The buffer holds one
16-bit word for the variable count, then one 16-bit address per variable, so it needs
`2 + 2 × N` bytes for `N` variables. The handler accepts at most 29 variables per request
(58 bytes of addresses), so **60 bytes** covers the maximum. Keep some margin if you can.

### What the patch does

1. Locates the KWP2000 dispatcher in the ROM.
2. Injects the `0x28` handler into free space.
3. Hooks the dispatcher so service `0x28` is routed to the handler.
4. Corrects the checksums so the ECU accepts the modified binary (skipped with `--no-checksum`).

### Supported software

| Part number | Status | Additional Info |
|---|---|---|
| 038906019NJ | Tested, working | |
| 045906019BP | Tested | Same ram addr as 019NJ, untested on ECU |
| 038906019HK | Tested, working | |
| 038906012FK | Tested | Program gave no error but untested on ECU |
|  038906012H | Tested | Working, buffer address 0xD180 |

Other EDC15 software versions are untested. The dispatcher is located per binary, so a patch
on an unknown version must be checked before flashing.

Since it works on P+, VM and several other variants, there is a good chance it works on all
of them, just like EDC15Multimap does.

---

## Checksum

In the example above, the handler is injected at `0xC420` in the file (`0x8C420` in the ECU).
Most checksum tools do not correct the `0x8000`–`0xFFFF` range, so the ECU will not respond
after flashing if you rely on them.

The `patch` command corrects the checksums by default. If you patched with `--no-checksum`,
or modified the file afterwards, run the `checksum` command with `--out` before flashing.

## Next steps

Once the patched binary is flashed, generate the ECU config with the `write-ecu-config`
command and start logging. See the
[VAGEDC15Logger README](https://github.com/moffa13/VAGEDC15Logger#usage).

---

## License

GNU General Public License v3.0

## Author

Moffa13 — `moffa13@moffa13.com`