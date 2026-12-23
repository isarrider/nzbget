# How this fork differs from nzbgetcom/nzbget

This is [isarrider/nzbget](https://github.com/isarrider/nzbget), a personal fork of [nzbgetcom/nzbget](https://github.com/nzbgetcom/nzbget). It follows the upstream branch `develop` and adds the changes below. It is not an official version: please report problems with these changes here, not upstream.

- **Based on:** upstream `develop` at [`3e5fe0e5`](https://github.com/nzbgetcom/nzbget/commit/3e5fe0e5fb30672ce10111238e6463d265f8e7c6) (23 December 2026), which includes the new asynchronous download engine ([#1130](https://github.com/nzbgetcom/nzbget/pull/1130), [#1131](https://github.com/nzbgetcom/nzbget/pull/1131)).
- **All differences:** [compare the fork with upstream](https://github.com/nzbgetcom/nzbget/compare/develop...isarrider:nzbget:develop)

## Differences in `develop`

| Area | Upstream | This fork | Added in |
|---|---|---|---|
| Web-interface | Read from the `webui` folder (`WebDir`) | Built into the program. Files in `WebDir` still have priority | [#5](https://github.com/isarrider/nzbget/pull/5) |
| Empty `WebDir` | Turns the web-interface off | Serves the built-in one. Build with `-DEMBED_WEBUI=OFF` to get a program without web-interface | [#5](https://github.com/isarrider/nzbget/pull/5) |
| Missing `WebDir` folder | Error in System Health, no web-interface | Note in System Health, the built-in one is used | [#5](https://github.com/isarrider/nzbget/pull/5) |
| Settings page | Needs the file from `ConfigTemplate` | Uses a built-in template if the file is missing | [#5](https://github.com/isarrider/nzbget/pull/5) |
| First start on Windows | Needs `nzbget.conf.template` next to `nzbget.exe` | Uses the built-in template if the file is missing | [#6](https://github.com/isarrider/nzbget/pull/6) |
| Missing `cacert.pem` on Windows | Encrypted connections fail | Root certificates are downloaded from <https://curl.se/ca/cacert.pem> at every start and kept in memory. If that fails, a copy built into the program is used | [#8](https://github.com/isarrider/nzbget/pull/8), [#9](https://github.com/isarrider/nzbget/pull/9) |
| Windows defaults | `sed` calls in `build.ps1` | One list in `cmake/WindowsConfigTemplate.cmake`, for the setup and `nzbget.exe` | [#6](https://github.com/isarrider/nzbget/pull/6) |
| Very long subjects in NZB files | Can crash the program, because the file name is searched with a recursive regular expression | The file name is found without recursion | [#10](https://github.com/isarrider/nzbget/pull/10) |
| RPC requests by POST from a website in the browser, without `Content-Type` | Accepted, so another website could send commands to NZBGet | Refused with status 400. Programs and scripts are not affected, because only browsers send the header `Origin` | [#11](https://github.com/isarrider/nzbget/pull/11) |
| Category "Movies" in new Windows installations | Stored in `complete` next to the configuration file | Stored in the folder for all downloads (`DestDir`) | [#6](https://github.com/isarrider/nzbget/pull/6) |

The program is about 1.6 MB larger because of the built-in files. The download engine, the API methods and the format of the configuration and queue files are the same as upstream, so switching between both versions needs no conversion.

More details: [built-in web-interface](docs/LINUX.md#built-in-web-interface), [files needed next to `nzbget.exe`](docs/WINDOWS.md#7-files-needed-next-to-nzbgetexe).

## Branches for upstream

Each of these branches has one fix on top of the upstream version, so it can be proposed there:

| Branch | Change | In this fork | Upstream pull request |
|---|---|---|---|
| `fix/deobfuscation-stack-overflow` | Very long subjects no longer crash the program | Since #10 | [#1134](https://github.com/nzbgetcom/nzbget/pull/1134) |
| `fix/rpc-csrf-content-type` | RPC requests from other websites are refused if they have no `Content-Type` | Since #11 | [#1135](https://github.com/nzbgetcom/nzbget/pull/1135) |
| `fix/windows-movies-category` | Category "Movies" in new Windows installations | Since #6, in another form | [#1133](https://github.com/nzbgetcom/nzbget/pull/1133) |

`feature/read-path` (larger read size in the old download engine) is only kept for reference: upstream removed that engine in #1131.

## Behaviour of the new download engine to know about

Found while testing the upstream engine (`3e5fe0e5`). This fork does not change it.

- **Priorities:** while a download has articles in flight, downloads with a lower priority do not start new ones. If one article never finishes, everything with a lower priority waits.
- **Articles that always fail with a lost connection or a timeout** are retried without limit, and a backup server with a higher `Level` is not asked. `Server<N>.Optional=yes` on the main server avoids this if there is a backup server.
- **Memory:** `ArticleCache` is by far the largest part. A download of 1 GB with 8 connections used about 210 MB with `ArticleCache=200` and 25 MB with `ArticleCache=0`, at the same speed. This was measured on a RAM disk; on hard disks the cache still helps against fragmentation.

## Builds

There are no releases of this fork. A Windows build is made with the workflow *windows build* on GitHub (*Actions* → *windows build* → *Run workflow*). It cannot sign the files, so do not run it on `develop` or `main`, where signing is part of the workflow. Use a feature branch with the same content.

## Keeping this file up to date

- **After a change in `develop`:** add it to the table of differences.
- **After a pull request to upstream:** add its number to "Branches for upstream".
- **After a sync with upstream:** update the commit in "Based on", and remove changes that upstream has taken over.
