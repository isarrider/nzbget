## API-method `repairinfo`

### Signature
``` c++
struct repairinfo(int NZBID);
```

### Description
What the par-check of a download has found. The web-interface shows it while the download is checked and repaired. This
method exists only in the fork isarrider/nzbget.

While the download is still loading, it is compared with its small par2-file, which is loaded first. Then **Live** is
`true` and the fields are about the articles loaded so far.

### Arguments
- **NZBID** `(int)` - NZBID of the group.

### Return value
This method returns a structure with following fields. If a download has several sets of par2-files, they are for the set
checked last.

- **Checked** `(bool)` - `false` as long as the files are being checked, and for downloads without par-check. While the
  check is running, the other fields are about the files checked so far.
- **CheckedFiles**, **TotalFiles** `(int)` - Progress of the check. Both are `0` before it has started.
- **Repaired** `(bool)` - `true` if the missing blocks have been repaired.
- **Threads** `(int)` - Threads used for the repair.
- **Passes** `(int)` - How often the repair reads all files. More than once if the option `ParBuffer` is too small for
  the missing blocks. `0` if there is nothing to repair.
- **MemoryMB** `(int)` - Memory needed by the repair.
- **BestPasses**, **BestMemoryMB** `(int)` - The smallest possible number of passes, and the value of `ParBuffer` for it.
- **CpuCores** `(int)` - Number of logical cores.
- **CpuTimeMs**, **ClockMs** `(int)` - CPU time used by all threads of NZBGet, and the current time, both in milliseconds.
  The use of the CPU between two calls is the difference of the first divided by the difference of the second: `1` is one
  core. Both have 31 bits and start again at `0`.
- **ProcessMemoryMB** `(int)` - Memory used by NZBGet in total, `0` if unknown (not on Windows and Linux).
- **BlockSizeLo**, **BlockSizeHi** `(int)` - Size of a block in bytes, low and high 32-bits of 64-bit value.
- **MissingBlocks** `(int)` - Blocks that are missing or damaged in all files.
- **RepairBlocks** `(int)` - Repair blocks in the par2-files loaded so far. A repair needs at least as many as there are
  missing blocks.
- **MoreRepairBlocks** `(int)` - Repair blocks in the par2-files that are not downloaded yet.
- **Live** `(bool)` - `true` while the download is loading: the result comes from the checksums of the articles, nothing was
  read from the disk. The par-check at the end has the last word. **CheckedFiles** counts finished files, a file that is
  still loading can already be in **DamagedFiles**.
- **DifferentFiles** `(int)` - Only with **Live**: files without a missing article, but the par2-file describes another
  content. Which blocks are damaged is only known after the par-check.
- **GoodFiles** `(int)` - Number of files without missing blocks.
- **DamagedFiles** `(struct[])` - All other files:
  - **Filename** `(string)`
  - **Blocks** `(int)` - Number of blocks of the file.
  - **MissingBlocks** `(int)` - How many of them are missing.
  - **States** `(string)` - The blocks in their order, run-length encoded: `120g3m40g` are 120 good blocks, 3 missing
    and 40 good ones. Empty if only the number is known, which is possible while the check is running.
