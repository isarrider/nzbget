"""Menus of the lists. If the entry and others are selected, the action is for all of them, and the question has to say so."""

import pytest

CATEGORY = 'With "quotes"'


@pytest.fixture(scope='module')
def with_menus(start_nzbget):
    return start_nzbget('menus', 'UrlInterval=0', f'Category1.Name={CATEGORY}')


def select(page, table, *names):
    for name in names:
        row = page.locator(f'#{table}Table tbody tr', has_text=name)
        row.locator('.check').click()
        page.locator(f'#{table}Table tbody tr.checked', has_text=name).wait_for()


def question(page):
    page.locator('#ConfirmDialog_OK').wait_for()
    return page.locator('#ConfirmDialog_Text').inner_text()


def test_delete_in_the_history(with_menus, open_window):
    """The menu of an address, but a download is selected too: it must not lose the choice to keep it as a hidden record."""
    with_menus.clear()
    number = with_menus.add('Film', [('a.mkv', 3, 'ok')])
    with_menus.call('append', 'Address', 'http://127.0.0.1:1/address.nzb', '', 0, False, False, '', 0, 'FORCE', [])
    with_menus.wait_for(lambda: len(with_menus.call('history')) == 2, 'Not finished')
    page = open_window(with_menus)
    page.locator('#HistoryTabLink').click()
    select(page, 'History', 'Film', 'Address')
    page.locator('#HistoryTable tbody tr', has_text='Address').locator('td:nth-child(2) > div').click()
    page.locator('#HistoryActions_Delete').click()
    assert '2 selected history records' in question(page)
    assert page.locator('#ConfirmDialog #HistoryDeleteConfirmDialog_Hide').is_checked()
    page.locator('#ConfirmDialog_OK').click()
    with_menus.wait_for(lambda: not with_menus.call('history'), 'Not deleted')
    assert [(entry['ID'], entry['Kind']) for entry in with_menus.call('history', True)] == [(number, 'DUP')]


def test_one_entry_of_the_history(with_menus, open_window):
    with_menus.clear()
    with_menus.add('Film', [('a.mkv', 3, 'ok')])
    with_menus.wait_for(lambda: with_menus.call('history'), 'Not finished')
    page = open_window(with_menus)
    page.locator('#HistoryTabLink').click()
    page.locator('#HistoryTable tbody tr', has_text='Film').locator('td:nth-child(2) > div').click()
    page.locator('#HistoryActions_MarkGood').click()
    assert 'selected history record as good' in question(page)
    page.locator('#ConfirmDialog_OK').click()
    with_menus.wait_for(lambda: with_menus.call('history')[0]['Status'] == 'SUCCESS/GOOD', 'Not marked')


def test_delete_downloads(with_menus, open_window):
    with_menus.clear()
    for name in ('First', 'Second', 'Third'):
        with_menus.add(name, [('a.mkv', 3, 'ok')], paused=True)
    page = open_window(with_menus)
    select(page, 'Downloads', 'First', 'Third')
    for name, text in (('Second', 'selected download?'), ('First', '2 selected downloads?')):
        page.locator('#DownloadsTable tbody tr', has_text=name).locator('td:nth-child(3) > div').click()
        page.locator('#DownloadsActions_Delete').click()
        assert text in question(page)
        page.locator('#ConfirmDialog_OK').click()
        page.locator('#ConfirmDialog').wait_for(state='hidden')
    with_menus.wait_for(lambda: not with_menus.call('listgroups'), 'Not deleted')


@pytest.mark.parametrize('table', ['Downloads', 'History'])
def test_category_with_quotes(with_menus, open_window, table):
    with_menus.clear()
    number = with_menus.add('Film', [('a.mkv', 3, 'ok')], paused=table == 'Downloads')
    if table == 'History':
        with_menus.wait_for(lambda: with_menus.call('history'), 'Not finished')
    with_menus.call('editqueue', 'GroupSetCategory' if table == 'Downloads' else 'HistorySetCategory', CATEGORY, [number])
    page = open_window(with_menus)
    page.locator(f'#{table}TabLink').click()
    page.locator(f'#{table}Table tbody tr', has_text='Film').locator('td:nth-child(5) > div').click()
    marked = page.locator(f'#{table}CategoryMenu li', has=page.locator('use[href*=done]'))
    assert [text.strip() for text in marked.all_inner_texts()] == [CATEGORY]
