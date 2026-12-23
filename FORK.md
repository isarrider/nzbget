# How this fork differs from nzbgetcom/nzbget

This is [isarrider/nzbget](https://github.com/isarrider/nzbget), a personal fork of [nzbgetcom/nzbget](https://github.com/nzbgetcom/nzbget). It follows the upstream branch `develop` and adds the changes below. It is not an official version: please report problems with these changes here, not upstream.

- **Based on:** upstream `develop` at [`3e5fe0e5`](https://github.com/nzbgetcom/nzbget/commit/3e5fe0e5fb30672ce10111238e6463d265f8e7c6) (23 December 2026), which includes the new asynchronous download engine ([#1130](https://github.com/nzbgetcom/nzbget/pull/1130), [#1131](https://github.com/nzbgetcom/nzbget/pull/1131)).
- **All differences:** [compare the fork with upstream](https://github.com/nzbgetcom/nzbget/compare/develop...isarrider:nzbget:develop)

## Differences in `develop`

| Area | Upstream | This fork | Added in | Lines | Proposed upstream |
|---|---|---|---|---|---|
| Very long subjects in NZB files | Can crash the program, because the file name is searched with a recursive regular expression | The file name is found without recursion | [#10](https://github.com/isarrider/nzbget/pull/10) | +228 −31<br>code: +158 −22 | [#1134](https://github.com/nzbgetcom/nzbget/pull/1134) |
| RPC requests by POST from a website in the browser, without `Content-Type` | Accepted, so another website could send commands to NZBGet | Refused with status 400. Programs and scripts are not affected, because only browsers send the header `Origin` | [#11](https://github.com/isarrider/nzbget/pull/11) | +79 −6<br>code: +51 −3 | [#1135](https://github.com/nzbgetcom/nzbget/pull/1135) |
| Category "Movies" in new Windows installations | Stored in `complete` next to the configuration file | Stored in the folder for all downloads (`DestDir`) | [#6](https://github.com/isarrider/nzbget/pull/6) | +0 −1 | [#1133](https://github.com/nzbgetcom/nzbget/pull/1133) |
| Priorities | While a download has articles in flight, downloads with a lower priority wait, even if most connections are idle | Idle connections are used for the next download. Articles of the higher priority are still served first | [#16](https://github.com/isarrider/nzbget/pull/16) | +43 −67<br>code: +14 −38 | [#1136](https://github.com/nzbgetcom/nzbget/pull/1136) |
| Articles whose connection always fails | Requested without limit, and a backup server with a higher `Level` is not asked | Given up on this server after 3 attempts if it works for other articles or another server can be asked. Then the next server is asked. If the only server does not work at all, the article waits at least 5 minutes before it fails | [#17](https://github.com/isarrider/nzbget/pull/17) | +261 −17<br>code: +109 −12 | [#1138](https://github.com/nzbgetcom/nzbget/pull/1138) |
| Empty `ScriptDir` or `InterDir` | Gives a warning at every start | Both folders can be turned off without a warning. Empty `ScriptDir`: scripts are off, nothing is loaded or can be installed. Empty `InterDir`: files are downloaded directly into `DestDir` | [#21](https://github.com/isarrider/nzbget/pull/21), [#22](https://github.com/isarrider/nzbget/pull/22) | +64 −16<br>code: +22 −10 | Not yet |
| NZB file after a successful download (`NzbCleanupDisk=yes`) | Kept until the download is deleted from the history | Deleted at once. Kept after a failed or skipped download, so "Download again" works for these | [#26](https://github.com/isarrider/nzbget/pull/26) | +20 −5<br>code: +13 −1 | Not yet |
| Subfolders of `NzbDir` | Always queued too | New option `NzbDirSubdirs`: `no` ignores them, the default `yes` is as in upstream | [#27](https://github.com/isarrider/nzbget/pull/27) | +23 −2<br>code: +11 −2 | Not yet |
| Icons with a screen scaling of 125 % or 150 % | Blurry, the sharp image is used from 200 % on | Always sharp | [#30](https://github.com/isarrider/nzbget/pull/30) | +3 −14<br>code: +3 −14 | Not yet |
| Web-interface, configuration template and updates | Read from files next to the program (`webui` folder, `nzbget.conf`). An update from within the web-interface runs the script named in `webui/package-info.json` | Built into the program. Files on disk are ignored for security, so they cannot change the web-interface or start a script. So there is no update from within the web-interface: replace the program instead | [#5](https://github.com/isarrider/nzbget/pull/5), [#6](https://github.com/isarrider/nzbget/pull/6), [#18](https://github.com/isarrider/nzbget/pull/18) | +1,057 −179<br>code: +762 −130 | [#1137](https://github.com/nzbgetcom/nzbget/pull/1137): built in, but files on disk are used first and updates still work. The rest only in this fork |
| Root certificates on Windows (`cacert.pem`) | Read from the file next to `nzbget.exe`, which the setup installs | The file is still used if it exists. Without it the certificates are downloaded from <https://curl.se/ca/cacert.pem> at every start and kept in memory. If that fails, a copy built into the program is used. A seal in the top bar of the web-interface shows which one is in use | [#8](https://github.com/isarrider/nzbget/pull/8), [#9](https://github.com/isarrider/nzbget/pull/9), [#28](https://github.com/isarrider/nzbget/pull/28) | +966 −142<br>code: +684 −85 | No, only in this fork |

**Lines:** added and removed lines of the pull requests in this row, as GitHub counts them. "code" is without tests, documentation and option texts. Later pull requests can change lines of earlier ones again, so the difference to upstream is smaller.

The program is about 1.6 MB larger because of the built-in files. The download engine, the API methods and the format of the configuration and queue files are the same as upstream, so switching between both versions needs no conversion.

The workflow *windows build* makes only the 64-bit `nzbget.exe` (download `Release64`), no setup.

More details: [built-in web-interface](docs/LINUX.md#built-in-web-interface), [files needed next to `nzbget.exe`](docs/WINDOWS.md#7-files-needed-next-to-nzbgetexe).

### Branches of the upstream pull requests

Each branch has only this one fix on top of the upstream version:

- **#1133:** `fix/windows-movies-category`. This fork has the fix in another form, so expect a conflict in `platforms/windows/build.ps1` after upstream has merged it: keep the version of this fork.
- **#1134:** `fix/deobfuscation-stack-overflow`
- **#1135:** `fix/rpc-csrf-content-type`
- **#1136:** `bugfix/priority-idle-connections`
- **#1137:** `feature/built-in-webui`. This fork ignores the files on disk, so expect conflicts, e.g. in `daemon/remote/WebServer.cpp`, after upstream has merged it: keep the version of this fork.
- **#1138:** `bugfix/endless-article-retry`

`feature/read-path` (larger read size in the old download engine) is only kept for reference: upstream removed that engine in #1131.

## Memory use of the new download engine

Measured with the upstream engine (`3e5fe0e5`): `ArticleCache` is by far the largest part. A download of 1 GB with 8 connections used about 210 MB with `ArticleCache=200` and 25 MB with `ArticleCache=0`, at the same speed. This was measured on a RAM disk.

On a real disk the cache also decides how much is written, because without it the system writes parts of a file several times. Measured on Linux 6.18 (ext4) with `DirectWrite=yes`, 430 MB of articles and 20 connections:

| `ArticleCache` | Written at 12 MB/s | Written at 48 MB/s |
|---|---|---|
| 0 | 620 MB (1.45×) | 552 MB (1.28×) |
| 50 | 440–457 MB (1.02–1.06×) | not measured |
| 200 | 440–465 MB (1.02–1.08×) | 452 MB (1.05×) |
| 500 | 440 MB (1.02×) | not measured |

So a cache is better for an SSD if there is enough memory. More than 99% of the data went to the disk in requests of at least 512 KB, all aligned to 4 KB. Not measured on Windows.

## Builds

There are no releases of this fork. A Windows build is made with the workflow *windows build* on GitHub (*Actions* → *windows build* → *Run workflow*). It cannot sign the files, so do not run it on `develop` or `main`, where signing is part of the workflow. Use a feature branch with the same content.

## Keeping this file up to date

- **After a change in `develop`:** add it to the table of differences, with its number of lines.
- **After a pull request to upstream:** add its number to the column "Proposed upstream".
- **After a sync with upstream:** update the commit in "Based on", and remove changes that upstream has taken over.
