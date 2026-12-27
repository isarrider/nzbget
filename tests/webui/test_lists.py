"""Lists with pages, and all records on one page (setting "Lists" in the appearance menu)."""

import pytest

from conftest import DESKTOP, PHONE

LINES = 1200


@pytest.fixture(scope='module')
def full_log(start_nzbget):
    """NZBGet with many messages. Each one has its number in it."""
    nzbget = start_nzbget('log', 'LogBuffer=5000')
    for number in range(1, LINES + 1):
        # some are longer than a line, so the rows have different heights
        nzbget.call('writelog', 'INFO', f'Line {number} ' + 'with some more words ' * (12 if number % 9 == 0 else 1))
    return nzbget


def numbers(page):
    """Numbers of the messages that can be seen, from the top to the bottom."""
    return page.evaluate('''[...document.querySelectorAll('#MessagesTable tbody tr')].filter(row => {
        const box = row.getBoundingClientRect(); return box.height > 0 && box.bottom > 100 && box.top < innerHeight - 40;
    }).map(row => /Line (\\d+)/.exec(row.innerText)).filter(found => found).map(found => +found[1])''')


def scroll(page, position):
    page.evaluate('''position => { const tab = document.querySelector('#MessagesTab');
        const scrolls = tab.scrollHeight > tab.clientHeight + 2 && getComputedStyle(tab).overflowY !== 'visible';
        (scrolls ? tab : document.scrollingElement).scrollTop = position }''', position)
    page.wait_for_timeout(400)


def test_pages_of_a_list(full_log, open_window):
    page = open_window(full_log, MessagesRecordsPerPage='20')
    page.locator('#MessagesTabLink').click()
    page.locator('#MessagesTable', has_text=f'Line {LINES} ').wait_for()
    assert page.locator('#MessagesTable tbody tr').count() == 20
    page.locator('#MessagesTable_pager a', has_text='Next').click()
    page.locator('#MessagesTable', has_text=f'Line {LINES - 20} ').wait_for()
    assert page.locator('#MessagesTable tbody tr').count() == 20


@pytest.mark.parametrize('size', [DESKTOP, PHONE], ids=['desktop', 'phone'])
def test_all_records_on_one_page(full_log, open_window, screenshot, size):
    page = open_window(full_log, size, Lists='all')
    if page.locator('.appearance-btn[data-name=Lists]').count() == 0:
        pytest.skip('This version does not have the setting')
    page.locator('#MessagesTabLink').click()
    page.locator('#MessagesTable', has_text=f'Line {LINES} ').wait_for()
    assert page.locator('#MessagesTable tbody tr').count() < 200, 'Only the visible rows may be in the page'
    assert f' / {LINES}' in page.locator('#MessagesTable_info').inner_text() or \
        page.locator('#MessagesTable_info').inner_text().startswith('All records (')

    oldest = min(full_log.call('log', 1, 0), key=lambda message: message['ID'])['Text']  # a message of the start
    for _ in range(10):  # the rows are drawn after scrolling, on a busy computer this can last longer
        scroll(page, 1e7)
        last = page.locator('#MessagesTable tbody tr:not(.table-details)').last.inner_text()
        if oldest[:40] in last:
            break
    assert oldest[:40] in last
    assert page.locator('#MessagesTable tbody tr:not(.table-details)').last.bounding_box()['y'] < size[1]
    screenshot(page, f'All-records-{size[0]}')
    for position in (15000, 14000, 13500, 5000, 5300, 0):
        scroll(page, position)
        shown = numbers(page)
        assert len(shown) > 1, f'Nothing to see at {position}'
        assert shown == list(range(shown[0], shown[-1] - 1, -1)), f'Rows are missing at {position}'
    assert LINES in shown

    full_log.call('writelog', 'INFO', 'A new message')
    page.locator('#MessagesTable', has_text='A new message').wait_for()
