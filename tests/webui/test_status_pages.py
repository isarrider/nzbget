"""Pages about the state of the program."""

import datetime

import pytest


@pytest.mark.parametrize('text, hours, minutes', [
    ('=12am', 0, 0), ('=12:30am', 0, 30), ('=1am', 1, 0), ('=12pm', 12, 0), ('=3pm', 15, 0), ('=23:59', 23, 59), ('=7', 7, 0)])
def test_pause_until(nzbget, open_window, text, hours, minutes):
    page = open_window(nzbget)
    # Playwright does not show the text of a request in WebKit.
    page.evaluate("""() => {
        const call = RPC.call;
        window.sent = [];
        RPC.call = function(method, params) { method === 'scheduleresume' && sent.push(params[0]); return call.apply(this, arguments); };
    }""")
    page.evaluate('Status.scheduledPauseDialogClick()')
    page.locator('#PauseForInput').fill(text)
    now = datetime.datetime.now()
    page.evaluate('Status.pauseForClick()')
    page.wait_for_function("$('#ScheduledPauseDialog').is(':hidden')")
    nzbget.wait_for(lambda: nzbget.call('status')['ResumeTime'], 'Not paused')
    seconds, = page.evaluate('window.sent')
    assert isinstance(seconds, int)
    end = now + datetime.timedelta(seconds=seconds + 1)
    assert (end.hour, end.minute) == (hours, minutes)


def test_server_without_host(start_nzbget, open_window, news):
    """It is not complete, but it is in the lists. The page stopped with an error, and the servers after it were not shown."""
    nzbget = start_nzbget('no-host', 'Server2.Name=Not complete', 'Server3.Name=Third', 'Server3.Host=127.0.0.1', f'Server3.Port={news.port}',
                          'Server3.Connections=1')
    page = open_window(nzbget)
    page.locator('#ConfigTabLink').click()
    page.locator('#ConfigNav a[href="#Config-SystemInfo"]').click()
    page.locator('#SysInfo_NewsServersTable tr').nth(2).wait_for()
    page.locator('#StatisticsTabLink').click()
    page.locator('.server-details__name', has_text='Third').wait_for()
    assert not page.locator('#ErrorAlert').is_visible()


def test_settings_before_the_health_check(nzbget, open_window):
    """The answer of the health check can take a while, for example if a disk has to start first."""
    page = open_window(nzbget, wait=False)
    page.route('**/jsonrpc', lambda route: None if '"systemhealth"' in (route.request.post_data or '') else route.continue_())
    page.reload()
    page.wait_for_function("window.$ && $('#DownloadsTab').is(':visible') && !$('#FirstUpdateInfo').is(':visible')")
    page.locator('#ConfigTabLink').click()
    page.locator('#ConfigNav a[href="#PATHS"]').click()
    page.locator('#S_MainDir').wait_for()
