"""Speed graph, statistics, settings and login."""

import pytest

from conftest import DESKTOP


def test_strip(nzbget, open_window):
    nzbget.add('Loading', [('movie.mkv', 200, 'ok'), ('rest.mkv', 200, 'slow')])
    page = open_window(nzbget, Volumes='speed')
    graph = page.locator('#VolumeStrip_Graph canvas')
    graph.wait_for()
    # Something is drawn: at least one point is not transparent.
    page.wait_for_function('''() => { const c = document.querySelector('#VolumeStrip_Graph canvas');
        return c && c.getContext('2d').getImageData(0, 0, c.width, c.height).data.some(value => value > 0) }''')
    page.locator('#VolumeStrip').click()
    page.locator('#VolumePanel').wait_for()
    for button in page.locator('#VolumePanel_Ranges button').all():
        button.click()
        assert page.locator('#VolumePanel_Graph rect').count() > 0


def test_quota_in_strip(start_nzbget, open_window, screenshot):
    nzbget = start_nzbget('quota', 'DailyQuota=20', 'MonthlyQuota=102400')
    nzbget.add('Small', [('movie.mkv', 20, 'ok')])
    nzbget.wait_for(lambda: nzbget.call('history'), 'The download did not finish')
    page = open_window(nzbget, Volumes='speed')
    today = page.locator('#VolumeStrip_Text span', has_text='Today')
    today.filter(has_text='of 20.0 MB').wait_for()
    assert today.get_attribute('title').endswith(' MB left')
    page.locator('#VolumeStrip_Text span', has_text='This month').filter(has_text='of 100 GB').wait_for()
    screenshot(page, 'quota')
    # more than the quota
    nzbget.add('Large', [('movie.mkv', 260, 'ok')])
    page.locator('#VolumeStrip_Text .txt-important', has_text='Today').wait_for()
    assert today.get_attribute('title') == 'Used up'


def test_statistics(nzbget, open_window):
    page = open_window(nzbget)
    page.locator('#StatisticsTabLink').click()
    page.locator('#StatisticsTab .statistics__chart svg').locator('visible=true').first.wait_for()


def test_statistics_start_with(start_nzbget, open_window, screenshot):
    """All servers together: everything downloaded so far. Each server: the speed of the last hour."""
    nzbget = start_nzbget('servers', 'Server2.Host=localhost', 'Server2.Level=1')
    page = open_window(nzbget)
    page.locator('#StatisticsTabLink').click()
    page.locator('#Server_0_1_CHART svg').wait_for()  # 0: speed, 1: data
    page.locator('#Server_1_0_CHART svg').wait_for()
    assert not page.locator('#Server_0_0_CHART').is_visible() and not page.locator('#Server_1_1_CHART').is_visible()
    active = "ids => ids.map(id => $('#' + id).hasClass('btn-active'))"
    assert page.evaluate(active, ['Server_0_1_ALL', 'Server_0_1_MONTH', 'Server_1_0_HOUR', 'Server_1_0_MIN']) == [True, False, True, False]
    screenshot(page, 'statistics')
    # and the buttons still work
    page.locator('#Server_1_0_MIN').click()
    assert page.evaluate(active, ['Server_1_0_HOUR', 'Server_1_0_MIN']) == [False, True]


def test_build_is_shown(nzbget, open_window):
    build = next(option['Value'] for option in nzbget.call('config') if option['Name'] == 'Build')
    page = open_window(nzbget)
    page.locator('#StatisticsTabLink').click()
    row = page.locator('#StatusTable_Program tr[data-key=stat_build]')
    if build:  # it is empty if the program was built without git
        assert row.locator('td').inner_text() == build
        assert row.locator('a').get_attribute('href').endswith('/commit/' + build.split(', ')[-1])
    else:
        assert not row.is_visible()


@pytest.mark.parametrize('zone, now, day', [
    ('Europe/Berlin', '2026-12-24T23:30:00Z', '2026-12-25'),         # after midnight, in UTC still the day before
    ('America/Los_Angeles', '2026-12-25T06:30:00Z', '2026-12-24'),   # in the evening, in UTC already the next day
])
def test_today_in_other_time_zones(nzbget, browser, zone, now, day):
    context = browser.new_context(timezone_id=zone, locale='en-US')
    page = context.new_page()
    page.clock.set_fixed_time(now)
    page.goto(nzbget.url)
    page.wait_for_function('window.DateTime && window.Util')
    result = page.evaluate("""() => { const d = new DateTime(), week = d.getWeekRange(); return [d.formatDateForInput(d.getCurrentDay()),
        Util.getDaySinceUnixEpoch(d.getCurrentDay()), Util.formatDay(week[0], true), week.length, d.formatDateForInput(d.getFirstMonthDate())] }""")
    assert result == [day, 20811 + int(day[-2:]) - 24, 'Dec 20, 2026', 7, '2026-12-01']
    context.close()


def test_certificates(nzbget, open_window):
    page = open_window(nzbget)
    page.locator('#CertSeal').click()
    page.locator('#CertDialog').wait_for()
    page.locator('#CertDialog', has_text='not checked').wait_for()  # CertCheck=no is the default


def test_appearance_is_kept(nzbget, open_window):
    page = open_window(nzbget, Theme='light')
    assert not page.evaluate("$('html').hasClass('black-theme')")
    page.evaluate("$('.appearance-btn[data-name=Theme][data-val=black]').click()")
    page.wait_for_function("$('html').hasClass('black-theme')")
    page.reload()
    page.wait_for_function("window.$ && $('html').hasClass('black-theme') && $('#DownloadsTab').is(':visible')")


def test_save_settings(start_nzbget, open_window):
    nzbget = start_nzbget('settings')
    page = open_window(nzbget)
    page.locator('#ConfigTabLink').click()
    page.locator('#ConfigNav a', has_text='LOGGING').or_(page.locator('#ConfigNav a', has_text='Logging')).first.click()
    field = page.locator('[id$="LogBuffer"]')
    assert field.input_value() == '1000'
    field.fill('2000')
    page.locator('#Config_Save:visible').click()
    nzbget.wait_for(lambda: 'LogBuffer=2000' in open(nzbget.config, encoding='utf-8').read(), 'The option was not saved')



def test_login(start_nzbget, open_window):
    nzbget = start_nzbget('login', 'ControlUsername=me', 'ControlPassword=secret', 'AuthorizedIP=', 'FormAuth=yes')
    page = open_window(nzbget, wait=False)
    page.locator('#LoginForm').wait_for()
    assert not page.locator('#DownloadsTab').is_visible()
    page.locator('#Login_Username').fill('me')
    page.locator('#Login_Password').fill('wrong')
    page.locator('#LoginForm button[type=submit]').click()
    page.locator('#Login_Error').wait_for()
    page.locator('#Login_Password').fill('secret')
    page.locator('#LoginForm button[type=submit]').click()
    page.locator('#DownloadsTab').wait_for()


def test_title_in_background(start_nzbget, open_window):
    nzbget = start_nzbget('title')
    nzbget.call('pausedownload')
    page = open_window(nzbget, WindowTitle='%(COUNT)% NZBGet')
    nzbget.add('First', [('movie.mkv', 20, 'ok')])
    page.wait_for_function("document.title === '(1) NZBGet'")
    # As if another tab was opened. Browsers slow down the timers then, here they do not run at all.
    page.evaluate('''() => {
        Object.defineProperty(document, 'hidden', { configurable: true, get: () => true });
        document.dispatchEvent(new Event('visibilitychange'));
        window.realTimeout = window.setTimeout;
        window.setTimeout = () => 0;
    }''')
    nzbget.add('Second', [('movie.mkv', 20, 'ok')])
    page.wait_for_function("document.title === '(2) NZBGet'", polling=200)
    # Back again: everything is loaded at once.
    page.evaluate('''() => {
        delete document.hidden;
        window.setTimeout = window.realTimeout;
        document.dispatchEvent(new Event('visibilitychange'));
    }''')
    page.locator('#DownloadsTable', has_text='Second').wait_for()
    nzbget.add('Third', [('movie.mkv', 20, 'ok')])
    page.locator('#DownloadsTable', has_text='Third').wait_for()
