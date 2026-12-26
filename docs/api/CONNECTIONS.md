## API-method `connections`

### Signature
``` c++
struct connections(int Since);
```

### Description
What each connection to the news servers does, and what it has done in the last 20 seconds. The web-interface uses it for
the page "Connections". This method exists only in the fork isarrider/nzbget.

### Arguments
- **Since** `(int)` - `0` gives all events of the last 20 seconds. With the value **Last** of the answer before, only newer
  events are given.

### Return value
This method returns a structure with following fields:

- **Last** `(int)` - Number of the newest event, to be used as **Since** in the next call. It is smaller than before if the
  program was started again.
- **Connections** `(struct[])` - The connections that were opened since the start of the program:
  - **ServerID** `(int)` - Number of the news server in the settings.
  - **Number** `(int)` - Number of the connection, from 1 for each server. When a connection is closed, the next one
    gets its number.
  - **State** `(string)` - What it does now, see below.
  - **FileID** `(int)` - ID of the file it downloads, `0` if there is none.
  - **Part** `(int)` - Number of the part (article) in the file.
  - **Size** `(int)` - Size of the part as it is sent by the server, in bytes.
  - **Loaded** `(int)` - How much of it has arrived, in bytes.
  - **ReceivedLo** `(int)` - All articles of this number since the start of the program, in bytes, low 32-bits of 64-bit
    value. Two answers together give the speed.
  - **ReceivedHi** `(int)` - The same, high 32-bits.
  - **Events** `(string)` - The changes of the state, the oldest first. Each one is
    `<milliseconds ago>,<state>,<FileID>,<part>`, with a semicolon between them. For example,
    `2300,w,71,12;2100,l,71,12;150,w,71,13`. The first one can be older than 20 seconds, if the state lasted into them.
- **Files** `(struct[])` - The files in the lists above, if they are in the queue:
  - **ID** `(int)` - ID of the file, the same as in method [listfiles](LISTFILES.md).
  - **NZBID** `(int)` - NZBID of its group.
  - **NZBName** `(string)` - Name of the group.
  - **Filename** `(string)` - Name of the file.
  - **Parts** `(int)` - Number of its parts, `0` if the file is finished.

| Letter | State |
|---|---|
| `o` | The connection is being opened |
| `w` | A part was requested, the server has not answered yet |
| `l` | The part is loading |
| `m` | The server does not have the part; the next state follows at once |
| `f` | The part is damaged or could not be saved; the next state follows at once |
| `i` | Open, but there is nothing to do |
| `c` | Closed |
