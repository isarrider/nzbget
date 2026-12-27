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
