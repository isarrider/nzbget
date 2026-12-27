"""Search boxes, messages after a restart of NZBGet, answers that have not changed."""

import subprocess

import pytest

ADDRESS = 'https://example.org/a?b=1&c=2'


def shown(page, table='Messages'):
    return page.evaluate(f"[...document.querySelectorAll('#{table}Table tbody tr')].map(row => row.innerText)")


@pytest.fixture
def messages(nzbget, open_window):
    nzbget.call('writelog', 'INFO', f'Look at {ADDRESS} at 12:30')
    nzbget.call('writelog', 'INFO', 'Something else')
    page = open_window(nzbget)
    page.locator('#MessagesTabLink').click()
    page.locator('#MessagesTable', has_text='Something else').wait_for()
    return page


@pytest.mark.parametrize('search', ['12:30', 'https://example', '"at 12:30"', 'text:look', 'TEXT:look', 'kind:info look'])
def test_search_with_colon(messages, search):
    """A colon is for the search in one field, but it can also be a part of the text."""
    box = messages.locator('#MessagesTable_filter')
    box.fill(search)
    box.press('Enter')
    assert shown(messages) and all('Look at' in row for row in shown(messages))


def test_keys_of_the_search_box(messages):
    box = messages.locator('#MessagesTable_filter')
    focused = "document.activeElement === document.querySelector('#MessagesTable_filter')"
    box.fill('Something else')
    box.press('Enter')  # at once, not after half a second
    assert all('Something else' in row for row in shown(messages)) and not messages.evaluate(focused)
    box.focus()
    box.press('Escape')
    assert not messages.evaluate(focused)


def test_address_is_a_link(messages):
    links = messages.locator('#MessagesTable a', has_text='example.org')
    assert links.first.get_attribute('href') == ADDRESS


def test_messages_after_restart(start_nzbget, open_window, request):
    """The numbers of the messages begin again with 1."""
    nzbget = start_nzbget('restart', 'DupeCheck=no')
    for number in range(50):
        nzbget.call('writelog', 'INFO', f'Before {number}')
    page = open_window(nzbget)
    page.locator('#HistoryTabLink').click()
    assert not page.locator('#HistoryTab_Toolbar [onclick*=DUPE]').first.is_visible()  # needs the option DupeCheck
    page.locator('#MessagesTabLink').click()
    page.locator('#MessagesTable', has_text='Before 49').wait_for()

    nzbget.wait_for(lambda: nzbget.call('status')['UpTimeSec'] > 3, 'The time stands still')  # to see the difference
    page.restarting = True
    nzbget.process.kill()
    nzbget.process.wait()
    nzbget.process = subprocess.Popen([request.config.getoption('--nzbget'), '-c', nzbget.config, '-s'],
                                      stdout=nzbget.log, stderr=subprocess.STDOUT)
    nzbget.wait_for(lambda: nzbget.call('version'), 'It does not start again')
    nzbget.call('writelog', 'INFO', 'After the restart')
    page.locator('#MessagesTable', has_text='After the restart').wait_for(timeout=15000)
    assert not any('Before' in row for row in shown(page))


@pytest.mark.parametrize('table, method', [('Downloads', 'listgroups'), ('History', 'history')])
def test_ignored_answer_comes_again(nzbget, open_window, table, method):
    """While the page is paused (drag and drop) an answer is not used. The same answer has to be used later."""
    page = open_window(nzbget)
    page.locator(f'#{table}TabLink').click()
    page.wait_for_timeout(1500)
    page.evaluate(f'''() => {{
        const call = RPC.call;
        RPC.call = function(method, params, done, ...rest) {{
            call.call(RPC, method, params, method !== '{method}' ? done : function(...answer) {{
                if (answer[0] && answer[0].length > 0 && !window.wasPaused) {{
                    window.wasPaused = true;
                    Refresher.pause();
                    setTimeout(() => Refresher.resume(true), 100);
                }}
                return done(...answer);
            }}, ...rest);
        }};
    }}''')
    nzbget.add('Something', [('a.mkv', 3, 'ok')], paused=table == 'Downloads')
    page.wait_for_function('window.wasPaused')
    page.locator(f'#{table}Table', has_text='Something').wait_for(timeout=10000)


def test_dialog_without_help(messages):
    messages.evaluate('Messages.clearClick()')
    messages.locator('#ConfirmDialog_OK').wait_for()
    assert not messages.locator('#ConfirmDialog_Help').is_visible()
