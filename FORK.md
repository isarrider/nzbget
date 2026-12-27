# How this fork differs from nzbgetcom/nzbget

This is [isarrider/nzbget](https://github.com/isarrider/nzbget), a personal fork of [nzbgetcom/nzbget](https://github.com/nzbgetcom/nzbget). It follows the upstream branch `develop` and adds the changes below. It is not an official version: please report problems with these changes here, not upstream.

- **Based on:** upstream `develop` at [`572bf49a`](https://github.com/nzbgetcom/nzbget/commit/572bf49a) (25 December 2026), which includes the new asynchronous download engine ([#1130](https://github.com/nzbgetcom/nzbget/pull/1130), [#1131](https://github.com/nzbgetcom/nzbget/pull/1131)).
- **Code review:** which parts were read to look for bugs, and which not yet, is in [`CODE_REVIEW.md`](CODE_REVIEW.md)
- **All differences:** [compare the fork with upstream](https://github.com/nzbgetcom/nzbget/compare/develop...isarrider:nzbget:develop)

## Breaking changes compared to upstream

What works differently after changing from upstream to this fork. Everything else is new or optional.

| | What is different | Who notices it | What to do |
|---|---|---|---|
| ⚠️ | The option `CertStore` does not exist any more. Windows: root certificates are downloaded and only kept in memory. Other systems: those of the system | Anyone with own root certificates, e.g. of a company. Extensions that use `NZBOP_CERTSTORE` | Add the certificate to the system. On Windows that is not possible: set `CertVerification` of this server to `None` |
| ⚠️ | Only English and German | Anyone who uses another language: the web-interface is in German if the browser is, otherwise in English | Add the language to the list `__LOCALES__` in `webui/locales.source.json` and build it |
| ⚠️ | Files of the web-interface on the disk are ignored (`WebDir`, `ConfigTemplate`), and there is no update from within the web-interface | Anyone who changed the web-interface | Build with `EMBED_WEBUI=OFF`. For an update replace the program |
| ⚠️ | jQuery 4, and from Bootstrap 2 only a part of the style sheet | Scripts in the browser that change the web-interface | Adapt them |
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

All tables have the same columns:

- **First column:** ✅ merged in upstream, ⏳ open pull request there, 🟢🟡🔴 how easy it can still be offered, 🏠 only for this fork
- **Type:** for a bug what happens or what the reason is, see [Types of bugs](#types-of-bugs)
- **Upstream:** the pull request there, or what is needed for one, or why there is none
- **Breaking:** ⚠️ is a [breaking change](#breaking-changes-compared-to-upstream), ↩️ is only a problem if you go back to upstream

Sorted by what can still go upstream:

1. **[Offered to upstream](#offered-to-upstream):** merged there, or there is an open pull request
2. **[Not offered yet](#not-offered-yet):** the easiest ones first
3. **[Only for this fork](#only-for-this-fork):** does not fit upstream

### Offered to upstream

First the merged ones, which are no difference any more. Then the changes for issues that upstream has asked for, other fixes, and the rest from small to large.

| | Change | Type | Upstream | Lines | Size | Fork | Breaking |
|---|---|---|---|---|---|---|---|
| ✅ | Windows: no separate folder for the category "Movies" in a new configuration | Bug: wrong default | [#1133](https://github.com/nzbgetcom/nzbget/pull/1133) | +1&nbsp;−1 | – | – | – |
| ✅ | File names are found in very long subjects without a crash | Bug: crash, stack overflow | [#1134](https://github.com/nzbgetcom/nzbget/pull/1134) | +216&nbsp;−22 | – | [#10](https://github.com/isarrider/nzbget/pull/10) | – |
| ✅ | Lower priorities use the idle connections of a download that waits for its last articles | Performance | [#1136](https://github.com/nzbgetcom/nzbget/pull/1136) | +38&nbsp;−5 | – | [#16](https://github.com/isarrider/nzbget/pull/16) | – |
| ✅ | Sharp icons in the web-interface with a screen scaling of 125 % and 150 % | Bug: display | [#1139](https://github.com/nzbgetcom/nzbget/pull/1139) | +3&nbsp;−14 | – | [#30](https://github.com/isarrider/nzbget/pull/30) | – |
| ✅ | No crash while starting if a quota is set | Bug: crash, wrong order at the start | [#1142](https://github.com/nzbgetcom/nzbget/pull/1142) | +7&nbsp;−5 | – | [#53](https://github.com/isarrider/nzbget/pull/53) | – |
| ✅ | No crash at the start with obsolete options | Bug: crash, wrong text template | [#1164](https://github.com/nzbgetcom/nzbget/pull/1164) | +14&nbsp;−3 | – | [#120](https://github.com/isarrider/nzbget/pull/120) | – |
| ✅ | Two downloads that are added at the same moment never get the same number | Bug: race condition | [#1163](https://github.com/nzbgetcom/nzbget/pull/1163) | +74&nbsp;−10 | – | [#123](https://github.com/isarrider/nzbget/pull/123) | – |
| ✅ | Other websites cannot send commands, browser extensions can | Security: CSRF | [#1176](https://github.com/nzbgetcom/nzbget/pull/1176) by dnzbk instead of our [#1135](https://github.com/nzbgetcom/nzbget/pull/1135) | +494&nbsp;−78 | – | [#11](https://github.com/isarrider/nzbget/pull/11), [#172](https://github.com/isarrider/nzbget/pull/172) | – |
| ✅ | A unit test does not fail at random on a busy computer | Tests: race condition | [#1174](https://github.com/nzbgetcom/nzbget/pull/1174) | +4&nbsp;−1 | – | [#151](https://github.com/isarrider/nzbget/pull/151) | – |
| ⏳ | [Cut-off NZB files are noticed at once](#cut-off-nzb-files-are-noticed-at-once) | Bug: missing check | [#1158](https://github.com/nzbgetcom/nzbget/pull/1158), [issue #1099](https://github.com/nzbgetcom/nzbget/issues/1099) | +173 | 0 | [#102](https://github.com/isarrider/nzbget/pull/102) | – |
| ⏳ | [Damaged files are checked in seconds](#damaged-files-are-checked-in-seconds) | Bug: endless calculation | [par2cmdline-turbo #11](https://github.com/nzbgetcom/par2cmdline-turbo/pull/11), [issue #1098](https://github.com/nzbgetcom/nzbget/issues/1098) | +270&nbsp;−59 | 0 | [#103](https://github.com/isarrider/nzbget/pull/103), [#175](https://github.com/isarrider/nzbget/pull/175) | – |
| ⏳ | [Buttons stay visible](#buttons-stay-visible) | Feature | [#1159](https://github.com/nzbgetcom/nzbget/pull/1159), [issue #765](https://github.com/nzbgetcom/nzbget/issues/765) | +117&nbsp;−5 | +4&nbsp;KB | [#101](https://github.com/isarrider/nzbget/pull/101) | – |
| ⏳ | [Split files on a full disk](#split-files-on-a-full-disk) | Bug: **data loss**, error ignored | [#1170](https://github.com/nzbgetcom/nzbget/pull/1170) | +51&nbsp;−15 | 0 | [#146](https://github.com/isarrider/nzbget/pull/146) | – |
| ⏳ | [Repair looks into all files](#repair-looks-into-all-files) | Bug: result is thrown away | [#1168](https://github.com/nzbgetcom/nzbget/pull/1168) | +21&nbsp;−2 | +4&nbsp;KB | [#138](https://github.com/isarrider/nzbget/pull/138) | – |
| ⏳ | [Downloads do not pause because of a leftover file](#downloads-do-not-pause-because-of-a-leftover-file) | Bug: race condition | [#1169](https://github.com/nzbgetcom/nzbget/pull/1169) | +111 | 0 | [#136](https://github.com/isarrider/nzbget/pull/136) | – |
| ⏳ | [Repair without the main par2 file](#repair-without-the-main-par2-file) | Bug: missing case | [#1167](https://github.com/nzbgetcom/nzbget/pull/1167) | +75&nbsp;−3 | 0 | [#140](https://github.com/isarrider/nzbget/pull/140) | – |
| ⏳ | [No crash when deleting during post-processing](#no-crash-when-deleting-during-post-processing) | Bug: crash, use after free | [#1166](https://github.com/nzbgetcom/nzbget/pull/1166) | +29&nbsp;−15 | 0 | [#131](https://github.com/isarrider/nzbget/pull/131) | – |
| ⏳ | [RAR archives with encrypted file names](#rar-archives-with-encrypted-file-names) | Bug: wrong use of a library | [#1165](https://github.com/nzbgetcom/nzbget/pull/1165) | +76&nbsp;−67 | 0 | [#139](https://github.com/isarrider/nzbget/pull/139) | – |
| ⏳ | [Settings on a full disk](#settings-on-a-full-disk) | Bug: **data loss**, error ignored | [#1175](https://github.com/nzbgetcom/nzbget/pull/1175) | +159&nbsp;−19 | +8&nbsp;KB | [#148](https://github.com/isarrider/nzbget/pull/148) | – |
| ⏳ | [Unpacking again with existing folders](#unpacking-again-with-existing-folders) | Bug: missing case | [#1173](https://github.com/nzbgetcom/nzbget/pull/1173) | +89&nbsp;−18 | 0 | [#150](https://github.com/isarrider/nzbget/pull/150) | – |
| ⏳ | [NZB file by URL on a full disk](#nzb-file-by-url-on-a-full-disk) | Bug: error ignored | [#1172](https://github.com/nzbgetcom/nzbget/pull/1172) | +23&nbsp;−4 | 0 | [#149](https://github.com/isarrider/nzbget/pull/149) | – |
| ⏳ | [Copying to a full disk](#copying-to-a-full-disk) | Bug: **data loss**, error ignored | [#1171](https://github.com/nzbgetcom/nzbget/pull/1171) | +61&nbsp;−5 | 0 | [#147](https://github.com/isarrider/nzbget/pull/147) | – |
| ⏳ | [A full disk does not destroy saved data](#a-full-disk-does-not-destroy-saved-data) | Bug: **data loss**, error ignored | [#1141](https://github.com/nzbgetcom/nzbget/pull/1141) | +239&nbsp;−9 | 0 | [#52](https://github.com/isarrider/nzbget/pull/52) | – |
| ⏳ | [NZB files with the same name in archives](#nzb-files-with-the-same-name-in-archives) | Bug: **data loss**, error is ignored | [#1181](https://github.com/nzbgetcom/nzbget/pull/1181) | +73&nbsp;−21 | 0 | [#212](https://github.com/isarrider/nzbget/pull/212) | – |
| ⏳ | [Finished file that cannot be renamed](#finished-file-that-cannot-be-renamed) | Bug: error is ignored | [#1183](https://github.com/nzbgetcom/nzbget/pull/1183) | +144&nbsp;−6 | 0 | [#211](https://github.com/isarrider/nzbget/pull/211) | – |
| ⏳ | [Names that are too long for the disk](#names-that-are-too-long-for-the-disk) | Bug: missing check | [#1182](https://github.com/nzbgetcom/nzbget/pull/1182) | +75 | 0 | [#210](https://github.com/isarrider/nzbget/pull/210) | – |
| ⏳ | [Direct Rename starts at once](#direct-rename-starts-at-once) | Bug: wrong order | [#1184](https://github.com/nzbgetcom/nzbget/pull/1184), [#1185](https://github.com/nzbgetcom/nzbget/pull/1185) | +4&nbsp;−2 | 0 | [#205](https://github.com/isarrider/nzbget/pull/205) | – |
| ⏳ | [Folders directly below the root](#folders-directly-below-the-root) | Bug: empty name | [#1186](https://github.com/nzbgetcom/nzbget/pull/1186) | +22&nbsp;−2 | 0 | [#213](https://github.com/isarrider/nzbget/pull/213) | – |
| ⏳ | [Retention of a news server](#retention-of-a-news-server) | Bug: wrong clock | [#1187](https://github.com/nzbgetcom/nzbget/pull/1187) | +55&nbsp;−2 | 0 | [#221](https://github.com/isarrider/nzbget/pull/221) | – |
| ⏳ | [Nothing is loaded twice when a server is switched on](#nothing-is-loaded-twice-when-a-server-is-switched-on) | Bug: wrong order | [#1188](https://github.com/nzbgetcom/nzbget/pull/1188) | +25&nbsp;−5 | 0 | [#218](https://github.com/isarrider/nzbget/pull/218) | – |
| ⏳ | [Header in two network packets](#header-in-two-network-packets) | Bug: missing case | [#1189](https://github.com/nzbgetcom/nzbget/pull/1189) | +30&nbsp;−28 | 0 | [#220](https://github.com/isarrider/nzbget/pull/220) | – |
| ⏳ | [News server lost after moving](#news-server-lost-after-moving) | Bug: lost setting | [#1191](https://github.com/nzbgetcom/nzbget/pull/1191) | +57&nbsp;−0 | 0 | [#238](https://github.com/isarrider/nzbget/pull/238) | – |
| ⏳ | [Subtitles keep their language](#subtitles-keep-their-language) | Bug: wrong names | [#1192](https://github.com/nzbgetcom/nzbget/pull/1192) | +92&nbsp;−18 | 0 | [#252](https://github.com/isarrider/nzbget/pull/252) | – |
| ⏳ | [Damaged extension](#damaged-extension) | Bug: crash | [#1193](https://github.com/nzbgetcom/nzbget/pull/1193) | +143&nbsp;−80 | 0 | [#244](https://github.com/isarrider/nzbget/pull/244) | – |
| ⏳ | [Killed 7-Zip or unrar](#killed-7-zip-or-unrar) | Bug: lost file | [#1194](https://github.com/nzbgetcom/nzbget/pull/1194) | +31&nbsp;−6 | 0 | [#245](https://github.com/isarrider/nzbget/pull/245) | – |
| ⏳ | [Articles that always fail are given up](#articles-that-always-fail-are-given-up) | Bug: endless loop | [#1138](https://github.com/nzbgetcom/nzbget/pull/1138) | +205&nbsp;−7 | +4&nbsp;KB | [#17](https://github.com/isarrider/nzbget/pull/17), [#66](https://github.com/isarrider/nzbget/pull/66) | – |
| ⏳ | [Dark theme without white parts](#dark-theme-without-white-parts) | Bug: display | [#1147](https://github.com/nzbgetcom/nzbget/pull/1147) | +44&nbsp;−17 | 0 | [#36](https://github.com/isarrider/nzbget/pull/36), [#37](https://github.com/isarrider/nzbget/pull/37) | – |
| ⏳ | [Remaining time in the browser tab](#remaining-time-in-the-browser-tab) | Feature | [#1153](https://github.com/nzbgetcom/nzbget/pull/1153) | +68&nbsp;−4 | 0 | [#77](https://github.com/isarrider/nzbget/pull/77), [#105](https://github.com/isarrider/nzbget/pull/105) | – |
| ⏳ | [Smaller browser icons](#smaller-browser-icons) | Clean-up | [#1148](https://github.com/nzbgetcom/nzbget/pull/1148) | +4&nbsp;−14 | −68&nbsp;KB | [#40](https://github.com/isarrider/nzbget/pull/40) | – |
| ⏳ | [NZB file deleted after the download](#nzb-file-deleted-after-the-download) | Feature | [#1144](https://github.com/nzbgetcom/nzbget/pull/1144) | +20&nbsp;−5 | 0 | [#26](https://github.com/isarrider/nzbget/pull/26) | – |
| ⏳ | [Subfolders of NzbDir can be ignored](#subfolders-of-nzbdir-can-be-ignored) | Feature | [#1149](https://github.com/nzbgetcom/nzbget/pull/1149) | +23&nbsp;−2 | 0 | [#27](https://github.com/isarrider/nzbget/pull/27) | [↩️](#breaking-changes-compared-to-upstream) |
| ⏳ | [ScriptDir and InterDir can be empty](#scriptdir-and-interdir-can-be-empty) | Feature | [#1146](https://github.com/nzbgetcom/nzbget/pull/1146) | +64&nbsp;−16 | −8&nbsp;KB | [#21](https://github.com/isarrider/nzbget/pull/21), [#22](https://github.com/isarrider/nzbget/pull/22) | – |
| ⏳ | [New options of each version](#new-options-of-each-version) | Feature | [#1145](https://github.com/nzbgetcom/nzbget/pull/1145) | +311&nbsp;−7 | +4&nbsp;KB | [#56](https://github.com/isarrider/nzbget/pull/56), [#73](https://github.com/isarrider/nzbget/pull/73) | – |
| ⏳ | [Icons as SVG, classic or flat](#icons-as-svg-classic-or-flat) | Look | [#1157](https://github.com/nzbgetcom/nzbget/pull/1157) | +443&nbsp;−516 | −64&nbsp;KB | [#33](https://github.com/isarrider/nzbget/pull/33), [#58](https://github.com/isarrider/nzbget/pull/58), [#60](https://github.com/isarrider/nzbget/pull/60) | – |
| ⏳ | [Charts without old libraries](#charts-without-old-libraries) | Clean-up | [#1152](https://github.com/nzbgetcom/nzbget/pull/1152) | +293&nbsp;−10,170 | −128&nbsp;KB | [#39](https://github.com/isarrider/nzbget/pull/39) | – |
| ⏳ | [Current jQuery, smaller Bootstrap](#current-jquery-smaller-bootstrap) | Clean-up | [#1151](https://github.com/nzbgetcom/nzbget/pull/1151) | +7,984&nbsp;−10,361 | −16&nbsp;KB | [#45](https://github.com/isarrider/nzbget/pull/45), [#48](https://github.com/isarrider/nzbget/pull/48) | [⚠️](#breaking-changes-compared-to-upstream) |
| ⏳ | [Speed in the Windows tray](#speed-in-the-windows-tray) | Feature | [#1156](https://github.com/nzbgetcom/nzbget/pull/1156) | +1,079&nbsp;−110 | +8&nbsp;KB | [#57](https://github.com/isarrider/nzbget/pull/57), [#65](https://github.com/isarrider/nzbget/pull/65) | [↩️](#breaking-changes-compared-to-upstream) |
| ⏳ | [Web-interface built into the program](#web-interface-built-into-the-program) | Feature | [#1137](https://github.com/nzbgetcom/nzbget/pull/1137) | +1,057&nbsp;−179 | +1,620&nbsp;KB | [#5](https://github.com/isarrider/nzbget/pull/5), [#6](https://github.com/isarrider/nzbget/pull/6), [#18](https://github.com/isarrider/nzbget/pull/18) | [⚠️](#breaking-changes-compared-to-upstream) |
| ⏳ | [One library for regular expressions](#one-library-for-regular-expressions) | Clean-up | [#1155](https://github.com/nzbgetcom/nzbget/pull/1155) | +113&nbsp;−11,278 | +105&nbsp;KB | [#91](https://github.com/isarrider/nzbget/pull/91) | – |
| ⏳ | [Unused functions and texts](#unused-functions-and-texts) | Clean-up | [#1154](https://github.com/nzbgetcom/nzbget/pull/1154) | +4&nbsp;−250 | −4&nbsp;KB | [#90](https://github.com/isarrider/nzbget/pull/90) | – |

### Not offered yet

🟢 small and independent, 🟡 more work or something has to come first, 🔴 large or builds on other changes.

| | Change | Type | Upstream | Lines | Size | Fork | Breaking |
|---|---|---|---|---|---|---|---|
| 🟢 | [Folder of another download is not deleted](#folder-of-another-download-is-not-deleted) | Bug: **data loss**, wrong folder | The same data loss there. Four files | +152&nbsp;−36 | +20&nbsp;KB for the first 12 | [#166](https://github.com/isarrider/nzbget/pull/166) | – |
| 🟢 | [Direct unpack does not delete the download folder](#direct-unpack-does-not-delete-the-download-folder) | Bug: **data loss**, wrong folder | The same data loss there. One line | +54&nbsp;−2 | ↑ | [#156](https://github.com/isarrider/nzbget/pull/156) | – |
| 🟢 | [Files behind a link are not deleted](#files-behind-a-link-are-not-deleted) | Bug: **data loss**, follows links | The same data loss there. A few lines in four files | +86&nbsp;−5 | ↑ | [#167](https://github.com/isarrider/nzbget/pull/167) | – |
| 🟢 | [Archives from an archive are not deleted](#archives-from-an-archive-are-not-deleted) | Bug: **data loss**, missing case | The same data loss there. One file | +49&nbsp;−3 | ↑ | [#168](https://github.com/isarrider/nzbget/pull/168) | – |
| 🟢 | [NZB folder that disappears](#nzb-folder-that-disappears) | Bug: crash, unhandled exception | The same crash there. Two small commits | +67&nbsp;−7 | ↑ | [#164](https://github.com/isarrider/nzbget/pull/164) | – |
| 🟢 | [Archive with several NZB files from a URL](#archive-with-several-nzb-files-from-a-url) | Bug: crash, use after free | The same crash there. Two small commits | +130&nbsp;−21 | ↑ | [#165](https://github.com/isarrider/nzbget/pull/165) | – |
| 🟢 | [Direct unpack does not block the program](#direct-unpack-does-not-block-the-program) | Bug: deadlock, race condition | The same bugs there. One file | +197&nbsp;−46 | ↑ | [#157](https://github.com/isarrider/nzbget/pull/157) | – |
| 🟢 | [Par-check does not wait for a deleted file](#par-check-does-not-wait-for-a-deleted-file) | Bug: race condition, waits forever | The same bug there. One file | +90&nbsp;−24 | ↑ | [#160](https://github.com/isarrider/nzbget/pull/160) | – |
| 🟢 | [Several feed previews at once](#several-feed-previews-at-once) | Bug: race condition | The same bug there. Two files | +19&nbsp;−14 | ↑ | [#163](https://github.com/isarrider/nzbget/pull/163) | – |
| 🟢 | [History survives a power failure](#history-survives-a-power-failure) | Bug: **data loss**, error stops the rest | The same data loss there. One file | +180&nbsp;−91 | +16&nbsp;KB for these 6 | [#193](https://github.com/isarrider/nzbget/pull/193) | – |
| 🟢 | [Damaged files in the queue](#damaged-files-in-the-queue) | Bug: crash, **data loss**, half-read data | The same bugs there. Two commits | +219&nbsp;−63 | ↑ | [#197](https://github.com/isarrider/nzbget/pull/197) | – |
| 🟢 | [Repair with duplicates leaves their files alone](#repair-with-duplicates-leaves-their-files-alone) | Bug: **data loss**, wrong folder | The same bugs there. Three small commits, only with `ParScan=dupe` | +145&nbsp;−8 | ↑ | [#190](https://github.com/isarrider/nzbget/pull/190) | – |
| 🟢 | [Duplicate mode survives a restart](#duplicate-mode-survives-a-restart) | Bug: wrong field | The same bug there. One line | +19&nbsp;−1 | ↑ | [#195](https://github.com/isarrider/nzbget/pull/195) | – |
| 🟢 | [RAR archives in several folders](#rar-archives-in-several-folders) | Bug: files of the folder before | The same bug there. Two lines | +33&nbsp;−0 | ↑ | [#192](https://github.com/isarrider/nzbget/pull/192) | – |
| 🟢 | [Quick check of damaged files](#quick-check-of-damaged-files) | Bug: wrong bytes, slow | The same bug there. One function | +108&nbsp;−32 | ↑ | [#191](https://github.com/isarrider/nzbget/pull/191) | – |
| 🟢 | [Moving to the final folder keeps new files](#moving-to-the-final-folder-keeps-new-files) | Bug: **data loss**, race condition | The same data loss there. One file | +88&nbsp;−8 | +4&nbsp;KB for these 11 | [#177](https://github.com/isarrider/nzbget/pull/177) | – |
| 🟢 | [A failed update keeps the extension](#a-failed-update-keeps-the-extension) | Bug: **data loss**, wrong order | The same bug there. One file | +112&nbsp;−27 | ↑ | [#180](https://github.com/isarrider/nzbget/pull/180) | – |
| 🟢 | [Clock before the first day of the statistics](#clock-before-the-first-day-of-the-statistics) | Bug: crash, unhandled exception | The same crash there. One file | +30&nbsp;−2 | ↑ | [#184](https://github.com/isarrider/nzbget/pull/184) | – |
| 🟢 | [No crash without a history](#no-crash-without-a-history) | Bug: crash, use after free | The same bugs there. Two small commits | +24&nbsp;−2 | ↑ | [#181](https://github.com/isarrider/nzbget/pull/181) | – |
| 🟢 | [Incomplete news server in the settings](#incomplete-news-server-in-the-settings) | Bug: crash, gap in the numbers | The same bugs there. Two files | +41&nbsp;−18 | ↑ | [#186](https://github.com/isarrider/nzbget/pull/186) | – |
| 🟢 | [Splitting and merging downloads](#splitting-and-merging-downloads) | Bug: crash, wrong counter | The same bugs there. Four small commits | +68&nbsp;−8 | ↑ | [#178](https://github.com/isarrider/nzbget/pull/178) | – |
| 🟢 | [Names of servers and feeds in the scheduler](#names-of-servers-and-feeds-in-the-scheduler) | Bug: wrong server | The same bug there. A few lines | +29&nbsp;−4 | ↑ | [#179](https://github.com/isarrider/nzbget/pull/179) | – |
| 🟢 | [Feed previews with their own file](#feed-previews-with-their-own-file) | Bug: race condition | The same bugs there. Two small commits | +55&nbsp;−3 | ↑ | [#182](https://github.com/isarrider/nzbget/pull/182) | – |
| 🟢 | [Options of a category from the NZB file](#options-of-a-category-from-the-nzb-file) | Bug: missing case | The same bugs there. Two files | +73&nbsp;−12 | ↑ | [#183](https://github.com/isarrider/nzbget/pull/183) | – |
| 🟢 | [Reset of the statistics is saved](#reset-of-the-statistics-is-saved) | Bug: change is not saved | The same bugs there. Two files | +10&nbsp;−12 | ↑ | [#185](https://github.com/isarrider/nzbget/pull/185) | – |
| 🟢 | [Time limit of the repair](#time-limit-of-the-repair) | Bug: wrong time | The same bug there. One line | +2&nbsp;−1 | ↑ | [#187](https://github.com/isarrider/nzbget/pull/187) | – |
| 🟢 | [Volumes without some of the lists](#volumes-without-some-of-the-lists) | Bug: invalid JSON | Nothing, can be offered as it is | +15&nbsp;−6 | 0 | [#173](https://github.com/isarrider/nzbget/pull/173) | – |
| 🟢 | [Redirects without a space](#redirects-without-a-space) | Bug: missing case | A few lines | +37&nbsp;−7 | ↑ | [#162](https://github.com/isarrider/nzbget/pull/162) | – |
| 🟢 | [Post-processing without pauses](#post-processing-without-pauses) | Performance | Stands alone. Needs `WakeSignal`, a new small file | +226&nbsp;−33 | ↑ | [#158](https://github.com/isarrider/nzbget/pull/158) | – |
| 🟢 | [Fewer wake-ups while waiting](#fewer-wake-ups-while-waiting) | Performance | Two pull requests that stand alone | +73&nbsp;−30 | ↑ | [#159](https://github.com/isarrider/nzbget/pull/159), [#161](https://github.com/isarrider/nzbget/pull/161) | – |
| 🟢 | [API: progress is not a random number](#damaged-files-are-checked-in-seconds) | Bug: uninitialized memory | One line, a small bug | +1&nbsp;−1 | 0 | [#103](https://github.com/isarrider/nzbget/pull/103) | – |
| 🟢 | [No crash with old options and percent signs](#no-crash-with-old-options-and-percent-signs) | Bug: crash, wrong text template | The crash at the start is ✅ merged ([#1164](https://github.com/nzbgetcom/nzbget/pull/1164)). Left: one small commit for the percent sign | +217&nbsp;−125 | 0 | [#120](https://github.com/isarrider/nzbget/pull/120) | – |
| 🟢 | [Numbers used by two threads](#numbers-used-by-two-threads) | Bug: race condition | The numbers of the downloads are merged there, the rest is two small commits | +291&nbsp;−23 | 0 | [#123](https://github.com/isarrider/nzbget/pull/123) | – |
| 🟢 | [Special characters in the API](#special-characters-in-the-api) | Bug: missing decoding | The same bugs there. Two commits | +150&nbsp;−5 | 0 | [#224](https://github.com/isarrider/nzbget/pull/224) | – |
| 🟢 | [Login with many cookies](#login-with-many-cookies) | Bug: line is cut off | The same bugs there. One file | +77&nbsp;−2 | 0 | [#223](https://github.com/isarrider/nzbget/pull/223) | – |
| 🟢 | [Paused downloads after a speed test](#paused-downloads-after-a-speed-test) | Bug: wrong state | The same bug there. One place | +13&nbsp;−4 | 0 | [#225](https://github.com/isarrider/nzbget/pull/225) | – |
| 🟢 | [Optional parameter of the feed preview](#optional-parameter-of-the-feed-preview) | Bug: value is never set | The same bug there. One place | +16&nbsp;−1 | 0 | [#226](https://github.com/isarrider/nzbget/pull/226) | – |
| 🟢 | [Wrong values in the settings](#wrong-values-in-the-settings) | Bug: crash | The same bugs there. One file for most of it | +107&nbsp;−8 | 0 | [#228](https://github.com/isarrider/nzbget/pull/228) | – |
| 🟢 | [Several script folders](#several-script-folders) | Bug: wrong folder | The same bug there. One place | +56&nbsp;−1 | 0 | [#230](https://github.com/isarrider/nzbget/pull/230) | – |
| 🟢 | [Very high speed limit](#very-high-speed-limit) | Bug: number too large | The same bug there. Four places | +48&nbsp;−5 | 0 | [#231](https://github.com/isarrider/nzbget/pull/231) | – |
| 🟢 | [File before the switches](#file-before-the-switches) | Bug: wrong argument | The same bug there. One file | +32&nbsp;−11 | 0 | [#229](https://github.com/isarrider/nzbget/pull/229) | – |
| 🟢 | [Windows folders with umlauts](#windows-folders-with-umlauts) | Bug: wrong character set | The same bug there. One entry in the manifest | +67&nbsp;−24 | 0 | [#232](https://github.com/isarrider/nzbget/pull/232) | – |
| 🟢 | [Actions for several selected entries](#actions-for-several-selected-entries) | Bug: wrong action | The same bug there. One file for most of it | +331&nbsp;−154 | 0 | [#236](https://github.com/isarrider/nzbget/pull/236) | – |
| 🟢 | [Search, messages after a restart, links](#search-messages-after-a-restart-links) | Bug: wrong page | The same bug there. Several places | +171&nbsp;−54 | 0 | [#235](https://github.com/isarrider/nzbget/pull/235) | – |
| 🟢 | [Settings: statistics, extensions, restoring](#settings-statistics-extensions-restoring) | Bug: wrong settings | The same bug there. Several places | +264&nbsp;−120 | 0 | [#239](https://github.com/isarrider/nzbget/pull/239) | – |
| 🟢 | [Uploading again after an error](#uploading-again-after-an-error) | Bug: wrong message | The same bug there. One file | +68&nbsp;−10 | 0 | [#241](https://github.com/isarrider/nzbget/pull/241) | – |
| 🟢 | [Status page: times and seconds](#status-page-times-and-seconds) | Bug: wrong time | The same bug there. Three places | +58&nbsp;−10 | 0 | [#242](https://github.com/isarrider/nzbget/pull/242) | – |
| 🟢 | [Window of a download](#window-of-a-download) | Bug: useless requests | The same bug there. One file | +148&nbsp;−16 | 0 | [#243](https://github.com/isarrider/nzbget/pull/243), [#246](https://github.com/isarrider/nzbget/pull/246) | – |
| 🟢 | [Redirects to another host](#redirects-to-another-host) | Bug: failed download | The same bug there. Two places | +86&nbsp;−10 | 0 | [#247](https://github.com/isarrider/nzbget/pull/247) | – |
| 🟢 | [Dates in feeds](#dates-in-feeds) | Bug: wrong age | The same bug there. One function | +89&nbsp;−26 | 0 | [#249](https://github.com/isarrider/nzbget/pull/249) | – |
| 🟢 | [Windows: emojis](#windows-emojis) | Bug: wrong names | The same bug there. Two lines | +58&nbsp;−10 | 0 | [#248](https://github.com/isarrider/nzbget/pull/248) | – |
| 🟢 | [Windows: connections and tray](#windows-connections-and-tray) | Bug: waiting | The same bug there. Several places | +156&nbsp;−27 | 0 | [#254](https://github.com/isarrider/nzbget/pull/254), [#251](https://github.com/isarrider/nzbget/pull/251) | – |
| 🟢 | [Health check of settings](#health-check-of-settings) | Bug: wrong message | The same bug there. Two places | +29&nbsp;−17 | 0 | [#250](https://github.com/isarrider/nzbget/pull/250) | – |
| 🟢 | [Archives called "partner"](#archives-called-partner) | Bug: ignored file | The same bug there. One place | +9&nbsp;−10 | 0 | [#255](https://github.com/isarrider/nzbget/pull/255) | – |
| 🟢 | [XML-RPC: texts with "&"](#xml-rpc-texts-with-) | Bug: empty text | The same bug there. One line | +12&nbsp;−1 | 0 | [#253](https://github.com/isarrider/nzbget/pull/253) | – |
| 🟢 | [7-Zip and a full disk](#7-zip-and-a-full-disk) | Bug: wrong status | The same bug there. One file | +46&nbsp;−0 | 0 | [#257](https://github.com/isarrider/nzbget/pull/257) | – |
| 🟢 | [Next best duplicate](#next-best-duplicate) | Bug: no backup | The same bug there. One function | +63&nbsp;−25 | 0 | [#258](https://github.com/isarrider/nzbget/pull/258) | – |
| 🟢 | [Download without any files left](#download-without-any-files-left) | Bug: stuck download | The same bug there. One place | +30&nbsp;−0 | 0 | [#259](https://github.com/isarrider/nzbget/pull/259) | – |
| 🟢 | [Text interface and command line](#text-interface-and-command-line) | Bug: crash | The same bug there. Two places | +82&nbsp;−20 | 0 | [#260](https://github.com/isarrider/nzbget/pull/260) | – |
| 🟢 | [IPv6 addresses in URLs](#ipv6-addresses-in-urls) | Bug: failed download | The same bug there. Two places | +25&nbsp;−6 | 0 | [#261](https://github.com/isarrider/nzbget/pull/261) | – |
| 🟢 | [Tests do not fail at random](#tests-do-not-fail-at-random) | Tests: race condition | The unit test is ✅ merged ([#1174](https://github.com/nzbgetcom/nzbget/pull/1174)). Left: a crash of the test news server, a few lines | +12&nbsp;−3 | 0 | [#151](https://github.com/isarrider/nzbget/pull/151) | – |
| 🟢 | [Shortcuts of other pages](#shortcuts-of-other-pages) | Bug: missing case | The same bug there. Two files | +20&nbsp;−7 | 0 | [#202](https://github.com/isarrider/nzbget/pull/202) | – |
| 🟢 | [Browser tab is updated in the background](#remaining-time-in-the-browser-tab) | Bug: display | One place in `index.js`. A bug there too | +60 | 0 | [#105](https://github.com/isarrider/nzbget/pull/105) | – |
| 🟢 | [Right day after midnight and after 2033](#right-day-after-midnight-and-after-2033) | Bug: wrong time zone, overflow | A few lines in five files. The same bugs there | +72&nbsp;−38 | 0 | [#117](https://github.com/isarrider/nzbget/pull/117) | – |
| 🟢 | [Adding a download during a reload](#adding-a-download-during-a-reload) | Bug: race condition, waits until a timeout | Four files. The same bug there, and adding is faster | +98&nbsp;−16 | +4&nbsp;KB | [#116](https://github.com/isarrider/nzbget/pull/116) | – |
| 🟢 | [Small findings of the review](#small-findings-of-the-review) | Bug: several small ones | Each finding is its own commit. All but one are bugs there too | +30&nbsp;−12 | 0 | [#115](https://github.com/isarrider/nzbget/pull/115) | – |
| 🟢 | [Build number](#build-number) | Feature | Two places. The link to the commit has to point to upstream | +110&nbsp;−5 | 0 | [#106](https://github.com/isarrider/nzbget/pull/106) | – |
| 🟡 | [Daily backup of the statistics](#daily-backup-of-the-statistics) | Feature | The branch is ready, but needs [#1141](https://github.com/nzbgetcom/nzbget/pull/1141) first | +362&nbsp;−22 | +4&nbsp;KB | [#54](https://github.com/isarrider/nzbget/pull/54) | – |
| 🟡 | [Colors of the themes in one file](#colors-of-the-themes-in-one-file) | Clean-up | Replaces two files of upstream. Better after [#1147](https://github.com/nzbgetcom/nzbget/pull/1147), and without "Modern" and "Black" | +1,206&nbsp;−1,405 | 0 | [#134](https://github.com/isarrider/nzbget/pull/134) | – |
| 🟡 | [Theme "Black" for OLED, "Auto" like the system](#appearance) | Look | Without the rest of "Appearance". Better after [#1147](https://github.com/nzbgetcom/nzbget/pull/1147) | +81&nbsp;−4 | 0 | [#41](https://github.com/isarrider/nzbget/pull/41), [#49](https://github.com/isarrider/nzbget/pull/49) | – |
| 🟡 | [Actions as buttons](#actions-as-buttons) | Look | Easy to move over, but it changes how "Actions" works, so upstream has to want it | +92&nbsp;−37 | 0 | [#82](https://github.com/isarrider/nzbget/pull/82) | – |
| 🟡 | [Less CPU for the web-interface](#less-cpu-for-the-web-interface) | Performance | Only the parts for pages that upstream has too, and a new measurement | +112&nbsp;−23 | 0 | [#85](https://github.com/isarrider/nzbget/pull/85) | – |
| 🟡 | [Parts of each file](#parts-of-each-file) | Feature | Stands alone and few conflicts, but about 700 lines and a new API method | +729&nbsp;−7 | +12&nbsp;KB | [#64](https://github.com/isarrider/nzbget/pull/64) | – |
| 🟡 | [What each connection does](#what-each-connection-does) | Feature | The page stands alone, about 1,300 lines and a new API method. The panel needs the strip | +2,213&nbsp;−196 | +40&nbsp;KB | [#199](https://github.com/isarrider/nzbget/pull/199), [#203](https://github.com/isarrider/nzbget/pull/203), [#207](https://github.com/isarrider/nzbget/pull/207), [#216](https://github.com/isarrider/nzbget/pull/216), [#266](https://github.com/isarrider/nzbget/pull/266) | – |
| 🟡 | [Lists without pages](#lists-without-pages) | Feature | Changes the table of all lists, about 400 lines | +426&nbsp;−56 | 0 | [#95](https://github.com/isarrider/nzbget/pull/95) | – |
| 🟡 | [Own code for windows and menus](#own-code-for-windows-and-menus) | Clean-up | [#1151](https://github.com/nzbgetcom/nzbget/pull/1151) first | +333&nbsp;−678 | −4&nbsp;KB | [#174](https://github.com/isarrider/nzbget/pull/174) | [⚠️](#breaking-changes-compared-to-upstream) |
| 🔴 | [Page "Status and Statistics"](#page-status-and-statistics) | Feature | Needs [#1152](https://github.com/nzbgetcom/nzbget/pull/1152) first, and replaces a dialog of upstream | +533&nbsp;−1,172 | 0 | [#50](https://github.com/isarrider/nzbget/pull/50), [#55](https://github.com/isarrider/nzbget/pull/55), [#111](https://github.com/isarrider/nzbget/pull/111) | – |
| 🔴 | [Steps and result of the repair](#steps-and-result-of-the-repair) | Feature | Changes the par-check and the list, and needs a new API method | +934&nbsp;−14 | +12&nbsp;KB | [#70](https://github.com/isarrider/nzbget/pull/70), [#78](https://github.com/isarrider/nzbget/pull/78) | – |
| 🔴 | [Comparison with the par2 file while loading](#comparison-with-the-par2-file-while-loading) | Feature | Needs "Steps and result of the repair" first. Without the display it could stand alone | +1,251&nbsp;−79 | +40&nbsp;KB | [#130](https://github.com/isarrider/nzbget/pull/130) | – |
| 🔴 | [Files in the list of downloads](#files-in-the-list-of-downloads) | Feature | Needs "Parts of each file" and "Steps and result of the repair" first | +1,989&nbsp;−351 | +20&nbsp;KB | [#75](https://github.com/isarrider/nzbget/pull/75), [#79](https://github.com/isarrider/nzbget/pull/79), [#107](https://github.com/isarrider/nzbget/pull/107), [#112](https://github.com/isarrider/nzbget/pull/112), [#114](https://github.com/isarrider/nzbget/pull/114), [#141](https://github.com/isarrider/nzbget/pull/141), [#189](https://github.com/isarrider/nzbget/pull/189), [#200](https://github.com/isarrider/nzbget/pull/200) | – |
| 🔴 | [Strip with live graph](#strip-with-live-graph) | Feature | Needs "Status and Statistics" first. Its quota is offered: ⏳ [#1160](https://github.com/nzbgetcom/nzbget/pull/1160) | +1,047&nbsp;−149 | +4&nbsp;KB | [#59](https://github.com/isarrider/nzbget/pull/59), [#67](https://github.com/isarrider/nzbget/pull/67), [#72](https://github.com/isarrider/nzbget/pull/72), [#96](https://github.com/isarrider/nzbget/pull/96), [#104](https://github.com/isarrider/nzbget/pull/104) | – |
| 🔴 | [Panel to pause and limit the speed](#panel-to-pause-and-limit-the-speed) | Feature | Needs the strip first, and replaces the menu in the top bar | +1,039&nbsp;−415 | +8&nbsp;KB | [#92](https://github.com/isarrider/nzbget/pull/92), [#93](https://github.com/isarrider/nzbget/pull/93) | – |

### Only for this fork

| | Change | Type | Upstream | Lines | Size | Fork | Breaking |
|---|---|---|---|---|---|---|---|
| 🏠 | [Appearance](#appearance) | Look | The look "Modern" and the flat icons are a matter of taste and would have to be maintained twice | +877&nbsp;−155 | +4&nbsp;KB | [#38](https://github.com/isarrider/nzbget/pull/38), [#41](https://github.com/isarrider/nzbget/pull/41), [#43](https://github.com/isarrider/nzbget/pull/43), [#46](https://github.com/isarrider/nzbget/pull/46), [#49](https://github.com/isarrider/nzbget/pull/49), [#80](https://github.com/isarrider/nzbget/pull/80) | – |
| 🏠 | [Root certificates downloaded, with a seal](#root-certificates-downloaded-with-a-seal) | Feature | Removes the option `CertStore`, and downloads a file at every start | +3,072&nbsp;−618 | +104&nbsp;KB | [#8](https://github.com/isarrider/nzbget/pull/8), [#9](https://github.com/isarrider/nzbget/pull/9), [#28](https://github.com/isarrider/nzbget/pull/28), [#71](https://github.com/isarrider/nzbget/pull/71), [#76](https://github.com/isarrider/nzbget/pull/76), [#81](https://github.com/isarrider/nzbget/pull/81) | [⚠️](#breaking-changes-compared-to-upstream) |
| 🏠 | [Update check for this fork](#update-check-for-this-fork) | Feature | Asks for the news of this fork | +1,340&nbsp;−717 | +24&nbsp;KB | [#121](https://github.com/isarrider/nzbget/pull/121), [#127](https://github.com/isarrider/nzbget/pull/127), [#135](https://github.com/isarrider/nzbget/pull/135), [#169](https://github.com/isarrider/nzbget/pull/169), [#206](https://github.com/isarrider/nzbget/pull/206), [#209](https://github.com/isarrider/nzbget/pull/209), [#214](https://github.com/isarrider/nzbget/pull/214) | – |
| 🏠 | [Only English and German](#only-english-and-german) | Clean-up | Upstream is for people with other languages too | +35&nbsp;−22 | −824&nbsp;KB | [#118](https://github.com/isarrider/nzbget/pull/118), [#122](https://github.com/isarrider/nzbget/pull/122) | [⚠️](#breaking-changes-compared-to-upstream) |
| 🏠 | [Everything in German](#everything-in-german) | Bug: missing texts | Upstream creates its translations by itself. The corrections in English could go there | +483&nbsp;−152 | 0 | [#171](https://github.com/isarrider/nzbget/pull/171) | – |

### Types of bugs

| Type | What it means |
|---|---|
| **Data loss** | Files or settings of the user are deleted or damaged |
| Crash | The whole program ends |
| Deadlock | Threads wait for each other. The program does not end, but nothing goes on |
| Race condition | Only happens if two things come at the same moment |
| Use after free | Memory is used after it was given back. Often a crash, sometimes wrong values |
| Uninitialized memory | A value is used before it was set, so it is random |
| Error ignored | Something failed, e.g. writing to a full disk, and the program goes on as if it had worked |
| Missing case | Something that is allowed was not thought of |
| CSRF | Another website sends commands through the browser of the user |

Memory leaks (memory that is never given back) were searched for once, on 26 December 2026: none after 11,020 answers of the API and 75 downloads. The [weekly checks](docs/WEEKLY_CHECKS.md) do not look for them.

### About the numbers

**Lines:** added and removed lines of the pull requests in the row, as GitHub counts them. "Code only" in the details is without tests, documentation and option texts. Later pull requests can change lines of earlier ones again, so the difference to upstream is smaller.

**Size:** how much larger or smaller the program became with these pull requests. Measured with the Linux version (64-bit, Release, without debug symbols), which grows in steps of 4 KB, so "0" can also be a little more or less. On Windows it can differ, for example for the regular expressions: there the old library was part of the program, on Linux it belongs to the system.

The program is about 0.8 MB larger because of the built-in files. The download engine is the same as upstream, except for [articles that always fail](#articles-that-always-fail-are-given-up). The format of the queue files is the same.

The API has seven methods more: [`fileparts`](docs/api/FILEPARTS.md), [`connections`](docs/api/CONNECTIONS.md), [`completedfiles`](docs/api/COMPLETEDFILES.md), [`repairinfo`](docs/api/REPAIRINFO.md), [`certificates`](docs/api/CERTIFICATES.md), [`confirmcertificates`](docs/api/CONFIRMCERTIFICATES.md) and [`downloadcertificates`](docs/api/DOWNLOADCERTIFICATES.md). The method `status` has some fields more, and `config` the read-only value `Build`.

The workflow *windows build* makes only the 64-bit `nzbget.exe` and uploads it without a zip file, no setup. The workflow *tests* runs only on Windows and Linux, and a new run cancels the older one of the same branch.

Three workflows only exist in this fork: *web-interface* [tests all pages with Chrome, Firefox and Safari](docs/WEBUI_TESTING.md) and [130 downloads with repair, renaming and unpacking](docs/FUNCTIONAL_TESTING.md), *upstream check* [looks every night if new changes of upstream fit](docs/UPSTREAM_CHECK.md), and *weekly checks* [looks for mistakes with memory and threads](docs/WEEKLY_CHECKS.md).

More details: [built-in web-interface](docs/LINUX.md#built-in-web-interface), [files needed next to `nzbget.exe`](docs/WINDOWS.md#7-files-needed-next-to-nzbgetexe).

### Branches of the upstream pull requests

Each branch has only this one change on top of the upstream version, except [#1151](https://github.com/nzbgetcom/nzbget/pull/1151):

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
- **[#1165](https://github.com/nzbgetcom/nzbget/pull/1165):** `bugfix/rar-header-decryption`
- **[#1166](https://github.com/nzbgetcom/nzbget/pull/1166):** `bugfix/post-delete-crash`
- **[#1167](https://github.com/nzbgetcom/nzbget/pull/1167):** `bugfix/missing-main-par`
- **[#1168](https://github.com/nzbgetcom/nzbget/pull/1168):** `bugfix/par-scan-other-files`
- **[#1169](https://github.com/nzbgetcom/nzbget/pull/1169):** `bugfix/unfinished-par-files`
- **[#1170](https://github.com/nzbgetcom/nzbget/pull/1170):** `bugfix/join-files-on-full-disk`
- **[#1171](https://github.com/nzbgetcom/nzbget/pull/1171):** `bugfix/copy-errors`
- **[#1172](https://github.com/nzbgetcom/nzbget/pull/1172):** `bugfix/url-write-errors`
- **[#1173](https://github.com/nzbgetcom/nzbget/pull/1173):** `bugfix/merge-unpacked-folders`
- **[#1175](https://github.com/nzbgetcom/nzbget/pull/1175):** `bugfix/save-config-safely`
- **[#1181](https://github.com/nzbgetcom/nzbget/pull/1181):** `fix/nzb-archives-same-name`
- **[#1182](https://github.com/nzbgetcom/nzbget/pull/1182):** `fix/long-file-names`
- **[#1183](https://github.com/nzbgetcom/nzbget/pull/1183):** `fix/finished-file-not-renamed`
- **[#1184](https://github.com/nzbgetcom/nzbget/pull/1184):** `fix/direct-rename-start`
- **[#1185](https://github.com/nzbgetcom/nzbget/pull/1185):** `fix/direct-rename-paused-files`
- **[#1186](https://github.com/nzbgetcom/nzbget/pull/1186):** `fix/create-folder-below-root`
- **[#1187](https://github.com/nzbgetcom/nzbget/pull/1187):** `fix/server-retention`
- **[#1188](https://github.com/nzbgetcom/nzbget/pull/1188):** `fix/finished-articles-loaded-twice`
- **[#1189](https://github.com/nzbgetcom/nzbget/pull/1189):** `fix/http-header-in-two-packets`
- **[#1191](https://github.com/nzbgetcom/nzbget/pull/1191):** `fix/lost-news-server`
- **[#1192](https://github.com/nzbgetcom/nzbget/pull/1192):** `fix/subtitle-names`
- **[#1193](https://github.com/nzbgetcom/nzbget/pull/1193):** `fix/damaged-extension`
- **[#1194](https://github.com/nzbgetcom/nzbget/pull/1194):** `fix/killed-program`
- **[par2cmdline-turbo #11](https://github.com/nzbgetcom/par2cmdline-turbo/pull/11):** `bugfix/damaged-files-with-empty-blocks` in the fork of the library. After the merge upstream needs a new version of it (`PAR2_TURBO_VERSION_TAG` in `cmake/par2-turbo.cmake`), then the patch of this fork can go

The library gets its changes from Parchive/par2cmdline through animetosho/par2cmdline-turbo. The fix is merged in the first one and comes to the others with their next updates. #11 only brings it to NZBGet sooner:

- **[animetosho/par2cmdline-turbo #63](https://github.com/animetosho/par2cmdline-turbo/pull/63):** `bugfix/empty-blocks`. Closed on 27 December 2026: this project takes its changes from Parchive, so #435 is enough
- **[Parchive/par2cmdline #435](https://github.com/Parchive/par2cmdline/pull/435):** `bugfix/empty-blocks-parchive`. ✅ Merged on 26 December 2026, in the simpler version that this fork uses too

`feature/statistics-backup` (daily backup of the statistics) needs the code of [#1141](https://github.com/nzbgetcom/nzbget/pull/1141). It can be offered after upstream has merged that one.

`feature/read-path` (larger read size in the old download engine) is only kept for reference: upstream removed that engine in [#1131](https://github.com/nzbgetcom/nzbget/pull/1131).

## Details of the changes

In the same order as the tables above.

### Cut-off NZB files are noticed at once

NZB files that list only the first parts of each file:

- **Upstream:** Looks complete, the health is 100%. Everything is loaded, and then the unpacking fails. Reported in [issue #1099](https://github.com/nzbgetcom/nzbget/issues/1099)
- **This fork:** The number of parts in the subject is compared with the listed ones, and the missing parts count. So the health is right from the start, and `HealthCheck` can stop the download before anything is loaded. If the number in the subject is wrong, which happens in obfuscated posts, it is ignored
- **Lines, code only:** +95

### Damaged files are checked in seconds

The check of a damaged file before the repair, if the original has a block that is all zeros:

- **Upstream:** Can take hours and blocks the queue. Deleting the download does nothing meanwhile. Reported in [issue #1098](https://github.com/nzbgetcom/nzbget/issues/1098)
- **This fork:** A few seconds, with exactly the same result, and it can be stopped at any time. The bug is in par2cmdline-turbo, so the build applies the patch `cmake/patches/par2-turbo-empty-blocks.patch`. It can go once upstream has a version with it
- **Changed later:** the first version could overflow the stack if somebody makes a file with thousands of different blocks that have the same checksum. mnightingale found that in [Parchive/par2cmdline#435](https://github.com/Parchive/par2cmdline/pull/435) and wrote a simpler version, which is used now
- **Also:** `PostStageProgress` in the API was a random number for downloads that are not in post-processing
- **Lines, code only:** +177 −1

### Buttons stay visible

- **Upstream:** The buttons above a list and the header of the table scroll away. To move a download from the end of a long list you have to scroll back up first. Requested in [issue #765](https://github.com/nzbgetcom/nzbget/issues/765)
- **This fork:** They stay at the upper edge, for downloads, history and messages. Not on phones, there is too little space
- **Lines, code only:** +48 −5

### Split files on a full disk

Downloads that are split into `movie.mkv.001`, `movie.mkv.002` and so on, which NZBGet joins:

- **Upstream:** If the disk gets full, the joined file is cut off, the download is successful, and the complete parts are deleted. Two split files in one download are never joined
- **This fork:** `WARNING/SPACE`, and all parts stay. Each split file is joined on its own
- **Lines, code only:** +29 −15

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

### Copying to a full disk

- **Upstream:** Copying counts as successful even if nothing was written. Moving a finished download to a full disk leaves half a file with the right name
- **This fork:** Both are noticed, the half file is removed, and the original stays
- **Lines, code only:** +28 −5

### A full disk does not destroy saved data

Queue, history, feeds and statistics (`QueueDir`) when the disk is full:

- **Upstream:** The failed write is not noticed, and the empty file replaces the good one. After a restart everything is gone
- **This fork:** The old files stay until the new ones are written completely, and the save is repeated once there is space
- **Lines, code only:** +73 −9

### NZB files with the same name in archives

- **Upstream:** If two archives in `NzbDir` each have an NZB of the same name, the second one cannot be moved because the first one is still there. The archive is deleted anyway, so the second download is lost
- **This fork:** The second one gets another name, e.g. `download (1).nzb`. If an NZB cannot be moved for another reason, the archive is kept in `_processed`
- **Lines, code only:** +29 −21

### Finished file that cannot be renamed

- **Upstream:** A file is called `123.out.tmp` while it is loading. If it cannot get its real name at the end, the program goes on as if it had, and repair and unpacking do not find it. On Windows that happens if a virus scanner has the file open at this moment
- **This fork:** On Windows it tries again for up to three seconds. If it still fails, the queue knows the name the file really has
- **Lines, code only:** +27 −6

### Names that are too long for the disk

- **Upstream:** File systems take 255 characters. A file with a longer name in the NZB keeps the name `123.out.tmp`, and the download is reported as successful. With `DirectWrite=no` all downloads are paused, and the file is loaded again after each continue
- **This fork:** The name is cut to 240 characters. The extension stays, and a short code keeps names different that only differ at the end
- **Lines, code only:** +13

### Direct Rename starts at once

With the option `DirectRename`, files get their real names while they are loading:

- **Upstream:** It waits until one more file is complete after the small par2 file, so a download with one large file keeps its wrong name until the end. After the renaming all files are resumed, also those the user has paused
- **This fork:** It starts when the par2 file is complete, and files that were paused by the user stay paused
- **Lines, code only:** +6 −2

### Folders directly below the root

- **Upstream:** On Linux a folder like `/downloads` in the settings cannot be created if it does not exist, also not with the needed rights
- **This fork:** It is created
- **Lines, code only:** +2 −2

### Retention of a news server

- **Upstream:** The option `Server1.Retention` has no effect since the new download engine. The date of a file is compared with a clock that starts at zero with the computer, so no file is ever too old, and the server is asked for articles it does not have anymore
- **This fork:** Articles that are older than the retention go directly to the next server. If no server keeps them that long, they fail at once
- **Lines, code only:** +16 −2

### Nothing is loaded twice when a server is switched on

- **Upstream:** When a news server is switched on, all articles that are loading at that moment are loaded a second time, although they are complete a moment later. The same happens if a quota or the scheduler moves the articles to other servers. The download is still correct, but it costs traffic, also on block accounts
- **This fork:** An article that is complete stays complete
- **Lines, code only:** +5 −4

### Header in two network packets

- **Upstream:** Answers of web servers (update check, extensions, root certificates) start with a header that ends with an empty line. If this empty line is split between two network packets and the content has an empty line too, the request fails. Rare, and the next try normally works
- **This fork:** The end of the header is found, wherever it is split
- **Lines, code only:** +13 −28

### News server lost after moving

- **Upstream:** If a news server, feed or category is moved in the settings and another one is deleted before saving, one of the remaining ones is lost
- **This fork:** All stay
- **Lines, code only:** +6 −0

### Subtitles keep their language

- **Upstream:** After unpacking `Movie.en.forced.srt` becomes `Movie.srt`, and `Subs/2_English.srt` and `Subs/3_English.srt` become `Movie.srt` and `Movie.duplicate1.srt`
- **This fork:** Subtitles that fit to the video are not renamed, the others keep language, country and kind
- **Lines, code only:** +50 −17

### Damaged extension

- **Upstream:** One damaged `manifest.json`, or an old script with the line `### TASK TIME:` and nothing behind it, and the program ends at the start without a message
- **This fork:** The extension is left out, and a message says why
- **Lines, code only:** +87 −80

### Killed 7-Zip or unrar

- **Upstream:** If Linux ends 7-Zip because the memory is full, this counts as a success. An archive with NZB files is deleted after that
- **This fork:** It is a failure, the archive stays
- **Lines, code only:** +3 −6

### Articles that always fail are given up

Articles whose connection always fails:

- **Upstream:** Requested without limit, and a backup server with a higher `Level` is not asked
- **This fork:** If the server drops the connection for an article 3 times after the login, or does not answer, the next server is asked. Without another server the article fails. If a server cannot be reached or refuses the login, nothing is counted: the articles wait until it works again
- **Lines, code only:** +66 −7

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
- **This fork:** jQuery 4.1.0, and only the parts of Bootstrap that are used: 40 instead of 99 KB of styles. Its scripts are replaced, see [Own code for windows and menus](#own-code-for-windows-and-menus). Style rules that never applied and those for browsers from around 2012 are gone
- **Fixed later:** with the new jQuery a window could show and save the name of the download that was open before ([#237](https://github.com/isarrider/nzbget/pull/237)). The same is fixed in [#1151](https://github.com/nzbgetcom/nzbget/pull/1151)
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

### Folder of another download is not deleted

Without `InterDir` all downloads with the same name use the same folder. A skipped duplicate has the folder of the good download:

- **Upstream:** Deleting the duplicate from the history, or "Download again" for it, deletes the folder of the good download with everything in it
- **This fork:** The folder stays if it also belongs to a download in the queue or to a successful one, or if the entry has never written files. It is still deleted if a failed download has written files there and the good one is not in the history any more
- **Lines, code only:** +86 −36

### Direct unpack does not delete the download folder

With `DirectUnpack=yes` and `UseTempUnpackDir=no`:

- **Upstream:** One damaged volume, or stopping the download, deletes the whole folder of the download, also files that were in it before
- **This fork:** Everything stays
- **Lines, code only:** +3 −2

### Files behind a link are not deleted

If a folder that is deleted has a link to another folder in it (on Windows also a junction):

- **Upstream:** Everything in the other folder is deleted
- **This fork:** Only the link is deleted
- **Lines, code only:** +40 −4

### Archives from an archive are not deleted

With `UseTempUnpackDir=no` and an archive that contains archives, such as subtitles:

- **Upstream:** They are deleted after unpacking together with the archives of the download
- **This fork:** They stay
- **Lines, code only:** +16 −3

### NZB folder that disappears

- **Upstream:** The program ends if the folder `NzbDir` is gone for a moment, for example on a network drive. A file that is copied slowly is taken before it is complete, because `NzbDirFileAge` does not notice changes
- **This fork:** One warning, and it goes on when the folder is back. Files are taken when they have not changed for `NzbDirFileAge`
- **Lines, code only:** +33 −7

### Archive with several NZB files from a URL

- **Upstream:** The program crashes. If all NZB files in the archive are broken, the URL stays in the queue forever
- **This fork:** All are added with the category and priority of the URL. If none is good, the URL is in the history as failed
- **Lines, code only:** +49 −21

### Direct unpack does not block the program

- **Upstream:** If the last volume is missing and another file is completed at the same moment, the program can block forever. Unpacked files of a deleted download with several archives stay in `_unpack`
- **This fork:** Both do not happen any more, and volumes that come at the wrong moment are not missed
- **Lines, code only:** +89 −46

### Par-check does not wait for a deleted file

- **Upstream:** If the last repair file is deleted right after the par-check has asked for it, the par-check waits forever
- **This fork:** It looks again
- **Lines, code only:** +16 −23

### Several feed previews at once

- **Upstream:** While typing in the filter dialog, a preview can show the results of another filter
- **This fork:** Each preview has its own list
- **Lines, code only:** +19 −14

### History survives a power failure

- **Upstream:** If the power fails just when a download moves from the queue to the history, the history is not loaded at the next start, and then replaced with an empty one. A damaged `queue` or `history` file is replaced too
- **This fork:** Each file is loaded on its own. A damaged one is kept as `<name>.unreadable-<time>`
- **Lines, code only:** +98 −91

### Damaged files in the queue

- **Upstream:** If the state of an unfinished file is half written after a power failure, the program crashes when this download goes on, again after each start. Other downloads can lose their progress. If the lists of articles of a new download are lost, it never starts, or it ends as a success without these files
- **This fork:** Only the damaged file starts from the beginning. Lost lists are read again from the NZB file, or the files count as failed
- **Lines, code only:** +153 −63

### Repair with duplicates leaves their files alone

- **Upstream:** With `ParScan=dupe` the files of a duplicate are deleted or moved after they have helped with a repair. The other files of the download itself are not looked at, and `unrar` has less than a second instead of a minute to list the files of a duplicate
- **This fork:** The files of duplicates are only read, and the other two work
- **Lines, code only:** +48 −8

### Duplicate mode survives a restart

- **Upstream:** After each restart the duplicate mode of all downloads is "Score", also if it was "All" or "Force". The reason why a download is loaded again is lost too
- **This fork:** Both stay as they were
- **Lines, code only:** +1 −1

### RAR archives in several folders

- **Upstream:** If a download has several folders with RAR archives with random names, the archives of the first folder can be moved into the next one
- **This fork:** Each folder on its own
- **Lines, code only:** +4

### Quick check of damaged files

- **Upstream:** The quick check of a damaged file often gives up, and then the whole file is read again
- **This fork:** It gives up only if the file is really different
- **Lines, code only:** +21 −32

### Moving to the final folder keeps new files

- **Upstream:** After moving a finished download from `InterDir` to `DestDir` the old folder is deleted with everything in it. A file that a script or another program has written there in the meantime is gone
- **This fork:** Only empty folders are deleted. New files are moved too, up to three times, and if some are still left there is a warning
- **Lines, code only:** +41 −8

### A failed update keeps the extension

- **Upstream:** The old version of an extension is deleted before the new one is unpacked. If the download is broken, the extension is gone
- **This fork:** The old version is put aside, and comes back if something fails
- **Lines, code only:** +48 −27

### Clock before the first day of the statistics

- **Upstream:** If the clock of the computer is before the first day of the statistics, for example at the start of a small computer without a battery, the program stops as soon as the web-interface is opened. If the clock is set back during a download, the speed is negative
- **This fork:** Both are right, and all days keep their date
- **Lines, code only:** +13 −2

### No crash without a history

- **Upstream:** With `KeepHistory=0` a download is still used after it was deleted: after a speed test, and if a duplicate or an unreadable NZB file is added
- **This fork:** It is deleted last
- **Lines, code only:** +3 −2

### Incomplete news server in the settings

- **Upstream:** If a line like `Server1.Port` is missing in `nzbget.conf`, all statistics start at zero, and `Server2` crashes the program with its first article
- **This fork:** The incomplete server is only switched off
- **Lines, code only:** +21 −18

### Splitting and merging downloads

- **Upstream:** A download that was split off from paused files may never start. The API crashes the program if the same number is given twice when merging or splitting
- **This fork:** Both work. The API also answers correctly whether merging has worked
- **Lines, code only:** +18 −8

### Names of servers and feeds in the scheduler

- **Upstream:** A task for a server with the name `3 Eweka` switches server 3, whatever its real number is. Feeds have the same problem
- **This fork:** The name counts
- **Lines, code only:** +14 −4

### Feed previews with their own file

- **Upstream:** Several previews of a feed, or a preview while it is fetched, write into the same file, and some of them fail. The title of an image after the items replaces the title of the last item
- **This fork:** Each preview has its own file, and the title stays
- **Lines, code only:** +14 −3

### Options of a category from the NZB file

- **Upstream:** If the category comes from the NZB file, its `Unpack=no` has no effect, parameters from the API or a scan script are lost, and a category set by a scan script is replaced
- **This fork:** The options of the category are used, and what the API or a script has set stays
- **Lines, code only:** +27 −12

### Reset of the statistics is saved

- **Upstream:** A reset is only written to the disk after the next download, and the old days stay as empty days in the future
- **This fork:** It is written within 30 seconds, and today is the only day
- **Lines, code only:** +7 −12

### Time limit of the repair

- **Upstream:** `ParTimeLimit` also counts the verification before the repair. After a long verification a repair is cancelled that would have been fast enough
- **This fork:** Only the repair counts, as the help of the option says
- **Lines, code only:** +2 −1

### Volumes without some of the lists

- **Upstream:** Programs can leave out some of the lists in the answer of `servervolumes`. For half of the combinations it is no valid JSON then
- **This fork:** All 32 combinations are valid
- **Lines, code only:** +5 −6

### Redirects without a space

- **Upstream:** A redirect like `Location:https://...`, without a space after the colon, is not followed, and the URL fails
- **This fork:** The space is optional, as in the standard
- **Lines, code only:** +25 −7

### Post-processing without pauses

- **Upstream:** Each of the up to eight steps waits until the program looks again, up to 0.2 s. A small download needs 1.6 s until it is in the history
- **This fork:** The end of a step starts the next one: 0.01 s
- **Lines, code only:** +134 −29

### Fewer wake-ups while waiting

- **Upstream:** URLs that wait because the download is paused are searched ten times a second. The tray icon on Windows looks for messages 50 times a second
- **This fork:** The URLs wait until something changes, and the tray icon wakes up five times a second
- **Lines, code only:** +73 −30

### No crash with old options and percent signs

- **Upstream:** Crashes at every start if an old `nzbget.conf` still has `PostProcess`, `NZBProcess` or `NZBAddedProcess`, or if an obsolete option is on the command line and there is no configuration file. A `%` in the error text of an extension gives a random number or a crash
- **This fork:** A message that the option is obsolete, and the right text. The compiler checks all text templates in every build now, so a value that does not fit is an error. This is how the crashes were found
- **Lines, code only:** +137 −123, nearly all of them only `const` at the templates

### Numbers used by two threads

- **Upstream:** The list of open connections is read while another thread changes it. State and times of the post-processing are not protected
- **This fork:** All of them are protected. The weekly checks that found it only exist here
- **Lines, code only:** +36 −23

### Special characters in the API

- **Upstream:** Passwords and other parameters that come with a new download are stored as they were sent, so a password with `"`, `\`, `&` or `<` is wrong, also from the upload dialog. The form of these parameters that is described in the documentation does not work with JSON. An `ü` that is sent as `\u00fc` (Python, PHP) becomes an invalid character. Emojis become a dot in the answers, and the settings page saves the dot
- **This fork:** All texts are stored as they were meant
- **Lines, code only:** +79 −5

### Login with many cookies

- **Upstream:** Only the first 1,000 characters of the cookies are read. Browsers send the cookies of all services on the same address, so the login can be missing and the login page comes again. A `POST` without content never gets an answer
- **This fork:** Up to 64 KB of cookies are read, and a request without content gets an error at once
- **Lines, code only:** +25 −2

### Paused downloads after a speed test

- **Upstream:** After a network speed test the downloads are resumed, also if they were paused before
- **This fork:** They are in the same state as before the test
- **Lines, code only:** +1 −4

### Optional parameter of the feed preview

- **Upstream:** Without the last parameter, which is optional, the API method `previewfeed` looks at a value that was never set. That can crash the program
- **This fork:** The parameter can be left out
- **Lines, code only:** +5 −1

### Wrong values in the settings

- **Upstream:** The program crashes at the start, without a message, if `ParCheck` or `FileNaming` has a value that does not exist or is empty. It never starts if an option refers to itself. If a Windows editor saved the file with the UTF-8 mark, an option in the first line is ignored
- **This fork:** There is a message with the line in the file, and the program starts with the default. The UTF-8 mark is no problem
- **Lines, code only:** +31 −8

### Several script folders

- **Upstream:** `ScriptDir` can have several folders, but `one;two` creates one folder with this name, and the second one is reported as missing
- **This fork:** Each folder is checked and created
- **Lines, code only:** +30 −1

### Very high speed limit

- **Upstream:** A speed limit from 2,097,152 KB/s on becomes negative or another limit, and 4,194,304 KB/s means no limit
- **This fork:** It becomes the highest possible limit, 2 GB/s
- **Lines, code only:** +19 −5

### File before the switches

- **Upstream:** `nzbget movie.nzb -A` tries to add a file called `-A`. Only `nzbget -A movie.nzb` works. Not on Windows
- **This fork:** Both orders work
- **Lines, code only:** +12 −11

### Windows folders with umlauts

- **Upstream:** With an umlaut in the path, for example `C:\Users\Müller`, the `nzbget.conf` next to the program is not found, `-c` does not work, "Edit config" in the tray menu does not open the file, and scripts get wrong folders in their environment
- **This fork:** Windows uses UTF-8 for the program. Needs Windows 10 1903 or newer; with an older one it is as before
- **Lines, code only:** +31 −24

### Actions for several selected entries

- **Upstream:** The menu of the lists only asks for and changes one entry, also if several are selected. A category with quotation marks can not be chosen
- **This fork:** Question and action are for all of them
- **Lines, code only:** +151 −154

### Search, messages after a restart, links

- **Upstream:** The search finds nothing if there is a colon in the text, for example a time. No new messages come for a long time after NZBGet was restarted. Only `http` links can be clicked, not `https`
- **This fork:** All of it works, and Enter and Escape in the search box too
- **Lines, code only:** +73 −54

### Settings: statistics, extensions, restoring

- **Upstream:** The button "Volume statistics" opens another server if this one has no name. Extensions with a blank in the name can not be moved or switched on. Restoring a backup loses options of tasks and feeds
- **This fork:** All of it works. Changing the language does not lose what was typed
- **Lines, code only:** +117 −120

### Uploading again after an error

- **Upstream:** After an error the second try in the window "Add" does nothing, or adds the address twice. A refused file counts as added
- **This fork:** It works like the first time
- **Lines, code only:** +10 −10

### Status page: times and seconds

- **Upstream:** `=12am` for pausing until a time means noon. The time left can have decimals
- **This fork:** Midnight and whole seconds. A server without an address is left out in the lists
- **Lines, code only:** +10 −10

### Window of a download

- **Upstream:** The statistics of the news servers are still loaded after the window was closed. Without automatic refresh there is one request after the other
- **This fork:** It stops with the window. The buttons for files wait until the list is there
- **Lines, code only:** +31 −16

### Redirects to another host

- **Upstream:** A redirect to `//host/file` is looked up on the old host, and one to `/file?from=https://…` is refused as an unknown protocol
- **This fork:** All usual forms work
- **Lines, code only:** +30 −9

### Dates in feeds

- **Upstream:** Only dates with `+0000` are understood, not with `GMT`. The filter `age` takes such an entry for more than 50 years old
- **This fork:** All usual forms work
- **Lines, code only:** +61 −26

### Windows: emojis

- **Upstream:** Emojis become another character in names of files and in passwords for 7-Zip and unrar
- **This fork:** They stay
- **Lines, code only:** +6 −10

### Windows: connections and tray

- **Upstream:** A refused connection is only noticed after the timeout. Two programs can use the same port without a message. On Linux the program is stopped while connecting if 1024 files are open. After the window "Factory reset" the preferences of the tray have no effect
- **This fork:** Refused at once, one program per port, no limit of files
- **Lines, code only:** +48 −27

### Health check of settings

- **Upstream:** `TimeCorrection` is "very large" from one hour on. An extension with a dot in its name "does not exist". `QueueSort.py` seems right, but is never executed
- **This fork:** The right messages
- **Lines, code only:** +11 −15

### Archives called "partner"

- **Upstream:** RAR archives with NZB files are ignored if there is `.part` somewhere in the name, for example `My.partner.rar`
- **This fork:** Only `.part` with a number at the end counts
- **Lines, code only:** +5 −10

### XML-RPC: texts with "&"

- **Upstream:** In the answers about extensions, system and health check a text with `&` is empty
- **This fork:** The text is there
- **Lines, code only:** +1 −1

### 7-Zip and a full disk

- **Upstream:** A full disk counts as a damaged archive. A repair is started, which needs even more space, and the history only says that unpacking failed
- **This fork:** The status is "SPACE", as with unrar, and there is no repair
- **Lines, code only:** +33 −0

### Next best duplicate

- **Upstream:** If the best duplicate from the history can not be loaded because its NZB file is gone, the others are not tried
- **This fork:** It is the turn of the next one
- **Lines, code only:** +39 −25

### Download without any files left

- **Upstream:** If all lists of a download are damaged after a power failure and the NZB file is gone, it stays in the queue forever
- **This fork:** It goes to the history as failed
- **Lines, code only:** +10 −0

### Text interface and command line

- **Upstream:** With `OutputMode=curses` the program ends if the window has 8 columns or more than 512. The command line does not say that it only works with passwords up to 31 characters
- **This fork:** Any width works, and there is a message
- **Lines, code only:** +37 −20

### IPv6 addresses in URLs

- **Upstream:** `http://[::1]/file.nzb` does not work
- **This fork:** It works
- **Lines, code only:** +19 −5

### Tests do not fail at random

- **Upstream:** The built-in test news server can crash when it ends (`-q`)
- **This fork:** Fixed. Nothing changes for downloads

### Shortcuts of other pages

- **Upstream:** The keys of a page are also given to the pages after it. "W" or "E" on "Downloads" or "History" sets the page "Messages" to show only warnings or errors, and the other messages seem to be gone
- **This fork:** Only the visible page gets the keys
- **Lines, code only:** +5 −7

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

### Appearance

Settings for the web-interface, in the menu at the top right. They are saved in the browser:

- **Upstream:** Theme light or dark
- **This fork:** Theme (light, dark, black for OLED screens, or the same as the system: light or black), look (classic or modern), and icons (classic or flat). Without a selection only the theme follows the system, everything else looks like upstream
- **Lines, code only:** +794 −102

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

### What each connection does

- **Upstream:** Not shown
- **This fork:** The page "Connections" has a large square for each connection, which fills up with the part that is loading: green loads, orange waits for the server, red means that the server does not have the part. Below is a table with a row for each connection: state, speed, file, part and a time line of the last 1, 2, 5, 10 or 30 minutes. Each block is a part of a file with its number, so slow parts, waiting times and missing parts can be seen. The mouse shows the file and how long the part took. The number in the menu tells how many connections are downloading. The squares are also in the panel that opens with a click on the strip. Each connection notes twice per part what it does, for half an hour; after 5 minutes only the longest state of each second is kept, which limits the memory to less than 200 KB per connection. And the browser only asks while the page or the panel is open
- **API:** New method [`connections`](docs/api/CONNECTIONS.md)
- **Lines, code only:** +1,568 −165

### Lists without pages

Downloads, history and messages:

- **Upstream:** Pages with 5 to 100 records, 1,000 for messages. Drawing 10,000 messages at once would take about 2 seconds, with each new message
- **This fork:** With the setting "Lists" in the appearance menu all records are on one page, and their number is next to the buttons. Only the rows on the screen and some above and below really exist, so it takes about 0.02 seconds, no matter how many there are. Because of that the search of the browser finds only those rows, the search box of NZBGet finds all. How many messages there are depends on the option `LogBuffer`. Pages are still the default
- **Lines, code only:** +426 −56

### Own code for windows and menus

- **Upstream:** The scripts of Bootstrap 2.0.3 from 2012, which are not maintained since 2013
- **This fork:** `webui/widgets.js` with the same names (`modal()`, `tab()`, `data-toggle`), so nothing else had to change. Escape closes only the window on top, and pages are changed at once. The style sheet of Bootstrap is still used
- **Lines, code only:** +246 −678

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
- **Squares:** Each part of a file is a square: after a click, automatically for the first two files that are loading, or for all files (menu "Appearance", "Map")
- **Names:** Always complete. The bar takes the space that is left, or goes below the name
- **API:** New method [`completedfiles`](docs/api/COMPLETEDFILES.md)
- **Lines, code only:** +1,494 −308

### Strip with live graph

Next to the button "RSS Feeds":

- **Upstream:** Nothing
- **This fork:** A strip below the top bar of all pages, with the speed of each second as a graph, the current speed and the volumes. The graph fills the width of the page and shows up to one hour; how much it is, is to the left of it. A bar is the average speed of the last 30 seconds, like the icon in the Windows tray, and a full bar is the full speed. A click opens a large panel in the middle of the window with more numbers and graphs, and the [connections](#what-each-connection-does). In the menu at the top right it can be changed to one bar per day, to a button next to "RSS Feeds" (always on phones), or switched off, and the width of the bars (one pixel for each second, two or four), the numbers and the color can be chosen. With the color "Auto", which is the default, the graph is green at full speed, by the same rule as the icon in the Windows tray. If `DailyQuota` or `MonthlyQuota` is set, it shows how much of it is used, requested in [issue #767](https://github.com/nzbgetcom/nzbget/issues/767)
- **Lines, code only:** +806 −108

### Panel to pause and limit the speed

Next to the big button in the top bar:

- **Upstream:** Speed and remaining time, and a small arrow with a menu. A tick there means that something is stopped
- **This fork:** The arrow opens a panel instead of the menu: the state in a few words, such as "Paused, continues at 18:00", pause or continue, pause for some time or longer, download, unpacking and NZB folder one by one (green means running), and a slider for the speed limit. The steps of the slider depend on how fast the connection is
- **Lines, code only:** +705 −90

### Root certificates downloaded, with a seal

Root certificates for checking encrypted connections:

- **Upstream:** Read from the file next to `nzbget.exe`, which the setup installs
- **This fork:** No file and no option `CertStore`. The certificates are downloaded from <https://curl.se/ca/cacert.pem> at every start and only kept in memory. If that fails, a copy built into the program is used. Other systems use their own certificates. A seal in the top bar of the web-interface shows which ones are in use. A click on it shows the details, which certificate each server has and if it was accepted, and a log; there the certificates can be downloaded again. All news servers are checked at the start, before anything is downloaded: a server that is used without encryption, offers none, or has a refused certificate gives a warning and a red seal. The seal is orange if something has changed on a server since a person looked at it: another issuer of the certificate, weaker encryption, or a certificate that is not checked any more. For this the file `newsservers` in `QueueDir` keeps the issuer and the protocol of each server
- **Lines, code only:** +2,105 −345
- **Proposed upstream:** No, only in this fork

### Update check for this fork

- **Upstream:** Asks nzbget.com for a new version and installs it if NZBGet was installed with the setup. In this fork that would replace it with the official version
- **This fork:** Asks GitHub what was merged since the running program was built, with a button for the newest `nzbget.exe`, and what upstream has that is not here yet. A symbol next to the seal shows the result and the time of the last check: green for nothing new, blue for this fork, yellow for upstream only, gray if GitHub did not answer. Each check is written into the messages. Every three hours, off with `UpdateCheck=none`. An older `nzbget.exe` is never offered. Changes that are only documentation, tests or workflows do not count, because the program would be the same
- **At the start:** The first lines of the messages show the running version and the latest one with the page of its `nzbget.exe`. For that the program itself asks GitHub once
- **Lines, code only:** +912 −572

### Only English and German

- **Upstream:** 21 languages
- **This fork:** English and German. The files of the other languages stay in the source tree, because upstream changes them often and each change would be a conflict. The list `__LOCALES__` in `webui/locales.source.json` decides what is built in
- **Lines, code only:** +18 −20

### Everything in German

- **Upstream:** The same thing has several names, e.g. articles are *Segmente*, *Datensegmente*, *Datenpakete* and *Artikel*. Some spelling mistakes in English. In the help of the feed filter "search string" is missing
- **This fork:** All texts read again in both languages and corrected. The texts of this fork are in German too, about 300 of them were only in English. Tests check that no text is missing and that the German ones fit into the menu. The log and the system check are only in English, as in upstream
- **Lines, code only:** nearly all of them are texts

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

- **After a change in `develop`:** add it to "Not offered yet", between changes that are as easy to move to upstream, with a rating, its type and what is needed, and to the details in the same order.
- **After a breaking change:** add it to "Breaking changes compared to upstream" and mark it in the table.
- **After a pull request to upstream:** move the change to "Offered to upstream" with ⏳, and add it to the list of branches.
- **After upstream has merged it:** set ✅, move it to the top of the table, and delete its details.
- **Tables of changes:** always the same columns. A new type of bug has to be explained in "Types of bugs".
- **After a sync with upstream:** update the commit in "Based on", and remove changes that upstream has taken over.
- **Links:** in the tables the whole name of a change is the link, without code format. Changes that upstream has merged have no link, because their description is gone. Numbers of pull requests are always links
