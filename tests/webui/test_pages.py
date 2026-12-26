"""All pages, sections and dialogs open without an error, in all themes and on phones."""

import pytest

from conftest import DESKTOP, PHONE

PAGES = ['Downloads', 'History', 'Statistics', 'Messages', 'Config']
LOOKS = [
    ('light', 'classic', 'classic', DESKTOP), ('dark', 'classic', 'flat', DESKTOP), ('black', 'modern', 'flat', DESKTOP),
    ('light', 'modern', 'flat', DESKTOP), ('light', 'classic', 'classic', PHONE), ('black', 'modern', 'flat', PHONE),
]


def fill(nzbget):
    nzbget.add('Loaded', [('movie.mkv', 20, 'ok')])
    nzbget.add('Damaged', [('movie.mkv', 20, 'ok'), ('damaged.mkv', 10, 'missing')])
    nzbget.wait_for(lambda: len(nzbget.call('history')) == 2, 'The downloads do not finish')
    nzbget.add('Waiting', [('movie.mkv', 300, 'ok'), ('extras.mkv', 40, 'ok')], paused=True)
    nzbget.add('Loading', [('movie.mkv', 400, 'slow')])


@pytest.mark.parametrize('theme, look, icons, size', LOOKS, ids=lambda value: value if isinstance(value, str) else value[0])
def test_pages(nzbget, open_window, screenshot, theme, look, icons, size):
    fill(nzbget)
    page = open_window(nzbget, size, Theme=theme, Look=look, Icons=icons, FilesOpen='all')
    for name in PAGES:
        page.locator(f'#{name}TabLink').click()
        page.locator(f'#{name}Tab').wait_for()
        page.wait_for_timeout(700)  # the page is faded in
        # Nothing may be wider than the window, otherwise phones show everything smaller.
        assert page.evaluate('document.scrollingElement.scrollWidth - innerWidth') <= 0, name
        screenshot(page, f'{name}-{theme}-{look}-{icons}-{size[0]}')


def test_all_sections_of_the_settings(nzbget, open_window):
    page = open_window(nzbget)
    page.locator('#ConfigTabLink').click()
    sections = page.locator('#ConfigNav a:visible')
    sections.first.wait_for()
    assert sections.count() > 15
    for index in range(sections.count()):
        section = sections.nth(index)
        section.click()
        page.wait_for_timeout(150)
        assert len(page.locator('#ConfigTab').inner_text()) > 200, section.inner_text()


def test_links_that_open_a_dialog(nzbget, open_window):
    page = open_window(nzbget)
    targets = page.evaluate("$('a[data-toggle=modal]').map(function() { return $(this).attr('href') }).get()")
    targets = {target for target in targets if target != '#'}  # is set when the question is shown
    assert len(targets) > 3
    for target in targets:
        page.evaluate("target => $('a[data-toggle=modal][href=\"' + target + '\"]').first().click()", target)
        page.locator(target).wait_for()
        page.locator(f'{target} .close').first.click()
        page.locator(target).wait_for(state='hidden')
    page.wait_for_function("$('.modal-backdrop').length === 0")


# Points of a menu where something else is on top of it, or that are outside of the window
COVERED = '''menu => {
    const box = menu.getBoundingClientRect(), wrong = new Set();
    for (let x = box.left + 6; x < box.right - 4; x += 12)
        for (let y = box.top + 6; y < box.bottom - 4; y += 8) {
            const element = document.elementFromPoint(x, y);
            if (!element) wrong.add('outside of the window');
            else if (!menu.contains(element)) wrong.add(element.tagName + '#' + element.id + '.' + element.className);
        }
    return [...wrong];
}'''


@pytest.mark.parametrize('size', [DESKTOP, (660, 720), PHONE], ids=['desktop', 'narrow', 'phone'])
def test_all_menus_open(nzbget, open_window, size):
    # The lists are empty, so the line with the pages is high up and close to the menus of the top bar.
    page = open_window(nzbget, size)
    for tab in ('Downloads', 'History'):
        page.locator(f'#{tab}TabLink').click()
        page.wait_for_timeout(700)
        buttons = page.locator('[data-toggle=dropdown]:visible')
        assert buttons.count() > 0
        for index in range(buttons.count()):
            buttons.nth(index).click()
            page.wait_for_function("$('.open').length === 1")
            menu = page.locator('.open > .dropdown-menu:visible')
            menu.wait_for()
            assert menu.evaluate(COVERED) == [], f'{tab}: {menu.inner_text()[:60]}'
            page.evaluate("$('body').click()")
            page.wait_for_function("$('.open').length === 0")


def test_languages(nzbget, open_window):
    page = open_window(nzbget)
    codes = page.evaluate("$('#LanguageSelect option').map(function() { return this.value }).get()")
    assert sorted(codes) == ['de', 'en']
    for code in codes:
        page.evaluate("code => $('#LanguageSelect').val(code).trigger('change')", code)
        page.wait_for_function('code => I18n.getLocale() === code', arg=code)
        page.wait_for_function("$('#DownloadsTabLink').text().trim().length > 2")
    page.evaluate("$('#LanguageSelect').val('de').trigger('change')")
    page.wait_for_function("$('#HistoryTabLink').text().indexOf('Verlauf') >= 0 || $('#HistoryTabLink').text().indexOf('Historie') >= 0")


def test_shortcuts_only_for_the_visible_page(nzbget, open_window):
    """"W" and "E" show only warnings or errors on the page "Messages", but not if they are pressed on another page."""
    page = open_window(nzbget)
    chosen = "() => $('#MessagesTab_Toolbar .btn-group.phone-hide .btn-active .badge').attr('id')"
    page.keyboard.press('w')
    page.keyboard.press('Shift+H')
    page.locator('#HistoryTab.active').wait_for()
    page.keyboard.press('e')
    page.keyboard.press('Shift+M')
    page.locator('#MessagesTab.active').wait_for()
    assert page.evaluate(chosen) == 'Messages_Badge_ALL'
    page.keyboard.press('w')
    page.wait_for_function("() => (" + chosen + ")() === 'Messages_Badge_WARNING'")
