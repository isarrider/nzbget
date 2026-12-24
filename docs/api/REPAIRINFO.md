## API-method `repairinfo`

### Signature
``` c++
struct repairinfo(int NZBID);
```

### Description
What the par-check of a download has found. The web-interface shows it while the download is checked and repaired. This
method exists only in the fork isarrider/nzbget.

### Arguments
- **NZBID** `(int)` - NZBID of the group.

### Return value
This method returns a structure with following fields. If a download has several sets of par2-files, they are for the set
checked last.

- **Checked** `(bool)` - `false` as long as the files are being checked, and for downloads without par-check. All other
  fields are then empty.
- **Repaired** `(bool)` - `true` if the missing blocks have been repaired.
- **BlockSizeLo**, **BlockSizeHi** `(int)` - Size of a block in bytes, low and high 32-bits of 64-bit value.
- **MissingBlocks** `(int)` - Blocks that are missing or damaged in all files.
- **RepairBlocks** `(int)` - Repair blocks in the par2-files loaded so far. A repair needs at least as many as there are
  missing blocks.
- **MoreRepairBlocks** `(int)` - Repair blocks in the par2-files that are not downloaded yet.
- **GoodFiles** `(int)` - Number of files without missing blocks.
- **DamagedFiles** `(struct[])` - All other files:
  - **Filename** `(string)`
  - **Blocks** `(int)` - Number of blocks of the file.
  - **MissingBlocks** `(int)` - How many of them are missing.
  - **States** `(string)` - The blocks in their order, run-length encoded: `120g3m40g` are 120 good blocks, 3 missing
    and 40 good ones.
