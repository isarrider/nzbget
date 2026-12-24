# How this fork differs from nzbgetcom/nzbget

This is [isarrider/nzbget](https://github.com/isarrider/nzbget), a personal fork of [nzbgetcom/nzbget](https://github.com/nzbgetcom/nzbget). It follows the upstream branch `develop` and adds the changes below. It is not an official version: please report problems with these changes here, not upstream.

- **Based on:** upstream `develop` at [`3e5fe0e5`](https://github.com/nzbgetcom/nzbget/commit/3e5fe0e5fb30672ce10111238e6463d265f8e7c6) (23 December 2026), which includes the new asynchronous download engine ([#1130](https://github.com/nzbgetcom/nzbget/pull/1130), [#1131](https://github.com/nzbgetcom/nzbget/pull/1131)).
- **All differences:** [compare the fork with upstream](https://github.com/nzbgetcom/nzbget/compare/develop...isarrider:nzbget:develop)

## Differences in `develop`

| Change | Lines | Fork | Upstream |
|---|---|---|---|
| [Crash with very long subjects fixed](#crash-with-very-long-subjects-fixed) | +228&nbsp;−31 | [#10](https://github.com/isarrider/nzbget/pull/10) | [#1134](https://github.com/nzbgetcom/nzbget/pull/1134), merged |
| [Other websites cannot send commands](#other-websites-cannot-send-commands) | +79&nbsp;−6 | [#11](https://github.com/isarrider/nzbget/pull/11) | [#1135](https://github.com/nzbgetcom/nzbget/pull/1135) |
| [Folder of the category "Movies" on Windows](#folder-of-the-category-movies-on-windows) | +0&nbsp;−1 | [#6](https://github.com/isarrider/nzbget/pull/6) | [#1133](https://github.com/nzbgetcom/nzbget/pull/1133), merged |
| [Priorities do not block other downloads](#priorities-do-not-block-other-downloads) | +43&nbsp;−67 | [#16](https://github.com/isarrider/nzbget/pull/16) | [#1136](https://github.com/nzbgetcom/nzbget/pull/1136) |
| [Articles that always fail are given up](#articles-that-always-fail-are-given-up) | +261&nbsp;−17 | [#17](https://github.com/isarrider/nzbget/pull/17) | [#1138](https://github.com/nzbgetcom/nzbget/pull/1138) |
| [A full disk does not destroy saved data](#a-full-disk-does-not-destroy-saved-data) | +239&nbsp;−9 | [#52](https://github.com/isarrider/nzbget/pull/52) | [#1141](https://github.com/nzbgetcom/nzbget/pull/1141) |
| [No crash while starting with a quota](#no-crash-while-starting-with-a-quota) | +7&nbsp;−5 | [#53](https://github.com/isarrider/nzbget/pull/53) | [#1142](https://github.com/nzbgetcom/nzbget/pull/1142) |
| [Daily backup of the statistics](#daily-backup-of-the-statistics) | +362&nbsp;−22 | [#54](https://github.com/isarrider/nzbget/pull/54) | – |
| [`ScriptDir` and `InterDir` can be empty](#scriptdir-and-interdir-can-be-empty) | +64&nbsp;−16 | [#21](https://github.com/isarrider/nzbget/pull/21), [#22](https://github.com/isarrider/nzbget/pull/22) | – |
| [NZB file deleted after the download](#nzb-file-deleted-after-the-download) | +20&nbsp;−5 | [#26](https://github.com/isarrider/nzbget/pull/26) | – |
| [Subfolders of `NzbDir` can be ignored](#subfolders-of-nzbdir-can-be-ignored) | +23&nbsp;−2 | [#27](https://github.com/isarrider/nzbget/pull/27) | – |
| [Sharp icons with 125 % and 150 % scaling](#sharp-icons-with-125--and-150--scaling) | +3&nbsp;−14 | [#30](https://github.com/isarrider/nzbget/pull/30) | [#1139](https://github.com/nzbgetcom/nzbget/pull/1139), merged |
| [Icons as SVG, classic or flat](#icons-as-svg-classic-or-flat) | +443&nbsp;−516 | [#33](https://github.com/isarrider/nzbget/pull/33), [#58](https://github.com/isarrider/nzbget/pull/58), [#60](https://github.com/isarrider/nzbget/pull/60) | – |
| [Appearance and speed graph](#appearance-and-speed-graph) | +859&nbsp;−107 | [#38](https://github.com/isarrider/nzbget/pull/38), [#41](https://github.com/isarrider/nzbget/pull/41), [#43](https://github.com/isarrider/nzbget/pull/43), [#46](https://github.com/isarrider/nzbget/pull/46), [#49](https://github.com/isarrider/nzbget/pull/49) | – |
| [Page "Status and Statistics"](#page-status-and-statistics) | +489&nbsp;−1,159 | [#50](https://github.com/isarrider/nzbget/pull/50), [#55](https://github.com/isarrider/nzbget/pull/55) | – |
| [Strip with live graph](#strip-with-live-graph) | +686&nbsp;−2 | [#59](https://github.com/isarrider/nzbget/pull/59) | – |
| [New options of each version](#new-options-of-each-version) | +264&nbsp;−2 | [#56](https://github.com/isarrider/nzbget/pull/56) | – |
| [Speed in the Windows tray](#speed-in-the-windows-tray) | +839&nbsp;−16 | [#57](https://github.com/isarrider/nzbget/pull/57) | – |
| [Dark theme without white parts](#dark-theme-without-white-parts) | +44&nbsp;−17 | [#36](https://github.com/isarrider/nzbget/pull/36), [#37](https://github.com/isarrider/nzbget/pull/37) | – |
| [Charts without old libraries](#charts-without-old-libraries) | +293&nbsp;−10,170 | [#39](https://github.com/isarrider/nzbget/pull/39) | – |
| [Current jQuery, smaller Bootstrap](#current-jquery-smaller-bootstrap) | +7,984&nbsp;−10,361 | [#45](https://github.com/isarrider/nzbget/pull/45), [#48](https://github.com/isarrider/nzbget/pull/48) | – |
| [Smaller browser icons](#smaller-browser-icons) | +4&nbsp;−14 | [#40](https://github.com/isarrider/nzbget/pull/40) | – |
| [Web-interface built into the program](#web-interface-built-into-the-program) | +1,057&nbsp;−179 | [#5](https://github.com/isarrider/nzbget/pull/5), [#6](https://github.com/isarrider/nzbget/pull/6), [#18](https://github.com/isarrider/nzbget/pull/18) | [#1137](https://github.com/nzbgetcom/nzbget/pull/1137) |
| [Root certificates downloaded, with a seal](#root-certificates-downloaded-with-a-seal) | +966&nbsp;−142 | [#8](https://github.com/isarrider/nzbget/pull/8), [#9](https://github.com/isarrider/nzbget/pull/9), [#28](https://github.com/isarrider/nzbget/pull/28) | – |

**Lines:** added and removed lines of the pull requests in the row, as GitHub counts them. "Code only" in the details is without tests, documentation and option texts. Later pull requests can change lines of earlier ones again, so the difference to upstream is smaller.

The program is about 1.6 MB larger because of the built-in files. The download engine, the API methods and the format of the configuration and queue files are the same as upstream, so switching between both versions needs no conversion.

The workflow *windows build* makes only the 64-bit `nzbget.exe` and uploads it without a zip file, no setup. The workflow *tests* runs only on Windows and Linux, and a new run cancels the older one of the same branch.

More details: [built-in web-interface](docs/LINUX.md#built-in-web-interface), [files needed next to `nzbget.exe`](docs/WINDOWS.md#7-files-needed-next-to-nzbgetexe).

### Branches of the upstream pull requests

Each branch has only this one fix on top of the upstream version:

- **#1133:** `fix/windows-movies-category`. This fork has the fix in another form, so expect a conflict in `platforms/windows/build.ps1` after upstream has merged it: keep the version of this fork.
- **#1134:** `fix/deobfuscation-stack-overflow`
- **#1135:** `fix/rpc-csrf-content-type`
- **#1136:** `bugfix/priority-idle-connections`
- **#1137:** `feature/built-in-webui`. This fork ignores the files on disk, so expect conflicts, e.g. in `daemon/remote/WebServer.cpp`, after upstream has merged it: keep the version of this fork.
- **#1138:** `bugfix/endless-article-retry`
- **#1141:** `bugfix/keep-state-files-on-full-disk`
- **#1142:** `bugfix/crash-with-quota-on-startup`

`feature/read-path` (larger read size in the old download engine) is only kept for reference: upstream removed that engine in #1131.

## Details of the changes

### Crash with very long subjects fixed

Very long subjects in NZB files:

- **Upstream:** Can crash the program, because the file name is searched with a recursive regular expression
- **This fork:** The file name is found without recursion
- **Lines, code only:** +158 −22

### Other websites cannot send commands

RPC requests by POST from a website in the browser, without `Content-Type`:

- **Upstream:** Accepted, so another website could send commands to NZBGet
- **This fork:** Refused with status 400. Programs and scripts are not affected, because only browsers send the header `Origin`
- **Lines, code only:** +51 −3

### Folder of the category "Movies" on Windows

Category "Movies" in new Windows installations:

- **Upstream:** Stored in `complete` next to the configuration file
- **This fork:** Stored in the folder for all downloads (`DestDir`)

### Priorities do not block other downloads

- **Upstream:** While a download has articles in flight, downloads with a lower priority wait, even if most connections are idle
- **This fork:** Idle connections are used for the next download. Articles of the higher priority are still served first
- **Lines, code only:** +14 −38

### Articles that always fail are given up

Articles whose connection always fails:

- **Upstream:** Requested without limit, and a backup server with a higher `Level` is not asked
- **This fork:** Given up on this server after 3 attempts if it works for other articles or another server can be asked. Then the next server is asked. If the only server does not work at all, the article waits at least 5 minutes before it fails
- **Lines, code only:** +109 −12

### A full disk does not destroy saved data

Queue, history, feeds and statistics (`QueueDir`) when the disk is full:

- **Upstream:** The failed write is not noticed, and the empty file replaces the good one. After a restart everything is gone
- **This fork:** The old files stay until the new ones are written completely, and the save is repeated once there is space
- **Lines, code only:** +73 −9

### No crash while starting with a quota

With `MonthlyQuota` or `DailyQuota`:

- **Upstream:** Can crash while starting, because the quota is checked before the counters are prepared. Only since the new download engine, not in version 26.3
- **This fork:** The counters are prepared first
- **Lines, code only:** the same

### Daily backup of the statistics

The file with the data volumes (`stats` in `QueueDir`):

- **Upstream:** Replaced with zeros if it is damaged or from a newer version
- **This fork:** Saved once a day as `stats.bak`. A file that cannot be read is kept as `stats.unreadable-<date>-<time>`, and the backup is used
- **Lines, code only:** +197 −22

### `ScriptDir` and `InterDir` can be empty

Empty `ScriptDir` or `InterDir`:

- **Upstream:** Gives a warning at every start
- **This fork:** Both folders can be turned off without a warning. Empty `ScriptDir`: scripts are off, nothing is loaded or can be installed. Empty `InterDir`: files are downloaded directly into `DestDir`
- **Lines, code only:** +22 −10

### NZB file deleted after the download

NZB file after a successful download (`NzbCleanupDisk=yes`):

- **Upstream:** Kept until the download is deleted from the history
- **This fork:** Deleted at once. Kept after a failed or skipped download, so "Download again" works for these
- **Lines, code only:** +13 −1

### Subfolders of `NzbDir` can be ignored

Subfolders of `NzbDir`:

- **Upstream:** Always queued too
- **This fork:** New option `NzbDirSubdirs`: `no` ignores them, the default `yes` is as in upstream
- **Lines, code only:** +11 −2

### Sharp icons with 125 % and 150 % scaling

Icons with a screen scaling of 125 % or 150 %:

- **Upstream:** Blurry, the sharp image is used from 200 % on
- **This fork:** Always sharp
- **Lines, code only:** +3 −14

### Icons as SVG, classic or flat

Icons, logo and download animation in the web-interface:

- **Upstream:** PNG images in one style
- **This fork:** SVG, sharp with every screen scaling, and one file for each icon. The style "Classic" (default) or "Flat" is selected in the menu at the top right. Only one icon for phones is still PNG. All icons are loaded when the page opens; this takes about 0.6 seconds longer than with few large images, measured on the same computer
- **Lines, code only:** +422 −512

### Appearance and speed graph

Settings for the web-interface, in the menu at the top right. They are saved in the browser:

- **Upstream:** Theme light or dark
- **This fork:** Theme (light, dark, black for OLED screens, or the same as the system: light or black), look (classic or modern), table rows (compact or roomy), icons (classic or flat), and a small speed graph behind the speed in the top bar. Without a selection only the theme follows the system, everything else looks like upstream
- **Lines, code only:** +794 −102

### Page "Status and Statistics"

Status of the program and data volumes:

- **Upstream:** The page "Statistics" for each server, and an overlay with the status and a second graph, opened with a click on the remaining time
- **This fork:** Everything on one page. The status is at the top and updated live, a click on the remaining time opens the page. New: the sum of all servers, and the data volumes for this year and for all time. Questions before an action show the names again, for example which server is reset. Also new: the time at which the queue is finished, disk space and quotas as bars with warnings, this month compared with the same days of the last month, and records
- **Lines, code only:** +412 −1,090

### Strip with live graph

Next to the button "RSS Feeds":

- **Upstream:** Nothing
- **This fork:** A strip with the speed of each second as a graph, the current speed and the volumes. It uses the free space of the page; if there is too little, there is only a button. A click opens a panel with more numbers and graphs. In the menu at the top right it can be changed to one bar per day, to a button, or switched off
- **Lines, code only:** +610 −2

### New options of each version

Page "New options" in the settings:

- **Upstream:** A label "new" at options that are missing in the own configuration file
- **This fork:** Also a page that shows for each version which options are new, which have another default value and which are gone, next to the own value
- **Lines, code only:** +216 −2

### Speed in the Windows tray

- **Upstream:** One icon for the state
- **This fork:** Also the speed: as a graph, a bar, a number or inside the arrow, in a color that depends on the speed or a fixed one. The icons, the kind and the color are chosen in the preferences of the tray icon
- **Lines, code only:** +685 −16

### Dark theme without white parts

Progress bars, active tab, page buttons, dividing lines, and the check marks on phones:

- **Upstream:** White or light grey, the check mark on phones is black
- **This fork:** Fit the dark theme
- **Lines, code only:** +44 −17

### Charts without old libraries

Graphs for speed and data volumes:

- **Upstream:** Elycharts and Raphael, 160 KB, no longer maintained. The overlay "Downloaded Volumes" does not show the value under the mouse
- **This fork:** Own code in `linechart.js`, about 190 lines. The colors follow the theme
- **Lines, code only:** +293 −10,154

### Current jQuery, smaller Bootstrap

Libraries of the web-interface:

- **Upstream:** jQuery 1.7.2 from 2012, which gets no security fixes anymore, and the complete Bootstrap 2.0.3
- **This fork:** jQuery 4.1.0, and only the parts of Bootstrap that are used: 5 of 12 script parts and 73 instead of 99 KB of styles
- **Lines, code only:** the same, nearly all of them are from the two libraries

### Smaller browser icons

Icons for tabs and for the home screen of phones:

- **Upstream:** Two PNG images and one ICO, 91 KB
- **This fork:** `nzbget.svg` for tabs, one small PNG for phones and the ICO for older browsers, 21 KB in addition to the SVG that was already there
- **Lines, code only:** +4 −14

### Web-interface built into the program

- **Upstream:** Read from files next to the program (`webui` folder, `nzbget.conf`). An update from within the web-interface runs the script named in `webui/package-info.json`
- **This fork:** Built into the program. Files on disk are ignored for security, so they cannot change the web-interface or start a script. So there is no update from within the web-interface: replace the program instead
- **Lines, code only:** +762 −130
- **Proposed upstream:** [#1137](https://github.com/nzbgetcom/nzbget/pull/1137): built in, but files on disk are used first and updates still work. The rest only in this fork

### Root certificates downloaded, with a seal

Root certificates on Windows (`cacert.pem`):

- **Upstream:** Read from the file next to `nzbget.exe`, which the setup installs
- **This fork:** The file is still used if it exists. Without it the certificates are downloaded from <https://curl.se/ca/cacert.pem> at every start and kept in memory. If that fails, a copy built into the program is used. A seal in the top bar of the web-interface shows which one is in use
- **Lines, code only:** +684 −85
- **Proposed upstream:** No, only in this fork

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

There are no releases of this fork. A Windows build is made with the workflow *windows build* on GitHub (*Actions* → *windows build* → *Run workflow*). It also works on `develop`. The files are not signed, because only upstream has the keys for it.

## Keeping this file up to date

- **After a change in `develop`:** add it to the table of differences, with its number of lines, and to the details.
- **After a pull request to upstream:** add its number to the column "Upstream".
- **After a sync with upstream:** update the commit in "Based on", and remove changes that upstream has taken over.
