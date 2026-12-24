## API-method `confirmcertificates`

Only in this fork.

### Signature
```c++
bool confirmcertificates(int Time);
```

### Description
Tells NZBGet that a person has seen the changes of the news servers, see `Changes` in [certificates](CERTIFICATES.md). The state after these changes becomes the known one. The web-interface calls it when the dialog behind the seal is closed.

### Arguments
- **Time** `(int)` - Time of the latest change that was shown, in C/Unix format. Later changes stay.

### Return value
`true`
