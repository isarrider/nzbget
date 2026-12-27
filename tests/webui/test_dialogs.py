"""Dialogs to edit downloads."""

import pytest

FILES = [('a.mkv', 3, 'ok'), ('b.mkv', 3, 'ok')]


@pytest.fixture
def two_downloads(nzbget, open_window):
    for name in ('First', 'Second'):
        nzbget.add(name, FILES, paused=True)
    page = open_window(nzbget, SlideAnimation='false')
    page.locator('#DownloadsTable', has_text='Second').wait_for()
    return page


def edit(page, name):
    page.locator('#DownloadsTable a', has_text=name).click()
    page.locator('#DownloadsEdit_NZBName').wait_for()


def close(page, button='#DownloadsEdit_Close'):
    page.locator(button).click()
    page.locator('#DownloadsEditDialog').wait_for(state='hidden')


def test_name_of_another_download(two_downloads, nzbget):
    """What was typed in the dialog of one download must not become the name of the next one."""
    page = two_downloads
    edit(page, 'First')
    page.locator('#DownloadsEdit_NZBName').fill('Typed, but not saved')
    close(page)
    edit(page, 'Second')
    assert page.locator('#DownloadsEdit_NZBName').input_value() == 'Second'
    close(page, '#DownloadsEdit_Save')
    page.wait_for_timeout(500)
    assert nzbget.names() == ['First', 'Second']


def test_name_after_split(two_downloads):
    page = two_downloads
    for name in ('First', 'Second'):
        edit(page, name)
        page.locator('#DownloadsEdit_File').click()
        page.locator('#DownloadsEdit_FileTable tbody tr', has_text='b.mkv').locator('.check').click()
        page.evaluate("DownloadsEditDialog.editActionClick('split')")
        box = page.locator('#DownloadsSplit_NZBName')
        box.wait_for()
        assert box.input_value().startswith(name + ' (')
        box.fill('Typed, but not saved')
        page.locator('#DownloadsSplitDialog .modal-footer [data-dismiss]').click()
        page.locator('#DownloadsSplitDialog').wait_for(state='hidden')
        page.locator('#DownloadsEdit_Close').click()
        page.locator('#DownloadsEditDialog').wait_for(state='hidden')


@pytest.mark.parametrize('priority', [-100, -50, 50])
def test_mark_in_the_priority_menu(two_downloads, nzbget, priority):
    page = two_downloads
    nzbget.call('editqueue', 'GroupSetPriority', str(priority), [nzbget.call('listgroups')[0]['NZBID']])
    page.wait_for_timeout(1500)
    page.locator('#DownloadsTable tbody tr', has_text='First').locator('td:nth-child(2) > div').click()
    marked = page.evaluate('''() => [...document.querySelectorAll('#PriorityMenu li[data]')]
        .filter(item => getComputedStyle(item.querySelector('i')).visibility === 'visible').map(item => +item.getAttribute('data'))''')
    assert marked == [priority]


@pytest.mark.parametrize('interval', ['1', '0'])
def test_server_statistics_stop_with_the_dialog(nzbget, open_window, interval):
    """They were still loaded after the dialog was closed. Without automatic refresh there was one request after the other."""
    nzbget.add('Loading', [('a.mkv', 3, 'ok'), ('b.mkv', 300, 'slow')])
    nzbget.wait_for(lambda: nzbget.call('listgroups')[0]['ServerStats'], 'Nothing is loaded')
    page = open_window(nzbget, SlideAnimation='false', RefreshInterval=interval)
    requests = []
    edit(page, 'Loading')
    page.wait_for_timeout(1500)  # the last refresh of the list is over
    page.on('request', lambda request: 'listgroups' in request.url and requests.append(request.url))
    page.locator('#DownloadsEdit_ServStats').click()
    page.locator('#DownloadsEdit_ServStatsTable tbody tr').wait_for()
    page.wait_for_timeout(2500)
    assert (1 <= len(requests) <= 3) if interval == '1' else not requests

    page.evaluate("Refresher.resume = () => {}")  # so that only the dialog can ask
    close(page)
    page.wait_for_timeout(300)
    requests.clear()
    page.wait_for_timeout(2500)
    assert not requests


def test_file_actions_before_the_files_are_loaded(two_downloads):
    page = two_downloads
    page.route('**/listfiles*', lambda route: None)  # never answered
    edit(page, 'First')
    page.locator('#DownloadsEdit_File').click()
    page.evaluate("DownloadsEditDialog.editActionClick('pause')")
    close(page)


def test_edit_several(two_downloads, nzbget):
    page = two_downloads
    for name in ('First', 'Second'):
        page.locator('#DownloadsTable tbody tr', has_text=name).locator('.check').click()
    page.evaluate('Downloads.editClick()')
    page.locator('#DownloadsMulti_Priority').select_option('50')
    page.locator('#DownloadsMulti_Save').click()
    page.locator('#DownloadsMultiDialog').wait_for(state='hidden')
    assert [group['MaxPriority'] for group in nzbget.call('listgroups')] == [50, 50]


def test_edit_several_with_different_values(two_downloads, nzbget, screenshot):
    """In German too. What is different and was not changed stays as it is."""
    page = two_downloads
    first, second = [group['NZBID'] for group in nzbget.call('listgroups')]
    nzbget.call('editqueue', 'GroupSetPriority', '100', [first])
    nzbget.call('editqueue', 'GroupSetCategory', 'Movies', [second])
    page.evaluate("I18n.setLanguage('de')")
    page.wait_for_function("() => I18n.translate('label_total') === 'Gesamt'")
    page.evaluate('Refresher.update()')
    page.wait_for_function("() => Downloads.groups.map(group => group.MaxPriority).sort().join() === '0,100'")
    for name in ('First', 'Second'):
        page.locator('#DownloadsTable tbody tr', has_text=name).locator('.check').click()
    page.evaluate('Downloads.editClick()')
    chosen = "() => ['Priority', 'Category'].map(name => $('#DownloadsMulti_' + name + ' option:selected').text())"
    assert page.evaluate(chosen) == ['<verschiedene Werte>'] * 2
    text = page.locator('#DownloadsMulti_Statistics').inner_text()
    assert 'Geschätzte Zeit' in text and 'Total' not in text and 'Files' not in text
    screenshot(page, 'edit-several')
    page.locator('#DownloadsMulti_Priority').select_option('50')
    page.locator('#DownloadsMulti_Save').click()
    page.locator('#DownloadsMultiDialog').wait_for(state='hidden')
    assert [(group['MaxPriority'], group['Category']) for group in nzbget.call('listgroups')] == [(50, ''), (50, 'Movies')]


def test_log(two_downloads):
    page = two_downloads
    for name in ('First', 'Second'):
        edit(page, name)
        page.locator('#DownloadsEdit_Log').click()
        page.locator('#DownloadsEdit_LogTable tbody tr', has_text=name).first.wait_for()
        close(page)
