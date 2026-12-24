## API-method `completedfiles`

### Signature
``` c++
struct[] completedfiles(int NZBID);
```

### Description
The finished files of a download in the queue. They are not in [listfiles](LISTFILES.md) any more. This method exists only
in the fork isarrider/nzbget.

### Arguments
- **NZBID** `(int)` - NZBID of the group.

### Return value
This method returns an array of structures with following fields:

- **ID** `(int)` - ID of the file.
- **Filename** `(string)`
- **Status** `(string)` - `SUCCESS`, `PARTIAL` (parts are missing), `FAILURE` (all parts are missing) or `NONE` (unknown,
  for example after a restart of post-processing).
