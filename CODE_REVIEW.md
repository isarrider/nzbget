# Code review

Every part of the program was read from beginning to end to look for bugs, also what is new in this fork. Reading is more than testing: a part is only 🟢 if every line of it was read (header files only where it was necessary). It does not mean that there are no more bugs.

**As of 27 December 2026.** The program and the web-interface have about 125,000 lines of own code, without the libraries.

| | Meaning | Lines | Share |
|---|---|---|---|
| 🟢 | Read completely | 125,400 | 100 % |

The reading is done by Claude. Each bug is first shown with a test or a trial, then fixed in its own pull request with a test that fails without the fix.

## What is next

- After each sync with upstream: read what is new.
- 🟡 stands for a part with a big change since it was read, 🔴 for a new part that nobody has read. At the moment there are none.
- Offer the fixes to upstream, one after the other: see 🟢 in [`FORK.md`](FORK.md).

## Parts

### Download queue

| | Part | Lines | Files | Bugs fixed | Note |
|---|---|---|---|---|---|
| 🟢 | Queue: add, merge, split, delete, finish | 2,700 | `QueueCoordinator` | [#178](https://github.com/isarrider/nzbget/pull/178), [#181](https://github.com/isarrider/nzbget/pull/181), [#205](https://github.com/isarrider/nzbget/pull/205) | – |
| 🟢 | Changes from the page: move, sort, pause, priority | 1,500 | `QueueEditor` | [#178](https://github.com/isarrider/nzbget/pull/178) | – |
| 🟢 | Saving the queue and the history on the disk | 3,000 | `DiskState` | [#193](https://github.com/isarrider/nzbget/pull/193), [#195](https://github.com/isarrider/nzbget/pull/195), [#197](https://github.com/isarrider/nzbget/pull/197) | – |
| 🟢 | History | 1,000 | `HistoryCoordinator` | [#181](https://github.com/isarrider/nzbget/pull/181) | – |
| 🟢 | Duplicates | 600 | `DupeCoordinator` | – | – |
| 🟢 | New NZB files in the folder | 1,300 | `Scanner` | [#183](https://github.com/isarrider/nzbget/pull/183) | – |
| 🟢 | NZB files from an address | 600 | `UrlCoordinator` | – | – |
| 🟢 | Real names while loading (Direct Rename) | 900 | `DirectRenamer` | [#205](https://github.com/isarrider/nzbget/pull/205) | – |
| 🟢 | Writing the parts to the disk | 3,300 | `ArticleWriter`, `ArticleWriteSink`, `ArticleCache`, `FileCompletion`, `disk/*` | [#210](https://github.com/isarrider/nzbget/pull/210), [#211](https://github.com/isarrider/nzbget/pull/211) | – |
| 🟢 | Reading NZB files, names of files | 4,400 | `NzbFile`, `Deobfuscation`, `ArchiveProcessor`, `DownloadInfo`, `ProgressCommitGate` | [#183](https://github.com/isarrider/nzbget/pull/183), [#210](https://github.com/isarrider/nzbget/pull/210), [#212](https://github.com/isarrider/nzbget/pull/212) | – |
| 🟢 | Check while loading | 700 | `LiveParCheck` | – | – |

### After the download

| | Part | Lines | Files | Bugs fixed | Note |
|---|---|---|---|---|---|
| 🟢 | Order of the steps | 1,200 | `PrePostProcessor` | [#181](https://github.com/isarrider/nzbget/pull/181) | – |
| 🟢 | Check and repair | 3,100 | `ParChecker`, `Repair`, `DupeMatcher`, `RepairInfo` | [#187](https://github.com/isarrider/nzbget/pull/187), [#190](https://github.com/isarrider/nzbget/pull/190), [#191](https://github.com/isarrider/nzbget/pull/191) | – |
| 🟢 | Renaming with par2 and RAR files | 2,200 | `ParRenamer`, `RarRenamer`, `RarReader`, `Rename` | [#192](https://github.com/isarrider/nzbget/pull/192) | – |
| 🟢 | Unpacking | 1,900 | `UnpackController`, `DirectUnpack` | – | – |
| 🟢 | Moving to the final folder, cleaning up | 500 | `Cleanup` | [#177](https://github.com/isarrider/nzbget/pull/177) | – |
| 🟢 | Small helpers for names and repair files | 1,200 | `ParParser`, `CollectionAnalyzer`, `PostDownloadRenamer`, `PostUnpackRenamer` | [#252](https://github.com/isarrider/nzbget/pull/252) | – |

### News servers and network

| | Part | Lines | Files | Bugs fixed | Note |
|---|---|---|---|---|---|
| 🟢 | New download engine | 10,800 | `network/nntp/*` | [#218](https://github.com/isarrider/nzbget/pull/218), [#221](https://github.com/isarrider/nzbget/pull/221) | – |
| 🟢 | Connections, encryption, addresses | 5,700 | `network/*`, `network/http/*`, `async/*` | [#220](https://github.com/isarrider/nzbget/pull/220) | – |
| 🟢 | List of servers, volumes, speed | 1,100 | `ServerPool`, `StatMeter` | [#184](https://github.com/isarrider/nzbget/pull/184), [#185](https://github.com/isarrider/nzbget/pull/185), [#186](https://github.com/isarrider/nzbget/pull/186) | – |
| 🟢 | Old connections, download from an address, speed test | 3,100 | `connect/*`, `NewsServer` | [#247](https://github.com/isarrider/nzbget/pull/247), [#254](https://github.com/isarrider/nzbget/pull/254) | – |
| 🟢 | Root certificates | 1,800 | `RootCertificates`, `CertBundle`, `CertHistory`, `CertMonitor`, `WinHttpDownload` | – | – |
| 🟢 | What each connection does | 300 | `ConnectionLog` | [#216](https://github.com/isarrider/nzbget/pull/216) | – |

### RSS feeds, extensions, schedule

| | Part | Lines | Files | Bugs fixed | Note |
|---|---|---|---|---|---|
| 🟢 | RSS feeds and their filter | 2,700 | `FeedCoordinator`, `FeedFilter`, `FeedFile` | [#182](https://github.com/isarrider/nzbget/pull/182), [#186](https://github.com/isarrider/nzbget/pull/186) | – |
| 🟢 | Updating extensions, scripts of the queue | 1,100 | `ExtensionManager`, `QueueScript` | [#180](https://github.com/isarrider/nzbget/pull/180) | – |
| 🟢 | Starting scripts and programs | 1,200 | `ScriptController` | [#245](https://github.com/isarrider/nzbget/pull/245) | – |
| 🟢 | Reading and running extensions | 3,700 | `extension/*`, `FeedInfo` | [#244](https://github.com/isarrider/nzbget/pull/244) | – |
| 🟢 | Schedule | 500 | `Scheduler` | [#179](https://github.com/isarrider/nzbget/pull/179) | – |

### Program and control

| | Part | Lines | Files | Bugs fixed | Note |
|---|---|---|---|---|---|
| 🟢 | API, web server, command line | 9,600 | `remote/*` | [#173](https://github.com/isarrider/nzbget/pull/173), [#223](https://github.com/isarrider/nzbget/pull/223), [#224](https://github.com/isarrider/nzbget/pull/224), [#225](https://github.com/isarrider/nzbget/pull/225), [#226](https://github.com/isarrider/nzbget/pull/226) | – |
| 🟢 | Start, end, settings | 6,800 | `main/*` | [#228](https://github.com/isarrider/nzbget/pull/228), [#229](https://github.com/isarrider/nzbget/pull/229), [#230](https://github.com/isarrider/nzbget/pull/230), [#231](https://github.com/isarrider/nzbget/pull/231) | – |
| 🟢 | Files and folders | 2,000 | `FileSystem` | [#213](https://github.com/isarrider/nzbget/pull/213) | – |
| 🟢 | Texts, dates, log, threads, 7-Zip and unrar | 7,200 | `util/*` | [#245](https://github.com/isarrider/nzbget/pull/245), [#248](https://github.com/isarrider/nzbget/pull/248), [#249](https://github.com/isarrider/nzbget/pull/249), [#253](https://github.com/isarrider/nzbget/pull/253), [#255](https://github.com/isarrider/nzbget/pull/255) | – |
| 🟢 | Check of the settings | 6,600 | `systemhealth/*` | [#250](https://github.com/isarrider/nzbget/pull/250) | – |
| 🟢 | Windows: tray and service | 1,600 | `windows/*` | [#232](https://github.com/isarrider/nzbget/pull/232), [#251](https://github.com/isarrider/nzbget/pull/251) | – |
| 🟢 | Console, system information, test server | 5,100 | `frontend/*`, `system/*`, `nserv/*` | – | – |
| 🟢 | Tray icon with the speed, built-in web-interface, version check | 900 | `SpeedIcon`, `EmbeddedWebUi`, `VersionCheck` | – | – |

### Web-interface

| | Part | Lines | Files | Bugs fixed | Note |
|---|---|---|---|---|---|
| 🟢 | New pages and panels | 4,200 | `certificates`, `connections`, `controlpanel`, `fileparts`, `fileslist`, `linechart`, `newoptions`, `repairview`, `updates`, `volumestrip`, `widgets` | – | – |
| 🟢 | Frame of the page, status, statistics | 4,800 | `index`, `status`, `statistics`, `system-info` | [#202](https://github.com/isarrider/nzbget/pull/202), [#235](https://github.com/isarrider/nzbget/pull/235), [#242](https://github.com/isarrider/nzbget/pull/242) | – |
| 🟢 | Lists: downloads, history, messages | 4,600 | `downloads`, `history`, `messages`, `fasttable` | [#235](https://github.com/isarrider/nzbget/pull/235), [#236](https://github.com/isarrider/nzbget/pull/236) | – |
| 🟢 | Settings | 4,400 | `config` | [#238](https://github.com/isarrider/nzbget/pull/238), [#239](https://github.com/isarrider/nzbget/pull/239) | – |
| 🟢 | Dialogs, upload, feeds, everything else | 5,700 | the rest | [#237](https://github.com/isarrider/nzbget/pull/237), [#241](https://github.com/isarrider/nzbget/pull/241), [#243](https://github.com/isarrider/nzbget/pull/243) | `edit`, `feed`, `upload`, `util`, `i18n` and others |

## Known small bugs

Rare, and without loss of data. Not fixed yet:

- **7-Zip and a full disk:** the message only says that unpacking failed, not that the disk is full.
- **Duplicates:** if the best one in the history cannot be loaded again because its NZB file is gone, the next best one is not tried.
- **Command line with a long password:** `nzbget -L` and the other commands for a running NZBGet do not work if the option `ControlPassword` has more than 31 characters, and the message does not say why. The web-interface is not affected.
- **Damaged queue:** if all lists of the remaining files of a download are damaged and its NZB file is gone, the download stays in the queue and has to be deleted by hand.

- **Text interface (`OutputMode=curses`):** the program ends if the window has only 8 columns.
- **IPv6 addresses in a URL:** `http://[::1]/file.nzb` does not work, a host name does.

## Keep this file up to date

- After reading a part: change its symbol, add the pull requests, and update the date and the numbers at the top.
- A part stays 🟢 after small changes. After a big change by a sync with upstream it goes back to 🟡.
- What differs from upstream is in [`FORK.md`](FORK.md).
