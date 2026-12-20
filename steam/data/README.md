# Win32 game records

The game shares two blocks of packed records with its C++ adapters. Offsets in the text files are hexadecimal byte offsets within a block. All pointer fields are four bytes, including fields that are not aligned. The files are build inputs and do not ship with the player.

- `constants.bin` contains read-only tables and constants. `globals.bin` initializes mutable state. The remaining state is zero-initialized.
- `records.txt` gives the block, offset and external name for a C++ declaration. Multiple names may refer to overlapping parts of a record.
- `fields.txt` gives the block, field offset, link target and byte offset into the target. Keep the four bytes at each pointer field zero in the input. Sort fields by offset within each block. Function targets use the exact decorated MSVC name and a zero offset.
- `callbacks.txt` maps sorted legacy call identifiers to link symbols. This index serves adapters that receive a numeric identifier. Vtables already contain linked pointers. New C++ calls do not need entries.
- `windows.res` is a standard Win32 resource file with artwork, strings and dialogs. The five preferences dialogs are maintained separately in `../preferences.rc`.

The data compiler emits one ordinary COFF object with read-only and writable data. It has no entry point or executable section. Use the linker map to inspect the final location of a record. Preserve the initializer order at the start of the state block.
