## API-method `certificates`

Only in this fork.

### Signature
```c++
struct certificates();
```

### Description
What is known about certificates since the start of the program: the root certificates, the certificate each server showed on its last encrypted connection, and a short log.

### Return value
Structure with the fields:
- **Source** `(string)` - Where the root certificates come from: `File` (option `CertStore`), `Downloaded` (the file is missing, they are kept in memory), `BuiltIn` (the download failed, the copy in the program is used), `Missing` (there are none, encrypted connections fail) or `Off` (option `CertCheck` is off).
- **File** `(string)` - Path in option `CertStore`, only with `File`.
- **DownloadTime** `(int)` - Time of the download in C/Unix format, `0` if they were not downloaded.
- **ListTime** `(int)` - When Mozilla published the list, in C/Unix format. `0` if the file does not tell.
- **Count** `(int)` - Number of root certificates. `0` if unknown, e.g. because `CertStore` is a directory.
- **Expired** `(int)` - How many of them are expired.
- **Connections** `(struct[])` - One entry per server, at most 50:
  - **Host** `(string)` - Name of the server.
  - **Status** `(string)` - `Accepted`, `Refused` or `NotChecked` (connected, but checking is off for this server).
  - **Issuer** `(string)` - Who signed the certificate.
  - **ValidUntilLo** `(int)` - When the certificate expires, in C/Unix format, low 32 bits of a 64-bit value. `0` if there was no certificate.
  - **ValidUntilHi** `(int)` - High 32 bits of it.
  - **Protocol** `(string)` - E.g. `TLSv1.3`, empty if refused.
  - **Reason** `(string)` - Why it was refused.
  - **Time** `(int)` - Time of the last connection in C/Unix format.
- **Log** `(struct[])` - The last 200 events, the oldest first:
  - **Time** `(int)` - Time in C/Unix format.
  - **Kind** `(string)` - `Info`, `Good` or `Bad`.
  - **Text** `(string)` - What happened. A server is only added again if its result has changed.
