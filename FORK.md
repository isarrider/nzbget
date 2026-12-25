# How this fork differs from nzbgetcom/nzbget

This is [isarrider/nzbget](https://github.com/isarrider/nzbget), a personal fork of [nzbgetcom/nzbget](https://github.com/nzbgetcom/nzbget). It follows the upstream branch `develop` and adds the changes below. It is not an official version: please report problems with these changes here, not upstream.

- **Based on:** upstream `develop` at [`572bf49a`](https://github.com/nzbgetcom/nzbget/commit/572bf49a) (25 December 2026), which includes the new asynchronous download engine ([#1130](https://github.com/nzbgetcom/nzbget/pull/1130), [#1131](https://github.com/nzbgetcom/nzbget/pull/1131)).
- **All differences:** [compare the fork with upstream](https://github.com/nzbgetcom/nzbget/compare/develop...isarrider:nzbget:develop)

## Status in upstream

Changes of this fork that were offered to [nzbgetcom/nzbget](https://github.com/nzbgetcom/nzbget): ✅ merged, 🟡 open, waiting for a review.

| | Change | Upstream |
|---|---|---|
| ✅ | Windows: no separate folder for the category "Movies" in a new configuration | [#1133](https://github.com/nzbgetcom/nzbget/pull/1133) |
| ✅ | File names are found in very long subjects without a crash | [#1134](https://github.com/nzbgetcom/nzbget/pull/1134) |
| ✅ | Lower priorities use the idle connections of a download that waits for its last articles | [#1136](https://github.com/nzbgetcom/nzbget/pull/1136) |
| ✅ | Sharp icons in the web-interface with a screen scaling of 125 % and 150 % | [#1139](https://github.com/nzbgetcom/nzbget/pull/1139) |
| ✅ | No crash while starting if a quota is set | [#1142](https://github.com/nzbgetcom/nzbget/pull/1142) |
| ✅ | No crash at the start with obsolete options | [#1164](https://github.com/nzbgetcom/nzbget/pull/1164) |
| 🟡 | [Other websites cannot send commands](#other-websites-cannot-send-commands) | [#1135](https://github.com/nzbgetcom/nzbget/pull/1135) |
| 🟡 | [Web-interface built into the program](#web-interface-built-into-the-program) | [#1137](https://github.com/nzbgetcom/nzbget/pull/1137) |
| 🟡 | [Articles that always fail are given up](#articles-that-always-fail-are-given-up) | [#1138](https://github.com/nzbgetcom/nzbget/pull/1138) |
| 🟡 | [A full disk does not destroy saved data](#a-full-disk-does-not-destroy-saved-data) | [#1141](https://github.com/nzbgetcom/nzbget/pull/1141) |
| 🟡 | [NZB file deleted after the download](#nzb-file-deleted-after-the-download) | [#1144](https://github.com/nzbgetcom/nzbget/pull/1144) |
| 🟡 | [New options of each version](#new-options-of-each-version) | [#1145](https://github.com/nzbgetcom/nzbget/pull/1145) |
| 🟡 | [ScriptDir and InterDir can be empty](#scriptdir-and-interdir-can-be-empty) | [#1146](https://github.com/nzbgetcom/nzbget/pull/1146) |
| 🟡 | [Dark theme without white parts](#dark-theme-without-white-parts) | [#1147](https://github.com/nzbgetcom/nzbget/pull/1147) |
| 🟡 | [Smaller browser icons](#smaller-browser-icons) | [#1148](https://github.com/nzbgetcom/nzbget/pull/1148) |
| 🟡 | [Subfolders of NzbDir can be ignored](#subfolders-of-nzbdir-can-be-ignored) | [#1149](https://github.com/nzbgetcom/nzbget/pull/1149) |
| 🟡 | [Current jQuery, smaller Bootstrap](#current-jquery-smaller-bootstrap) | [#1151](https://github.com/nzbgetcom/nzbget/pull/1151) |
| 🟡 | [Charts without old libraries](#charts-without-old-libraries) | [#1152](https://github.com/nzbgetcom/nzbget/pull/1152) |
| 🟡 | [Remaining time in the browser tab](#remaining-time-in-the-browser-tab) | [#1153](https://github.com/nzbgetcom/nzbget/pull/1153) |
| 🟡 | [Unused functions and texts](#unused-functions-and-texts) | [#1154](https://github.com/nzbgetcom/nzbget/pull/1154) |
| 🟡 | [One library for regular expressions](#one-library-for-regular-expressions) | [#1155](https://github.com/nzbgetcom/nzbget/pull/1155) |
| 🟡 | [Speed in the Windows tray](#speed-in-the-windows-tray) | [#1156](https://github.com/nzbgetcom/nzbget/pull/1156) |
| 🟡 | [Icons as SVG, classic or flat](#icons-as-svg-classic-or-flat) | [#1157](https://github.com/nzbgetcom/nzbget/pull/1157) |
| 🟡 | [Cut-off NZB files are noticed at once](#cut-off-nzb-files-are-noticed-at-once) | [#1158](https://github.com/nzbgetcom/nzbget/pull/1158) |
| 🟡 | [Buttons stay visible](#buttons-stay-visible) | [#1159](https://github.com/nzbgetcom/nzbget/pull/1159) |
| 🟡 | [Volume of today and what is left of the daily quota](#strip-with-live-graph) | [#1160](https://github.com/nzbgetcom/nzbget/pull/1160) |
| 🟡 | [Two downloads never get the same number](#numbers-used-by-two-threads) | [#1163](https://github.com/nzbgetcom/nzbget/pull/1163) |
| 🟡 | [RAR archives with encrypted file names](#rar-archives-with-encrypted-file-names) | [#1165](https://github.com/nzbgetcom/nzbget/pull/1165) |
| 🟡 | [No crash when deleting during post-processing](#no-crash-when-deleting-during-post-processing) | [#1166](https://github.com/nzbgetcom/nzbget/pull/1166) |
| 🟡 | [Repair without the main par2 file](#repair-without-the-main-par2-file) | [#1167](https://github.com/nzbgetcom/nzbget/pull/1167) |
| 🟡 | [Repair looks into all files](#repair-looks-into-all-files) | [#1168](https://github.com/nzbgetcom/nzbget/pull/1168) |
| 🟡 | [Downloads do not pause because of a leftover file](#downloads-do-not-pause-because-of-a-leftover-file) | [#1169](https://github.com/nzbgetcom/nzbget/pull/1169) |
| 🟡 | [Split files on a full disk](#split-files-on-a-full-disk) | [#1170](https://github.com/nzbgetcom/nzbget/pull/1170) |
| 🟡 | [Copying to a full disk](#copying-to-a-full-disk) | [#1171](https://github.com/nzbgetcom/nzbget/pull/1171) |
| 🟡 | [NZB file by URL on a full disk](#nzb-file-by-url-on-a-full-disk) | [#1172](https://github.com/nzbgetcom/nzbget/pull/1172) |
| 🟡 | [Unpacking again with existing folders](#unpacking-again-with-existing-folders) | [#1173](https://github.com/nzbgetcom/nzbget/pull/1173) |
| 🟡 | [Tests do not fail at random](#tests-do-not-fail-at-random) | [#1174](https://github.com/nzbgetcom/nzbget/pull/1174) |
| 🟡 | [Settings on a full disk](#settings-on-a-full-disk) | [#1175](https://github.com/nzbgetcom/nzbget/pull/1175) |
| 🟡 | [Damaged files are checked in seconds](#damaged-files-are-checked-in-seconds) | [par2cmdline-turbo #11](https://github.com/nzbgetcom/par2cmdline-turbo/pull/11) |

## Breaking changes compared to upstream

What works differently after changing from upstream to this fork. Everything else is new or optional.

| | What is different | Who notices it | What to do |
|---|---|---|---|
| ⚠️ | The option `CertStore` does not exist any more. Windows: root certificates are downloaded and only kept in memory. Other systems: those of the system | Anyone with own root certificates, e.g. of a company. Extensions that use `NZBOP_CERTSTORE` | Add the certificate to the system. On Windows that is not possible: set `CertVerification` of this server to `None` |
| ⚠️ | Only English and German | Anyone who uses another language: the web-interface is in German if the browser is, otherwise in English | Add the language to the list `__LOCALES__` in `webui/locales.source.json` and build it |
| ⚠️ | Files of the web-interface on the disk are ignored (`WebDir`, `ConfigTemplate`), and there is no update from within the web-interface | Anyone who changed the web-interface | Build with `EMBED_WEBUI=OFF`. For an update replace the program |
| ⚠️ | API: requests from a browser page of another website need a `Content-Type` | Own web pages that use the API | Send `Content-Type: application/json` |
| ⚠️ | jQuery 4 and only a part of Bootstrap 2 | Scripts in the browser that change the web-interface | Adapt them |
| ⚠️ | Windows: only `nzbget.exe`, no setup and not signed | Anyone who uses the setup of upstream | Replace `nzbget.exe` by hand |

**Not breaking, but good to know:**

- **NZB files:** with `NzbCleanupDisk=yes` they are deleted right after a successful download and not only with the entry in the history, so "Download again" does not work for these. The option is `no` if it is not set, but `yes` in the `nzbget.conf` that comes with NZBGet, here and in upstream.
- **Actions in the dialog of a download** are only for this one. In upstream they are for all selected downloads if this one is selected too. For several downloads use the buttons above the list.
- **Windows, only 64-bit:** on purpose, nobody should use a 32-bit program any more. ASLR puts a program at random addresses to make attacks harder, and with 32 bits there are too few addresses for good protection.

**↩️ Going back to upstream:** change `nzbget.conf` first, otherwise upstream pauses all downloads:

1. Delete `NzbDirSubdirs`, `TrayIcons`, `TraySpeedStyle` and `TraySpeedColor`. Upstream does not know them.
2. Set `CertStore` again, on Windows to `${AppDir}\cacert.pem`, and put the file there. Upstream needs it for `CertCheck=yes`.

The queue, the history and the statistics have the same format.

## Differences in `develop`

Merged changes are not listed here any more, because they are no difference. In the column "Upstream" 🟡 marks an open pull request there. In the last column ⚠️ is a [breaking change](#breaking-changes-compared-to-upstream), and ↩️ is only a problem if you go back to upstream.

Sorted by what can still go upstream:

1. **[Offered to upstream](#offered-to-upstream):** there is an open pull request
2. **[Not offered yet](#not-offered-yet):** the easiest ones first
3. **[Only for this fork](#only-for-this-fork):** does not fit upstream

### Offered to upstream

First the changes for issues that upstream has asked for, then other fixes, then the rest from small to large.

| Change | Upstream | Kind | Lines | Size | Fork | Breaking |
|---|---|---|---|---|---|---|
| [Cut-off NZB files are noticed at once](#cut-off-nzb-files-are-noticed-at-once) | 🟡 [#1158](https://github.com/nzbgetcom/nzbget/pull/1158) | Fix, [issue #1099](https://github.com/nzbgetcom/nzbget/issues/1099) | +173 | 0 | [#102](https://github.com/isarrider/nzbget/pull/102) | – |
| [Damaged files are checked in seconds](#damaged-files-are-checked-in-seconds) | 🟡 [par2cmdline-turbo #11](https://github.com/nzbgetcom/par2cmdline-turbo/pull/11) | Fix, [issue #1098](https://github.com/nzbgetcom/nzbget/issues/1098) | +222&nbsp;−4 | 0 | [#103](https://github.com/isarrider/nzbget/pull/103) | – |
| [Buttons stay visible](#buttons-stay-visible) | 🟡 [#1159](https://github.com/nzbgetcom/nzbget/pull/1159) | Feature, [issue #765](https://github.com/nzbgetcom/nzbget/issues/765) | +117&nbsp;−5 | +4&nbsp;KB | [#101](https://github.com/isarrider/nzbget/pull/101) | – |
| [Split files on a full disk](#split-files-on-a-full-disk) | 🟡 [#1170](https://github.com/nzbgetcom/nzbget/pull/1170) | Fix | +51&nbsp;−15 | 0 | [#146](https://github.com/isarrider/nzbget/pull/146) | – |
| [Repair looks into all files](#repair-looks-into-all-files) | 🟡 [#1168](https://github.com/nzbgetcom/nzbget/pull/1168) | Fix | +21&nbsp;−2 | +4&nbsp;KB | [#138](https://github.com/isarrider/nzbget/pull/138) | – |
| [Downloads do not pause because of a leftover file](#downloads-do-not-pause-because-of-a-leftover-file) | 🟡 [#1169](https://github.com/nzbgetcom/nzbget/pull/1169) | Fix | +111 | 0 | [#136](https://github.com/isarrider/nzbget/pull/136) | – |
| [Repair without the main par2 file](#repair-without-the-main-par2-file) | 🟡 [#1167](https://github.com/nzbgetcom/nzbget/pull/1167) | Fix | +75&nbsp;−3 | 0 | [#140](https://github.com/isarrider/nzbget/pull/140) | – |
| [No crash when deleting during post-processing](#no-crash-when-deleting-during-post-processing) | 🟡 [#1166](https://github.com/nzbgetcom/nzbget/pull/1166) | Fix | +29&nbsp;−15 | 0 | [#131](https://github.com/isarrider/nzbget/pull/131) | – |
| [RAR archives with encrypted file names](#rar-archives-with-encrypted-file-names) | 🟡 [#1165](https://github.com/nzbgetcom/nzbget/pull/1165) | Fix | +76&nbsp;−67 | 0 | [#139](https://github.com/isarrider/nzbget/pull/139) | – |
| [Settings on a full disk](#settings-on-a-full-disk) | 🟡 [#1175](https://github.com/nzbgetcom/nzbget/pull/1175) | Fix | +159&nbsp;−19 | +8&nbsp;KB | [#148](https://github.com/isarrider/nzbget/pull/148) | – |
| [Unpacking again with existing folders](#unpacking-again-with-existing-folders) | 🟡 [#1173](https://github.com/nzbgetcom/nzbget/pull/1173) | Fix | +89&nbsp;−18 | 0 | [#150](https://github.com/isarrider/nzbget/pull/150) | – |
| [NZB file by URL on a full disk](#nzb-file-by-url-on-a-full-disk) | 🟡 [#1172](https://github.com/nzbgetcom/nzbget/pull/1172) | Fix | +23&nbsp;−4 | 0 | [#149](https://github.com/isarrider/nzbget/pull/149) | – |
| [Tests do not fail at random](#tests-do-not-fail-at-random) | 🟡 [#1174](https://github.com/nzbgetcom/nzbget/pull/1174) | Tests | +12&nbsp;−3 | 0 | [#151](https://github.com/isarrider/nzbget/pull/151) | – |
| [Copying to a full disk](#copying-to-a-full-disk) | 🟡 [#1171](https://github.com/nzbgetcom/nzbget/pull/1171) | Fix | +61&nbsp;−5 | 0 | [#147](https://github.com/isarrider/nzbget/pull/147) | – |
| [A full disk does not destroy saved data](#a-full-disk-does-not-destroy-saved-data) | 🟡 [#1141](https://github.com/nzbgetcom/nzbget/pull/1141) | Fix | +239&nbsp;−9 | 0 | [#52](https://github.com/isarrider/nzbget/pull/52) | – |
| [Articles that always fail are given up](#articles-that-always-fail-are-given-up) | 🟡 [#1138](https://github.com/nzbgetcom/nzbget/pull/1138) | Fix | +205&nbsp;−7 | +4&nbsp;KB | [#17](https://github.com/isarrider/nzbget/pull/17), [#66](https://github.com/isarrider/nzbget/pull/66) | – |
| [Other websites cannot send commands](#other-websites-cannot-send-commands) | 🟡 [#1135](https://github.com/nzbgetcom/nzbget/pull/1135) | Fix | +79&nbsp;−6 | 0 | [#11](https://github.com/isarrider/nzbget/pull/11) | [⚠️](#breaking-changes-compared-to-upstream) |
| [Dark theme without white parts](#dark-theme-without-white-parts) | 🟡 [#1147](https://github.com/nzbgetcom/nzbget/pull/1147) | Fix | +44&nbsp;−17 | 0 | [#36](https://github.com/isarrider/nzbget/pull/36), [#37](https://github.com/isarrider/nzbget/pull/37) | – |
| [Remaining time in the browser tab](#remaining-time-in-the-browser-tab) | 🟡 [#1153](https://github.com/nzbgetcom/nzbget/pull/1153) | Small | +68&nbsp;−4 | 0 | [#77](https://github.com/isarrider/nzbget/pull/77), [#105](https://github.com/isarrider/nzbget/pull/105) | – |
| [Smaller browser icons](#smaller-browser-icons) | 🟡 [#1148](https://github.com/nzbgetcom/nzbget/pull/1148) | Small | +4&nbsp;−14 | −68&nbsp;KB | [#40](https://github.com/isarrider/nzbget/pull/40) | – |
| [NZB file deleted after the download](#nzb-file-deleted-after-the-download) | 🟡 [#1144](https://github.com/nzbgetcom/nzbget/pull/1144) | Small | +20&nbsp;−5 | 0 | [#26](https://github.com/isarrider/nzbget/pull/26) | – |
| [Subfolders of NzbDir can be ignored](#subfolders-of-nzbdir-can-be-ignored) | 🟡 [#1149](https://github.com/nzbgetcom/nzbget/pull/1149) | Small | +23&nbsp;−2 | 0 | [#27](https://github.com/isarrider/nzbget/pull/27) | [↩️](#breaking-changes-compared-to-upstream) |
| [ScriptDir and InterDir can be empty](#scriptdir-and-interdir-can-be-empty) | 🟡 [#1146](https://github.com/nzbgetcom/nzbget/pull/1146) | Small | +64&nbsp;−16 | −8&nbsp;KB | [#21](https://github.com/isarrider/nzbget/pull/21), [#22](https://github.com/isarrider/nzbget/pull/22) | – |
| [New options of each version](#new-options-of-each-version) | 🟡 [#1145](https://github.com/nzbgetcom/nzbget/pull/1145) | Medium | +311&nbsp;−7 | +4&nbsp;KB | [#56](https://github.com/isarrider/nzbget/pull/56), [#73](https://github.com/isarrider/nzbget/pull/73) | – |
| [Icons as SVG, classic or flat](#icons-as-svg-classic-or-flat) | 🟡 [#1157](https://github.com/nzbgetcom/nzbget/pull/1157) | Medium | +443&nbsp;−516 | −64&nbsp;KB | [#33](https://github.com/isarrider/nzbget/pull/33), [#58](https://github.com/isarrider/nzbget/pull/58), [#60](https://github.com/isarrider/nzbget/pull/60) | – |
| [Charts without old libraries](#charts-without-old-libraries) | 🟡 [#1152](https://github.com/nzbgetcom/nzbget/pull/1152) | Medium | +293&nbsp;−10,170 | −128&nbsp;KB | [#39](https://github.com/isarrider/nzbget/pull/39) | – |
| [Current jQuery, smaller Bootstrap](#current-jquery-smaller-bootstrap) | 🟡 [#1151](https://github.com/nzbgetcom/nzbget/pull/1151) | Large | +7,984&nbsp;−10,361 | −16&nbsp;KB | [#45](https://github.com/isarrider/nzbget/pull/45), [#48](https://github.com/isarrider/nzbget/pull/48) | [⚠️](#breaking-changes-compared-to-upstream) |
| [Speed in the Windows tray](#speed-in-the-windows-tray) | 🟡 [#1156](https://github.com/nzbgetcom/nzbget/pull/1156) | Large | +1,079&nbsp;−110 | +8&nbsp;KB | [#57](https://github.com/isarrider/nzbget/pull/57), [#65](https://github.com/isarrider/nzbget/pull/65) | [↩️](#breaking-changes-compared-to-upstream) |
| [Web-interface built into the program](#web-interface-built-into-the-program) | 🟡 [#1137](https://github.com/nzbgetcom/nzbget/pull/1137) | Large | +1,057&nbsp;−179 | +1,620&nbsp;KB | [#5](https://github.com/isarrider/nzbget/pull/5), [#6](https://github.com/isarrider/nzbget/pull/6), [#18](https://github.com/isarrider/nzbget/pull/18) | [⚠️](#breaking-changes-compared-to-upstream) |
| [One library for regular expressions](#one-library-for-regular-expressions) | 🟡 [#1155](https://github.com/nzbgetcom/nzbget/pull/1155) | Clean-up | +113&nbsp;−11,278 | +105&nbsp;KB | [#91](https://github.com/isarrider/nzbget/pull/91) | – |
| [Unused functions and texts](#unused-functions-and-texts) | 🟡 [#1154](https://github.com/nzbgetcom/nzbget/pull/1154) | Clean-up | +4&nbsp;−250 | −4&nbsp;KB | [#90](https://github.com/isarrider/nzbget/pull/90) | – |

### Not offered yet

🟢 small and independent, 🟡 more work or something has to come first, 🔴 large or builds on other changes.

| | Change | What is needed for upstream | Lines | Size | Fork | Breaking |
|---|---|---|---|---|---|---|
| 🟢 | [API: progress is not a random number](#damaged-files-are-checked-in-seconds) | One line, a small bug | +1&nbsp;−1 | 0 | [#103](https://github.com/isarrider/nzbget/pull/103) | – |
| 🟢 | [No crash with old options and percent signs](#no-crash-with-old-options-and-percent-signs) | The crash at the start is ✅ merged ([#1164](https://github.com/nzbgetcom/nzbget/pull/1164)). Left: one small commit for the percent sign | +217&nbsp;−125 | 0 | [#120](https://github.com/isarrider/nzbget/pull/120) | – |
| 🟢 | [Numbers used by two threads](#numbers-used-by-two-threads) | The numbers are offered: 🟡 [#1163](https://github.com/nzbgetcom/nzbget/pull/1163). Left: two small commits | +291&nbsp;−23 | 0 | [#123](https://github.com/isarrider/nzbget/pull/123) | – |
| 🟢 | [Browser tab is updated in the background](#remaining-time-in-the-browser-tab) | One place in `index.js`. A bug there too | +60 | 0 | [#105](https://github.com/isarrider/nzbget/pull/105) | – |
| 🟢 | [Right day after midnight and after 2033](#right-day-after-midnight-and-after-2033) | A few lines in five files. The same bugs there | +72&nbsp;−38 | 0 | [#117](https://github.com/isarrider/nzbget/pull/117) | – |
| 🟢 | [Adding a download during a reload](#adding-a-download-during-a-reload) | Four files. The same bug there, and adding is faster | +98&nbsp;−16 | +4&nbsp;KB | [#116](https://github.com/isarrider/nzbget/pull/116) | – |
| 🟢 | [Small findings of the review](#small-findings-of-the-review) | Each finding is its own commit. All but one are bugs there too | +30&nbsp;−12 | 0 | [#115](https://github.com/isarrider/nzbget/pull/115) | – |
| 🟢 | [Build number](#build-number) | Two places. The link to the commit has to point to upstream | +110&nbsp;−5 | 0 | [#106](https://github.com/isarrider/nzbget/pull/106) | – |
| 🟡 | [Daily backup of the statistics](#daily-backup-of-the-statistics) | The branch is ready, but needs [#1141](https://github.com/nzbgetcom/nzbget/pull/1141) first | +362&nbsp;−22 | +4&nbsp;KB | [#54](https://github.com/isarrider/nzbget/pull/54) | – |
| 🟡 | [Colors of the themes in one file](#colors-of-the-themes-in-one-file) | Replaces two files of upstream. Better after [#1147](https://github.com/nzbgetcom/nzbget/pull/1147), and without "Modern" and "Black" | +1,206&nbsp;−1,405 | 0 | [#134](https://github.com/isarrider/nzbget/pull/134) | – |
| 🟡 | [Theme "Black" for OLED, "Auto" like the system](#appearance) | Without the rest of "Appearance". Better after [#1147](https://github.com/nzbgetcom/nzbget/pull/1147) | +81&nbsp;−4 | 0 | [#41](https://github.com/isarrider/nzbget/pull/41), [#49](https://github.com/isarrider/nzbget/pull/49) | – |
| 🟡 | [Actions as buttons](#actions-as-buttons) | Easy to move over, but it changes how "Actions" works, so upstream has to want it | +92&nbsp;−37 | 0 | [#82](https://github.com/isarrider/nzbget/pull/82) | – |
| 🟡 | [Less CPU for the web-interface](#less-cpu-for-the-web-interface) | Only the parts for pages that upstream has too, and a new measurement | +112&nbsp;−23 | 0 | [#85](https://github.com/isarrider/nzbget/pull/85) | – |
| 🟡 | [Parts of each file](#parts-of-each-file) | Stands alone and few conflicts, but about 700 lines and a new API method | +729&nbsp;−7 | +12&nbsp;KB | [#64](https://github.com/isarrider/nzbget/pull/64) | – |
| 🟡 | [Lists without pages](#lists-without-pages) | Changes the table of all lists, about 400 lines | +426&nbsp;−56 | 0 | [#95](https://github.com/isarrider/nzbget/pull/95) | – |
| 🔴 | [Page "Status and Statistics"](#page-status-and-statistics) | Needs [#1152](https://github.com/nzbgetcom/nzbget/pull/1152) first, and replaces a dialog of upstream | +533&nbsp;−1,172 | 0 | [#50](https://github.com/isarrider/nzbget/pull/50), [#55](https://github.com/isarrider/nzbget/pull/55), [#111](https://github.com/isarrider/nzbget/pull/111) | – |
| 🔴 | [Steps and result of the repair](#steps-and-result-of-the-repair) | Changes the par-check and the list, and needs a new API method | +934&nbsp;−14 | +12&nbsp;KB | [#70](https://github.com/isarrider/nzbget/pull/70), [#78](https://github.com/isarrider/nzbget/pull/78) | – |
| 🔴 | [Comparison with the par2 file while loading](#comparison-with-the-par2-file-while-loading) | Needs "Steps and result of the repair" first. Without the display it could stand alone | +1,251&nbsp;−79 | +40&nbsp;KB | [#130](https://github.com/isarrider/nzbget/pull/130) | – |
| 🔴 | [Files in the list of downloads](#files-in-the-list-of-downloads) | Needs "Parts of each file" and "Steps and result of the repair" first | +1,910&nbsp;−309 | +20&nbsp;KB | [#75](https://github.com/isarrider/nzbget/pull/75), [#79](https://github.com/isarrider/nzbget/pull/79), [#107](https://github.com/isarrider/nzbget/pull/107), [#112](https://github.com/isarrider/nzbget/pull/112), [#114](https://github.com/isarrider/nzbget/pull/114), [#141](https://github.com/isarrider/nzbget/pull/141) | – |
| 🔴 | [Strip with live graph](#strip-with-live-graph) | Needs "Status and Statistics" first. Its quota is offered: 🟡 [#1160](https://github.com/nzbgetcom/nzbget/pull/1160) | +1,047&nbsp;−149 | +4&nbsp;KB | [#59](https://github.com/isarrider/nzbget/pull/59), [#67](https://github.com/isarrider/nzbget/pull/67), [#72](https://github.com/isarrider/nzbget/pull/72), [#96](https://github.com/isarrider/nzbget/pull/96), [#104](https://github.com/isarrider/nzbget/pull/104) | – |
| 🔴 | [Panel to pause and limit the speed](#panel-to-pause-and-limit-the-speed) | Needs the strip first, and replaces the menu in the top bar | +1,039&nbsp;−415 | +8&nbsp;KB | [#92](https://github.com/isarrider/nzbget/pull/92), [#93](https://github.com/isarrider/nzbget/pull/93) | – |

### Only for this fork

| Change | Why not upstream | Lines | Size | Fork | Breaking |
|---|---|---|---|---|---|
| [Appearance](#appearance) | The look "Modern" and the flat icons are a matter of taste and would have to be maintained twice | +877&nbsp;−155 | +4&nbsp;KB | [#38](https://github.com/isarrider/nzbget/pull/38), [#41](https://github.com/isarrider/nzbget/pull/41), [#43](https://github.com/isarrider/nzbget/pull/43), [#46](https://github.com/isarrider/nzbget/pull/46), [#49](https://github.com/isarrider/nzbget/pull/49), [#80](https://github.com/isarrider/nzbget/pull/80) | – |
| [Root certificates downloaded, with a seal](#root-certificates-downloaded-with-a-seal) | Removes the option `CertStore`, and downloads a file at every start | +3,072&nbsp;−618 | +104&nbsp;KB | [#8](https://github.com/isarrider/nzbget/pull/8), [#9](https://github.com/isarrider/nzbget/pull/9), [#28](https://github.com/isarrider/nzbget/pull/28), [#71](https://github.com/isarrider/nzbget/pull/71), [#76](https://github.com/isarrider/nzbget/pull/76), [#81](https://github.com/isarrider/nzbget/pull/81) | [⚠️](#breaking-changes-compared-to-upstream) |
| [Update check for this fork](#update-check-for-this-fork) | Asks for the news of this fork | +781&nbsp;−657 | 0 | [#121](https://github.com/isarrider/nzbget/pull/121), [#127](https://github.com/isarrider/nzbget/pull/127), [#135](https://github.com/isarrider/nzbget/pull/135) | – |
| [Only English and German](#only-english-and-german) | Upstream is for people with other languages too | +35&nbsp;−22 | −824&nbsp;KB | [#118](https://github.com/isarrider/nzbget/pull/118), [#122](https://github.com/isarrider/nzbget/pull/122) | [⚠️](#breaking-changes-compared-to-upstream) |

### About the numbers

**Lines:** added and removed lines of the pull requests in the row, as GitHub counts them. "Code only" in the details is without tests, documentation and option texts. Later pull requests can change lines of earlier ones again, so the difference to upstream is smaller.

**Size:** how much larger or smaller the program became with these pull requests. Measured with the Linux version (64-bit, Release, without debug symbols), which grows in steps of 4 KB, so "0" can also be a little more or less. On Windows it can differ, for example for the regular expressions: there the old library was part of the program, on Linux it belongs to the system.

The program is about 0.8 MB larger because of the built-in files. The download engine is the same as upstream, except for [articles that always fail](#articles-that-always-fail-are-given-up). The format of the queue files is the same.

The API has six methods more: [`fileparts`](docs/api/FILEPARTS.md), [`completedfiles`](docs/api/COMPLETEDFILES.md), [`repairinfo`](docs/api/REPAIRINFO.md), [`certificates`](docs/api/CERTIFICATES.md), [`confirmcertificates`](docs/api/CONFIRMCERTIFICATES.md) and [`downloadcertificates`](docs/api/DOWNLOADCERTIFICATES.md). The method `status` has some fields more, and `config` the read-only value `Build`.

The workflow *windows build* makes only the 64-bit `nzbget.exe` and uploads it without a zip file, no setup. The workflow *tests* runs only on Windows and Linux, and a new run cancels the older one of the same branch.

Three workflows only exist in this fork: *web-interface* [tests all pages with Chrome, Firefox and Safari](docs/WEBUI_TESTING.md) and [130 downloads with repair, renaming and unpacking](docs/FUNCTIONAL_TESTING.md), *upstream check* [looks every night if new changes of upstream fit](docs/UPSTREAM_CHECK.md), and *weekly checks* [looks for mistakes with memory and threads](docs/WEEKLY_CHECKS.md).

More details: [built-in web-interface](docs/LINUX.md#built-in-web-interface), [files needed next to `nzbget.exe`](docs/WINDOWS.md#7-files-needed-next-to-nzbgetexe).

### Branches of the upstream pull requests

Each branch has only this one change on top of the upstream version, except [#1151](https://github.com/nzbgetcom/nzbget/pull/1151):

- **[#1135](https://github.com/nzbgetcom/nzbget/pull/1135):** `fix/rpc-csrf-content-type`
- **[#1137](https://github.com/nzbgetcom/nzbget/pull/1137):** `feature/built-in-webui`. This fork ignores the files on disk, so expect conflicts, e.g. in `daemon/remote/WebServer.cpp`, after upstream has merged it: keep the version of this fork.
- **[#1138](https://github.com/nzbgetcom/nzbget/pull/1138):** `bugfix/endless-article-retry`
- **[#1141](https://github.com/nzbgetcom/nzbget/pull/1141):** `bugfix/keep-state-files-on-full-disk`
- **[#1144](https://github.com/nzbgetcom/nzbget/pull/1144):** `feature/delete-nzb-after-success`
- **[#1145](https://github.com/nzbgetcom/nzbget/pull/1145):** `feature/new-options-page`
- **[#1146](https://github.com/nzbgetcom/nzbget/pull/1146):** `feature/allow-empty-script-and-inter-dir`
- **[#1147](https://github.com/nzbgetcom/nzbget/pull/1147):** `bugfix/dark-theme-white-parts`
- **[#1148](https://github.com/nzbgetcom/nzbget/pull/1148):** `feature/svg-favicon`
- **[#1149](https://github.com/nzbgetcom/nzbget/pull/1149):** `feature/nzbdir-ignore-subdirs`
- **[#1151](https://github.com/nzbgetcom/nzbget/pull/1151):** `feature/current-jquery`. It contains the change of [#1152](https://github.com/nzbgetcom/nzbget/pull/1152), because the old chart library does not work with a current jQuery, so [#1152](https://github.com/nzbgetcom/nzbget/pull/1152) has to be merged first.
- **[#1152](https://github.com/nzbgetcom/nzbget/pull/1152):** `feature/charts-without-libraries`. Conflicts with [#1145](https://github.com/nzbgetcom/nzbget/pull/1145) in one place in `webui/index.html`.
- **[#1153](https://github.com/nzbgetcom/nzbget/pull/1153):** `feature/remaining-time-in-title`
- **[#1154](https://github.com/nzbgetcom/nzbget/pull/1154):** `chore/remove-unused-code`
- **[#1155](https://github.com/nzbgetcom/nzbget/pull/1155):** `feature/single-regex-library`
- **[#1156](https://github.com/nzbgetcom/nzbget/pull/1156):** `feature/tray-speed-icon`. Off by default there (`TrayIcons=nzbget`), in this fork it is on.
- **[#1157](https://github.com/nzbgetcom/nzbget/pull/1157):** `feature/svg-icons-files`. Only the classic icons, in `webui/img/icons`. This fork has them in `webui/img/classic`, so after upstream has merged it: keep the version of this fork and delete the second copies.
- **[#1158](https://github.com/nzbgetcom/nzbget/pull/1158):** `bugfix/unlisted-segments-health`. The same code as in this fork
- **[#1159](https://github.com/nzbgetcom/nzbget/pull/1159):** `feature/list-buttons-stay-visible`. Other code than in this fork, because the page selection is above the list there. After upstream has merged it: keep the version of this fork
- **[#1160](https://github.com/nzbgetcom/nzbget/pull/1160):** `feature/show-daily-quota`. Only the volume of today and the daily quota, in the top bar and the statistics dialog, because upstream has no strip. After upstream has merged it: keep the version of this fork
- **[#1163](https://github.com/nzbgetcom/nzbget/pull/1163):** `bugfix/unique-download-ids`. The same code as in this fork, plus a unit test
- **[#1165](https://github.com/nzbgetcom/nzbget/pull/1165):** `bugfix/rar-header-decryption`
- **[#1166](https://github.com/nzbgetcom/nzbget/pull/1166):** `bugfix/post-delete-crash`
- **[#1167](https://github.com/nzbgetcom/nzbget/pull/1167):** `bugfix/missing-main-par`
- **[#1168](https://github.com/nzbgetcom/nzbget/pull/1168):** `bugfix/par-scan-other-files`
- **[#1169](https://github.com/nzbgetcom/nzbget/pull/1169):** `bugfix/unfinished-par-files`
- **[#1170](https://github.com/nzbgetcom/nzbget/pull/1170):** `bugfix/join-files-on-full-disk`
- **[#1171](https://github.com/nzbgetcom/nzbget/pull/1171):** `bugfix/copy-errors`
- **[#1172](https://github.com/nzbgetcom/nzbget/pull/1172):** `bugfix/url-write-errors`
- **[#1173](https://github.com/nzbgetcom/nzbget/pull/1173):** `bugfix/merge-unpacked-folders`
- **[#1174](https://github.com/nzbgetcom/nzbget/pull/1174):** `bugfix/random-test-failure`. Only the unit test, the crash of the test news server is not offered yet
- **[#1175](https://github.com/nzbgetcom/nzbget/pull/1175):** `bugfix/save-config-safely`
- **[par2cmdline-turbo #11](https://github.com/nzbgetcom/par2cmdline-turbo/pull/11):** `bugfix/damaged-files-with-empty-blocks` in the fork of the library. After the merge upstream needs a new version of it (`PAR2_TURBO_VERSION_TAG` in `cmake/par2-turbo.cmake`), then the patch of this fork can go

The same fix is also offered to the projects that this library comes from. NZBGet does not use them directly, so #11 is still needed:

- **[animetosho/par2cmdline-turbo #63](https://github.com/animetosho/par2cmdline-turbo/pull/63):** `bugfix/empty-blocks`
- **[Parchive/par2cmdline #435](https://github.com/Parchive/par2cmdline/pull/435):** `bugfix/empty-blocks-parchive`

`feature/statistics-backup` (daily backup of the statistics) needs the code of [#1141](https://github.com/nzbgetcom/nzbget/pull/1141). It can be offered after upstream has merged that one.

`feature/read-path` (larger read size in the old download engine) is only kept for reference: upstream removed that engine in [#1131](https://github.com/nzbgetcom/nzbget/pull/1131).

## Details of the changes

In the same order as the tables above.

### Cut-off NZB files are noticed at once

NZB files that list only the first parts of each file:

- **Upstream:** Looks complete, the health is 100%. Everything is loaded, and then the unpacking fails. Reported in [issue #1099](https://github.com/nzbgetcom/nzbget/issues/1099)
- **This fork:** The number of parts in the subject is compared with the listed ones, and the missing parts count. So the health is right from the start, and `HealthCheck` can stop the download before anything is loaded. If the number in the subject is wrong, which happens in obfuscated posts, it is ignored
- **Lines, code only:** +95

### Buttons stay visible

- **Upstream:** The buttons above a list and the header of the table scroll away. To move a download from the end of a long list you have to scroll back up first. Requested in [issue #765](https://github.com/nzbgetcom/nzbget/issues/765)
- **This fork:** They stay at the upper edge, for downloads, history and messages. Not on phones, there is too little space
- **Lines, code only:** +48 −5

### A full disk does not destroy saved data

Queue, history, feeds and statistics (`QueueDir`) when the disk is full:

- **Upstream:** The failed write is not noticed, and the empty file replaces the good one. After a restart everything is gone
- **This fork:** The old files stay until the new ones are written completely, and the save is repeated once there is space
- **Lines, code only:** +73 −9

### Articles that always fail are given up

Articles whose connection always fails:

- **Upstream:** Requested without limit, and a backup server with a higher `Level` is not asked
- **This fork:** If the server drops the connection for an article 3 times after the login, or does not answer, the next server is asked. Without another server the article fails. If a server cannot be reached or refuses the login, nothing is counted: the articles wait until it works again
- **Lines, code only:** +66 −7

### Other websites cannot send commands

RPC requests by POST from a website in the browser, without `Content-Type`:

- **Upstream:** Accepted, so another website could send commands to NZBGet
- **This fork:** Refused with status 400. Programs and scripts are not affected, because only browsers send the header `Origin`
- **Lines, code only:** +51 −3

### Dark theme without white parts

Progress bars, active tab, page buttons, dividing lines, and the check marks on phones:

- **Upstream:** White or light grey, the check mark on phones is black
- **This fork:** Fit the dark theme
- **Lines, code only:** +44 −17

### Remaining time in the browser tab

Title of the browser tab, option `WindowTitle` of the web-interface:

- **Upstream:** Number of downloads and speed
- **This fork:** Remaining time first, then speed and number of downloads, e.g. `4m 35s - 61.2 MB/s - [3] NZBGet`. An own title is kept. While the tab is in the background, the title is updated every 10 seconds. Before, the browser slowed this down, up to nearly an hour between two updates

### Smaller browser icons

Icons for tabs and for the home screen of phones:

- **Upstream:** Two PNG images and one ICO, 91 KB
- **This fork:** `nzbget.svg` for tabs, one small PNG for phones and the ICO for older browsers, 21 KB in addition to the SVG that was already there
- **Lines, code only:** +4 −14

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

### `ScriptDir` and `InterDir` can be empty

Empty `ScriptDir` or `InterDir`:

- **Upstream:** Gives a warning at every start
- **This fork:** Both folders can be turned off without a warning. Empty `ScriptDir`: scripts are off, nothing is loaded or can be installed. Empty `InterDir`: files are downloaded directly into `DestDir`
- **Lines, code only:** +22 −10

### New options of each version

Page "New options" in the settings:

- **Upstream:** A label "new" at options that are missing in the own configuration file
- **This fork:** Also a page that shows for each version which options are new, which have another default value, which work differently and which are gone, next to the own value
- **Lines, code only:** +231 −7
- **Proposed upstream:** [#1145](https://github.com/nzbgetcom/nzbget/pull/1145): without the options that only this fork has

### Icons as SVG, classic or flat

Icons, logo and download animation in the web-interface:

- **Upstream:** PNG images in one style
- **This fork:** SVG, sharp with every screen scaling, and one file for each icon. The style "Classic" (default) or "Flat" is selected in the menu at the top right. Only one icon for phones is still PNG. All icons are loaded when the page opens; the page needs 0.7 instead of 0.2 seconds for that, measured with a release build on the same computer
- **Lines, code only:** +422 −512

### Charts without old libraries

Graphs for speed and data volumes:

- **Upstream:** Elycharts and Raphael, 160 KB, no longer maintained. The overlay "Downloaded Volumes" does not show the value under the mouse
- **This fork:** Own code in `linechart.js`, about 190 lines. The colors follow the theme
- **Lines, code only:** +293 −10,154

### Current jQuery, smaller Bootstrap

Libraries of the web-interface:

- **Upstream:** jQuery 1.7.2 from 2012, which gets no security fixes anymore, and the complete Bootstrap 2.0.3
- **This fork:** jQuery 4.1.0, and only the parts of Bootstrap that are used: 5 of 12 script parts and 40 instead of 99 KB of styles. Style rules that never applied and those for browsers from around 2012 are gone
- **Lines, code only:** the same, nearly all of them are from the two libraries

### Speed in the Windows tray

- **Upstream:** One icon for the state
- **This fork:** Also the speed: as a graph, a bar, a number or inside the arrow, in a color that depends on the speed (red if slow, then orange and yellow, green at full speed) or a fixed one. The icons, the kind and the color are options in the settings, section "Windows tray icon" (`TrayIcons`, `TraySpeedStyle`, `TraySpeedColor`)
- **Lines, code only:** +685 −16

### Web-interface built into the program

- **Upstream:** Read from files next to the program (`webui` folder, `nzbget.conf`). An update from within the web-interface runs the script named in `webui/package-info.json`
- **This fork:** Built into the program. Files on disk are ignored for security, so they cannot change the web-interface or start a script. So there is no update from within the web-interface: replace the program instead
- **Lines, code only:** +762 −130
- **Proposed upstream:** [#1137](https://github.com/nzbgetcom/nzbget/pull/1137): built in, but files on disk are used first and updates still work. The rest only in this fork

### One library for regular expressions

For RSS filters, the selection of downloads by name, archives and obfuscated names:

- **Upstream:** Two libraries: on Windows a copy of the one of Linux from 2005 (`lib/regex`), and the one of C++, which can crash with long names
- **This fork:** Only Boost.Regex, which is part of Boost and needs no other files. All patterns of the program give the same results. In own patterns `\d` (a digit) works too. A pattern that would take too much time finds nothing instead of blocking the program
- **Lines, code only:** +63 −11,278

### Unused functions and texts

- **Upstream:** Functions that nothing calls, texts that are shown nowhere, and code for very old browsers
- **This fork:** Removed
- **Lines, code only:** +4 −202

### Repair looks into all files

If blocks are missing, the repair looks for them in files with other names, e.g. with random names (`ParScan=extended`, the default):

- **Upstream:** Says `Performing extra par-scan`, but does not read a single file, because the list of files gets lost. Since version 26.0. Downloads with random names fail with "not enough par-blocks" if the first article of a file is missing, although nearly everything is there. The same with `ParScan=dupe`
- **This fork:** The files are read, and only the blocks that are really missing are repaired
- **Lines, code only:** +2 −2

### Downloads do not pause because of a leftover file

Downloads with random names, where a part of the repair files was loaded before NZBGet knew what they are:

- **Upstream:** Leaves an unfinished file like `105.out.tmp` in the finished folder. Sometimes the article cache still has a piece of it when the folder is already moved. That looks like a full disk, and all downloads are paused until somebody resumes them
- **This fork:** What is loaded of paused files is removed before unpacking and moving
- **Lines, code only:** +42

### Repair without the main par2 file

The small par2 file that describes all others is missing on the server:

- **Upstream:** `Nothing to par-check`: a damaged download is not repaired, although all files with repair blocks are there
- **This fork:** Loads the smallest of them instead, it has the same description
- **Lines, code only:** +64

### No crash when deleting during post-processing

- **Upstream:** Crashes if a download is deleted exactly between two steps of the post-processing
- **This fork:** It is only marked, and removed in the next round
- **Lines, code only:** +9 −11

### RAR archives with encrypted file names

Archives with encrypted file names in files with random names:

- **Upstream:** Not unpacked even with the right password (`renamed archive files`), because the headers are not decrypted with OpenSSL 3. The tests for it are commented out
- **This fork:** Works with RAR 3 and RAR 5
- **Lines, code only:** +5 −3

### Split files on a full disk

Downloads that are split into `movie.mkv.001`, `movie.mkv.002` and so on, which NZBGet joins:

- **Upstream:** If the disk gets full, the joined file is cut off, the download is successful, and the complete parts are deleted. Two split files in one download are never joined
- **This fork:** `WARNING/SPACE`, and all parts stay. Each split file is joined on its own
- **Lines, code only:** +29 −15

### Copying to a full disk

- **Upstream:** Copying counts as successful even if nothing was written. Moving a finished download to a full disk leaves half a file with the right name
- **This fork:** Both are noticed, the half file is removed, and the original stays
- **Lines, code only:** +28 −5

### Settings on a full disk

- **Upstream:** `nzbget.conf` is overwritten without a check. If the disk is full, the options at the end are lost, and the answer is still "saved"
- **This fork:** Writes a complete copy first (`nzbget.conf.new`, deleted afterwards). If that does not work, the old settings stay, and the page says so
- **Lines, code only:** +84 −19

### Unpacking again with existing folders

"Post-process again" for archives that stay after unpacking (`UnpackCleanupDisk=no`):

- **Upstream:** Always fails if the archive has a folder, and leaves a second copy in `_unpack`
- **This fork:** Puts the folders together. Files that are not from the archive stay. The permissions of the target of a link are not changed
- **Lines, code only:** +51 −18

### NZB file by URL on a full disk

- **Upstream:** An empty or cut-off file counts as loaded, then comes `Error parsing nzb-file`
- **This fork:** Says that there is no space left
- **Lines, code only:** +23 −4

### Tests do not fail at random

- **Upstream:** The unit test `UnreachableDesiredServerFailsItsArticles` fails sometimes on a busy computer, and the built-in test news server can crash when it ends (`-q`)
- **This fork:** Both are fixed. Nothing changes for downloads

### Damaged files are checked in seconds

The check of a damaged file before the repair, if the original has a block that is all zeros:

- **Upstream:** Can take hours and blocks the queue. Deleting the download does nothing meanwhile. Reported in [issue #1098](https://github.com/nzbgetcom/nzbget/issues/1098)
- **This fork:** A few seconds, with exactly the same result, and it can be stopped at any time. The bug is in par2cmdline-turbo, so the build applies the patch `cmake/patches/par2-turbo-empty-blocks.patch`. It can go once upstream has a version with it
- **Also:** `PostStageProgress` in the API was a random number for downloads that are not in post-processing
- **Lines, code only:** +177 −1

### No crash with old options and percent signs

- **Upstream:** Crashes at every start if an old `nzbget.conf` still has `PostProcess`, `NZBProcess` or `NZBAddedProcess`, or if an obsolete option is on the command line and there is no configuration file. A `%` in the error text of an extension gives a random number or a crash
- **This fork:** A message that the option is obsolete, and the right text. The compiler checks all text templates in every build now, so a value that does not fit is an error. This is how the crashes were found
- **Lines, code only:** +137 −123, nearly all of them only `const` at the templates

### Numbers used by two threads

- **Upstream:** Two downloads that are added at the same moment can get the same number. The list of open connections is read while another thread changes it. State and times of the post-processing are not protected
- **This fork:** All of them are protected. The weekly checks that found it only exist here
- **Lines, code only:** +36 −23

### Right day after midnight and after 2033

Statistics for each day, and everything that uses them:

- **Upstream:** The web-interface takes "today" in UTC, so in Central Europe the current day is wrong between midnight and 1:00 (2:00 in summer), and in America all days have the wrong date. From 15 January 2033 on no days are counted any more, and the daily quota does not work. From January 2038 on some dates are wrong, because they do not fit into 32 bits
- **This fork:** The day of the calendar, and days are counted until 2063. The times in the API and in the files of the queue still have 32 bits, that has to be changed before 2038
- **Lines, code only:** +31 −38

### Adding a download during a reload

Another program adds an NZB while the settings are saved or NZBGet ends:

- **Upstream:** The request waits for something that does not come any more, and is killed after 5 seconds. The other program gets no answer, and the reload takes that much longer
- **This fork:** The answer is "not added" at once, so the other program can try it again. An NZB from a web address stays in the queue. Adding a download takes about 1.5 instead of 100 ms, because NZBGet does not look every 0.1 seconds any more if it is done
- **Lines, code only:** +79 −16

### Small findings of the review

- **Save button:** on phones and in narrow windows it could be clicked again while the settings are saved
- **Threads:** at the end of a thread its object could be used for a moment after it was deleted
- **Direct Unpack:** looked for a folder without a name, without effect
- **Lines, code only:** +12 −11

### Build number

- **Upstream:** Only the version, e.g. 27.0.0
- **This fork:** Also the last merged pull request, the date and the commit, e.g. "#102, 2026-12-24, 4e26e97d". It is on the page "Status and Statistics", in the settings under "System" and in the log at the start. The version stays the same, because other programs read it
- **Lines, code only:** +94 −5

### Daily backup of the statistics

The file with the data volumes (`stats` in `QueueDir`):

- **Upstream:** Replaced with zeros if it is damaged or from a newer version
- **This fork:** Saved once a day as `stats.bak`. A file that cannot be read is kept as `stats.unreadable-<date>-<time>`, and the backup is used
- **Lines, code only:** +197 −22

### Colors of the themes in one file

- **Upstream:** `light-theme.css` and `dark-theme.css` are two copies of the same rules, most of them with the same value
- **This fork:** `colors.css` has the colors of all themes as a table with names, `theme.css` the rules, once. Nothing looks different: compared for 950,220 elements in all themes. If upstream changes one of its two files, the sync has a conflict, and the change belongs into the new files
- **Lines, code only:** +1,183 −1,405

### Actions as buttons

Dialogs of a download and of a history item:

- **Upstream:** A button "Actions" with a menu. It changes all selected items if the one in the dialog is selected too
- **This fork:** All actions are buttons in the dialog, and they are for this item only
- **Lines, code only:** +92 −37

### Less CPU for the web-interface

- **Upstream:** All pages are drawn with every refresh, also hidden ones and in a tab in the background. The ring around the button is drawn with the full rate of the screen
- **This fork:** Only what is visible and has changed is drawn. In the background only the title of the tab is kept up to date. The ring has 24 pictures per second. About half of the CPU time with a refresh every second
- **Lines, code only:** +112 −23

### Parts of each file

Page "Files" of a download:

- **Upstream:** Only the percentage of each file
- **This fork:** A bar below the name of each file shows which of its parts are on disk, in memory, downloading, waiting, failed or missing in the NZB file. A click on the bar opens a map with one square for each part, and the mouse shows its number and size. The squares always have the size chosen in the menu; in files with very many parts a square stands for several of them, and a line below the map says for how many. Both are updated every second while the page is open. The news server of a part is not shown, because the program does not store it
- **API:** New method [`fileparts`](docs/api/FILEPARTS.md)
- **Lines, code only:** +543 −5

### Lists without pages

Downloads, history and messages:

- **Upstream:** Pages with 5 to 100 records, 1,000 for messages. Drawing 10,000 messages at once would take about 2 seconds, with each new message
- **This fork:** With the setting "Lists" in the appearance menu all records are on one page, and their number is next to the buttons. Only the rows on the screen and some above and below really exist, so it takes about 0.02 seconds, no matter how many there are. Because of that the search of the browser finds only those rows, the search box of NZBGet finds all. How many messages there are depends on the option `LogBuffer`. Pages are still the default
- **Lines, code only:** +426 −56

### Page "Status and Statistics"

Status of the program and data volumes:

- **Upstream:** The page "Statistics" for each server, and an overlay with the status and a second graph, opened with a click on the remaining time
- **This fork:** Everything on one page. The status is at the top and updated live, a click on the remaining time opens the page. New: the sum of all servers, and the data volumes for this year and for all time. Questions before an action show the names again, for example which server is reset. Also new: the time at which the queue is finished, disk space and quotas as bars with warnings, this month compared with the same days of the last month, and records. It starts with all data for all news servers together, and with the speed of the last 60 minutes for each server
- **Lines, code only:** +438 −1,103

### Steps and result of the repair

Downloads in post-processing, in the list of downloads:

- **Upstream:** Only the current status and a percentage
- **This fork:** A line shows all steps: check, get blocks, repair, verify, unpack, finish. It is below the name or in the panel with the files, which opens with a click on it and shows how many blocks are missing, how many repair blocks are there and on the server, whether they are enough, and the damaged files with the places of the missing blocks. If a download has several sets of par2-files, it is the set checked last
- **Memory and CPU:** Before the repair it shows how much memory it needs, how often it has to read the files, and which `ParBuffer` would be faster. During the repair it shows the use of CPU and memory
- **API:** New method [`repairinfo`](docs/api/REPAIRINFO.md)
- **Lines, code only:** +746 −12

### Comparison with the par2 file while loading

- **Upstream:** Checks after the download, and only loads the needed repair files then
- **This fork:** Compares each file with the par2 file as soon as it is loaded, with the checksums of its articles, so nothing is read from the disk. The panel below the download shows how many blocks are missing so far and in which files. The needed repair files are loaded at once, so the repair does not have to wait. The par-check at the end has the last word
- **API:** The method [`repairinfo`](docs/api/REPAIRINFO.md) has the fields `Live` and `DifferentFiles`
- **Lines, code only:** +857 −68

### Files in the list of downloads

List of downloads:

- **Upstream:** Only the downloads. The files are in the dialog behind the name
- **This fork:** An arrow left of the name opens a panel below the download. While downloading it shows the files being loaded with their parts, the next ones, and buttons to load a file first, pause or delete it. During post-processing it shows the steps, the result of the par-check, and which blocks of the damaged files are good, need repair or are repaired, also while the check is still running. In the menu at the top right you can choose what opens by itself and what is shown. The dialog is still there. "On disk", "In memory", "Downloading" and "Waiting" show the number of parts, their size and the percentage. The repair files (par2) are in one line, e.g. "8 repair files · 2.87 GB · 255 blocks of about 11.5 MB · enough for about 12 % damage", and only those that are needed are listed. If the names do not tell the number of blocks, it comes from the size of a block in the first par2 file
- **API:** New method [`completedfiles`](docs/api/COMPLETEDFILES.md)
- **Lines, code only:** +1,454 −266

### Strip with live graph

Next to the button "RSS Feeds":

- **Upstream:** Nothing
- **This fork:** A strip below the top bar of all pages, with the speed of each second as a graph, the current speed and the volumes. The graph fills the width of the page and shows up to one hour; how much it is, is to the left of it. A bar is the average speed of the last 30 seconds, like the icon in the Windows tray, and a full bar is the full speed. A click opens a panel with more numbers and graphs. In the menu at the top right it can be changed to one bar per day, to a button next to "RSS Feeds" (always on phones), or switched off, and the width of the bars (one pixel for each second, two or four), the numbers and the color can be chosen. With the color "Auto", which is the default, the graph is green at full speed, by the same rule as the icon in the Windows tray. If `DailyQuota` or `MonthlyQuota` is set, it shows how much of it is used, requested in [issue #767](https://github.com/nzbgetcom/nzbget/issues/767)
- **Lines, code only:** +806 −108

### Panel to pause and limit the speed

Next to the big button in the top bar:

- **Upstream:** Speed and remaining time, and a small arrow with a menu. A tick there means that something is stopped
- **This fork:** The arrow opens a panel instead of the menu: the state in a few words, such as "Paused, continues at 18:00", pause or continue, pause for some time or longer, download, unpacking and NZB folder one by one (green means running), and a slider for the speed limit. The steps of the slider depend on how fast the connection is
- **Lines, code only:** +705 −90

### Appearance

Settings for the web-interface, in the menu at the top right. They are saved in the browser:

- **Upstream:** Theme light or dark
- **This fork:** Theme (light, dark, black for OLED screens, or the same as the system: light or black), look (classic or modern), and icons (classic or flat). Without a selection only the theme follows the system, everything else looks like upstream
- **Lines, code only:** +794 −102

### Root certificates downloaded, with a seal

Root certificates for checking encrypted connections:

- **Upstream:** Read from the file next to `nzbget.exe`, which the setup installs
- **This fork:** No file and no option `CertStore`. The certificates are downloaded from <https://curl.se/ca/cacert.pem> at every start and only kept in memory. If that fails, a copy built into the program is used. Other systems use their own certificates. A seal in the top bar of the web-interface shows which ones are in use. A click on it shows the details, which certificate each server has and if it was accepted, and a log; there the certificates can be downloaded again. All news servers are checked at the start, before anything is downloaded: a server that is used without encryption, offers none, or has a refused certificate gives a warning and a red seal. The seal is orange if something has changed on a server since a person looked at it: another issuer of the certificate, weaker encryption, or a certificate that is not checked any more. For this the file `newsservers` in `QueueDir` keeps the issuer and the protocol of each server
- **Lines, code only:** +2,105 −345
- **Proposed upstream:** No, only in this fork

### Update check for this fork

- **Upstream:** Asks nzbget.com for a new version and installs it if NZBGet was installed with the setup. In this fork that would replace it with the official version
- **This fork:** Asks GitHub what was merged since the running program was built, with a button for the newest `nzbget.exe`, and what upstream has that is not here yet. A symbol next to the seal shows the result and the time of the last check: green for nothing new, blue for this fork, yellow for upstream only, gray if GitHub did not answer. Each check is written into the messages. Every three hours, off with `UpdateCheck=none`. An older `nzbget.exe` is never offered. Changes that are only documentation, tests or workflows do not count, because the program would be the same
- **Lines, code only:** +543 −535

### Only English and German

- **Upstream:** 21 languages
- **This fork:** English and German. The files of the other languages stay in the source tree, because upstream changes them often and each change would be a conflict. The list `__LOCALES__` in `webui/locales.source.json` decides what is built in
- **Lines, code only:** +18 −20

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

## Last review

25 December 2026, version [`97f62600`](https://github.com/isarrider/nzbget/commit/97f62600) with the fixes [#115](https://github.com/isarrider/nzbget/pull/115), [#116](https://github.com/isarrider/nzbget/pull/116) and [#117](https://github.com/isarrider/nzbget/pull/117):

| Checked | How |
|---|---|
| Memory and undefined behaviour | All unit tests and all browser tests with AddressSanitizer and UndefinedBehaviorSanitizer |
| Threads | ThreadSanitizer, with downloads, changes, API calls and reloads at the same time |
| API | All reading methods as JSON and as XML, and the number of values in every answer |
| Code | clang-tidy, cppcheck, and everything new since [#64](https://github.com/isarrider/nzbget/pull/64) read again |
| Libraries | OpenSSL 3.5.10, libxml2 2.15.4, zlib 1.4 and jQuery 4.1.0 are the newest versions of their kind |
| Speed | 1,000 downloads: the list takes 31 ms. The web-interface needs 3 to 6 % of a CPU core with a refresh every second, and its memory does not grow |
| This file | Lines of all changes compared with the pull requests |

What was left from the check of the threads is fixed in [#123](https://github.com/isarrider/nzbget/pull/123). Since then memory and threads are checked [every week](docs/WEEKLY_CHECKS.md).

## Keeping this file up to date

- **After a change in `develop`:** add it to "Not offered yet", between changes that are as easy to move to upstream, with a rating and what is needed, and to the details in the same order.
- **After a breaking change:** add it to "Breaking changes compared to upstream" and mark it in the table.
- **After a pull request to upstream:** move the change to "Offered to upstream", and add it to "Status in upstream" and the list of branches.
- **After a sync with upstream:** update the commit in "Based on", and remove changes that upstream has taken over.
- **Links:** in the tables the whole name of a change is the link, without code format. Changes that upstream has merged have no link, because their description is gone. Numbers of pull requests are always links
