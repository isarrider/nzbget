## API-method `checkcertificates`

Only in this fork.

### Signature
```c++
bool checkcertificates();
```

### Description
Connects to all active news servers with encryption, without logging in, and checks their certificates. Returns when all servers have answered, after about 10 seconds at the latest. The results are in [certificates](CERTIFICATES.md).

### Return value
`true`
