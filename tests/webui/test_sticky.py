"""The buttons above a list and the header of its table stay visible while scrolling."""

import pytest

from conftest import DESKTOP, PHONE


def scroll(page, tab, position):
    page.evaluate('''([tab, position]) => { let element = document.querySelector(tab);
        if (!(element.scrollHeight > element.clientHeight + 2 && getComputedStyle(element).overflowY !== 'visible'))
            element = document.scrollingElement;
        element.scrollTop = position }''', [tab, position])
    page.wait_for_timeout(300)


@pytest.fixture
def long_list(nzbget):
    for number in range(60):
        nzbget.add(f'Waiting {number:02}', [('movie.mkv', 5, 'ok')], paused=True)
    return nzbget


# The buttons need two lines in the narrow window.
@pytest.mark.parametrize('look', ['classic', 'modern'])
@pytest.mark.parametrize('theme', ['light', 'black'])
@pytest.mark.parametrize('size', [DESKTOP, (620, 700)], ids=['desktop', 'narrow'])
def test_buttons_and_header_stay(long_list, open_window, screenshot, size, theme, look):
    page = open_window(long_list, size, Theme=theme, Look=look, DownloadsRecordsPerPage='100')
    toolbar, header = page.locator('#DownloadsToolbar'), page.locator('#DownloadsTable thead')
    top = toolbar.bounding_box()['y']
    scroll(page, '#DownloadsTab', 600)
    screenshot(page, f'Sticky-{theme}-{look}-{size[0]}')
    box = toolbar.bounding_box()
    # In a narrow window the whole page is scrolled, then the buttons are at the top of the window.
    assert box['y'] in (pytest.approx(top, abs=1), 0), 'The buttons are gone'
    assert page.locator('#DownloadsToolbar .btn').first.bounding_box()['y'] - box['y'] > 5
    assert abs(header.bounding_box()['y'] - box['y'] - box['height']) < 2, 'The header is not below the buttons'
    # No row can be seen above the buttons.
    assert page.locator('#DownloadsTab').evaluate("tab => $(tab).css('padding-top')") == '0px'
    # Nothing shines through: the points of the header belong to the header, and it has a background.
    assert header.evaluate("e => { const b = e.getBoundingClientRect(); return e.contains(document.elementFromPoint(b.x + b.width / 2, b.y + b.height / 2)) }")
    assert header.evaluate("e => getComputedStyle(e).backgroundColor") not in ('transparent', 'rgba(0, 0, 0, 0)')

    # What it is made for: select something far below and move it to the top.
    row = page.locator('#DownloadsTable tr', has_text='Waiting 25')
    row.locator('.check').click()
    page.locator('#DownloadsToolbar [onclick*="moveClick(\'top\')"]').first.click()
    long_list.wait_for(lambda: long_list.names()[0] == 'Waiting 25', 'It was not moved to the top')


def test_not_on_phones(long_list, open_window):
    page = open_window(long_list, PHONE, DownloadsRecordsPerPage='100')
    scroll(page, '#DownloadsTab', 900)
    assert page.locator('#DownloadsToolbar').bounding_box()['y'] < 0


def test_move_up_with_the_mouse(long_list, open_window):
    page = open_window(long_list, DownloadsRecordsPerPage='100')
    scroll(page, '#DownloadsTab', 500)
    box = page.locator('#DownloadsTable tr', has_text='Waiting 30').locator('.check').bounding_box()
    header = page.locator('#DownloadsTable thead').bounding_box()
    page.mouse.move(box['x'] + 5, box['y'] + 5)
    page.mouse.down()
    page.mouse.move(box['x'] + 5, box['y'] - 20, steps=3)
    page.mouse.move(box['x'] + 5, header['y'] + header['height'] / 2, steps=5)
    page.wait_for_timeout(2500)
    page.mouse.move(box['x'] + 5, header['y'] + header['height'] + 40, steps=3)
    page.mouse.up()
    long_list.wait_for(lambda: long_list.names().index('Waiting 30') < 8, 'The list was not scrolled up')
