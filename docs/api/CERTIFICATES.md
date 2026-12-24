## API-method `certificates`

Only in this fork.

### Signature
```c++
struct certificates();
```

### Description
What is known about certificates since the start of the program: the root certificates, the certificate each server showed on its last encrypted connection, the news servers without encryption, and a short log.

### Return value
Structure with the fields:
- **Source** `(string)` - Where the root certificates come from: `File` (a file of the system, not on Windows), `Downloaded` (at the start, on Windows), `BuiltIn` (the download failed, the copy in the program is used), `Missing` (there are none, encrypted connections fail) or `Off` (option `CertCheck` is off).
- **File** `(string)` - Path of this file, only with `File`.
- **DownloadTime** `(int)` - Time of the download in C/Unix format, `0` if they were not downloaded.
- **ListTime** `(int)` - When Mozilla published the list, in C/Unix format. `0` if the file does not tell.
- **Count** `(int)` - Number of root certificates.
- **Expired** `(int)` - How many of them are expired.
- **UnsafeServers** `(int)` - Number of active news servers without a protected connection: `Refused`, `Failed` or `Plain`, see below.
- **ChangedServers** `(int)` - Number of active news servers with `Changes`, see below.
- **Connections** `(struct[])` - One entry per server, at most 50:
  - **Host** `(string)` - Name of the server.
  - **Status** `(string)` - `Accepted`, `Refused`, `NotChecked` (connected, but checking is off for this server), `Failed` (the news server offers no encryption that works) or `Plain` (encryption is off in the settings of this news server).
  - **Issuer** `(string)` - Who signed the certificate.
  - **ValidUntilLo** `(int)` - When the certificate expires, in C/Unix format, low 32 bits of a 64-bit value. `0` if there was no certificate.
  - **ValidUntilHi** `(int)` - High 32 bits of it.
  - **Protocol** `(string)` - E.g. `TLSv1.3`, empty if refused.
  - **Reason** `(string)` - Why it was refused or has failed.
  - **Time** `(int)` - Time of the last connection in C/Unix format.
  - **Changes** `(struct[])` - Only for news servers: what has changed and was not confirmed yet with [confirmcertificates](CONFIRMCERTIFICATES.md):
    - **What** `(string)` - `Issuer` (the certificate has another issuer), `Protocol` (weaker than before), `Check` (the certificate is not checked any more) or `Refused` (accepted again after it was refused or not encrypted).
    - **Before** `(string)` - Name of the issuer or protocol before. With `Refused` the reason, with `Check` empty.
    - **Now** `(string)` - Name of the issuer or protocol now, otherwise empty.
    - **Time** `(int)` - When NZBGet noticed it, in C/Unix format.
- **Log** `(struct[])` - The last 200 events, the oldest first:
  - **Time** `(int)` - Time in C/Unix format.
  - **Kind** `(string)` - `Info`, `Good`, `Change` or `Bad`.
  - **Text** `(string)` - What happened. A server is only added again if its result has changed.
