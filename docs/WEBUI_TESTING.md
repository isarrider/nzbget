## Tests of the web-interface

The tests start a real NZBGet with a small news server and use the web-interface through a real browser, like a person: they click, type, move downloads with the mouse and look at the result, in the page and through the API. They are in `tests/webui`, written in Python with [pytest](https://pytest.org) and [Playwright](https://playwright.dev/python/).

GitHub runs them for each pull request with the engines of Chrome/Edge, Firefox and Safari (workflow *web-interface*). Pull requests that only change `.md` files are not tested. The screenshots are in the artifact `webui-test-results` of the run, for failed tests with `FAILED` in the name.

### What is tested

| File | What it does |
|---|---|
| `test_pages.py` | All pages in all themes, looks and on phones, all sections of the settings, dialogs, menus and languages |
| `test_windows.py` | Windows, menus, tabs and parts that fold in: opening, closing, Escape, clicks beside them |
| `test_downloads.py` | Add a file, pause, panel with speed limit, files of a download, rename, delete, move, search |
| `test_unpack.py` | Without a browser: which archives are deleted after unpacking |
| `test_move.py` | Without a browser: moving the finished files from `InterDir` to `DestDir` |
| `test_queue_files.py` | Without a browser: starting with damaged or outdated files in `QueueDir`, for example after a power failure |
| `test_lists.py` | Lists with pages, and with all records on one page |
| `test_history.py` | Without a browser: which files are deleted together with an entry of the history |
| `test_status.py` | Graph, statistics, certificates, appearance, saving settings, login |
| `test_api.py` | Without a browser: all reading methods of the API answer with valid JSON and XML, also with special names |
| `test_nzb_dir.py` | Without a browser: NZB files in the folder `NzbDir` that are still being copied, and a folder that disappears |
| `test_scheduler.py` | Without a browser: tasks of the scheduler |
| `test_updates.py` | Question to GitHub if there is something new, with made-up answers |
| `test_live_check.py` | Comparison with the par2-file while loading; `par2.py` makes the par2-files |
| `test_texts.py` | Without a browser: all texts and images exist, brackets of the style sheets |
| `test_extensions.py` | Without a browser: updating an extension, also with a broken download |
| `test_urls.py` | Without a browser: URLs that deliver archives with several NZB files, duplicates from a feed |
| `load.py` | No test of pytest: many things at the same time, for the [weekly checks](WEEKLY_CHECKS.md) |

**In every test** the window notices errors by itself: an error in a script, a missing file or a failed request makes the test fail, no matter what it was looking for.

### Run them

```bash
pip install -r tests/webui/requirements.txt
playwright install chromium

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target nzbget
pytest tests/webui
```

| Option | Meaning |
|---|---|
| `--nzbget=build/nzbget` | Program to test |
| `--web-dir=webui` | Take the web-interface from this folder, so changes are tested without a new build. The program has to be built with `-DEMBED_WEBUI=OFF` for that |
| `--browser=firefox` | `chromium` (default), `firefox` or `webkit` |
| `--browser-path=/usr/bin/google-chrome` | Use an installed browser |
| `--output=build/webui-test` | Folder for screenshots, configuration and output of NZBGet |
| `-k move` | Only tests with this word in the name |
| `-n 4` | Four tests at the same time, about three times as fast. GitHub does it like that. Each process has its own NZBGet and its own folder `gw0`, `gw1` … for the output |

### Write a new one

```python
def test_big_button_pauses(nzbget, open_window):
    nzbget.add('Loading', [('movie.mkv', 400, 'slow')])   # name, number of articles, kind (see newsserver.py)
    page = open_window(nzbget, Theme='black')             # settings of the appearance menu
    page.locator('#PauseButton .PlayBlockInner').click()
    nzbget.wait_for(lambda: nzbget.call('status')['DownloadPaused'], 'It is not paused')
```

- `nzbget` has an empty list and history at the start of each test.
- Wait for something (`wait_for`), not for a time, otherwise the test fails on a slow computer.
- `start_nzbget('name', 'Option=value')` starts another NZBGet with other options.
