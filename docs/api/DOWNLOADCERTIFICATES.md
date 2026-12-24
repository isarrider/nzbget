## API-method `downloadcertificates`

Only in this fork.

### Signature
```c++
string downloadcertificates();
```

### Description
Downloads the root certificates again. New connections use the new ones. Only possible if NZBGet downloads them itself, see `Source` in [certificates](CERTIFICATES.md): not with `File` and `Off`.

### Return value
Empty text on success, otherwise the reason. After an error the present certificates stay in use.
