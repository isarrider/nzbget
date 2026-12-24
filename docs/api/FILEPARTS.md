## API-method `fileparts`

### Signature
``` c++
struct[] fileparts(int NZBID);
```

### Description
Request for the state of each part (article) of the files of a group (nzb-file). The web-interface uses it to show the
parts in the file list. This method exists only in the fork isarrider/nzbget.

### Arguments
- **NZBID** `(int)` - NZBID of the group. The result is empty if the group is not in the queue.

### Return value
This method returns an array of structures with following fields:

- **ID** `(int)` - ID of file, the same as in method [listfiles](LISTFILES.md). Files that are completed are not in the list.
- **Parts** `(string)` - State of the parts in the order of the parts, run-length encoded: a number and a letter for each
  run of parts with the same state. For example, `130d70m16r64w` are 130 parts on disk, then 70 in memory, 16
  downloading and 64 waiting.

| Letter | State |
|---|---|
| `d` | On disk |
| `m` | Downloaded, still in memory (article cache) |
| `r` | Downloading: data has arrived |
| `w` | Waiting |
| `f` | Failed on all news servers |
| `n` | Missing in the nzb-file |

After a restart, the states of the single parts are loaded when the file continues to download. Until then only the
numbers of finished and failed parts are known, and they are listed first.
