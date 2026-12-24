## API-method `downloadcertificates`

Only in this fork.

### Signature
```c++
string downloadcertificates();
```

### Description
Downloads the root certificates again. New connections use the new ones. Only possible if NZBGet downloads them itself, see `Source` in [certificates](CERTIFICATES.md): not with `File` and `Off`. After that all active news servers are checked, as at the start of the program: NZBGet connects to them without logging in. The answer comes when all of them are done, after some seconds at the latest. The results are in [certificates](CERTIFICATES.md).

### Return value
Empty text on success, otherwise the reason. After an error the present certificates stay in use.
