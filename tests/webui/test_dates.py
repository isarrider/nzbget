"""Days and time zones."""

import pytest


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
