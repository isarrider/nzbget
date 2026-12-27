"""Settings page: what is in the configuration file after saving."""

import pytest

HOSTS = ['one', 'two', 'three', 'four']
SERVERS = [f'Server{number}.{option}' for number, host in enumerate(HOSTS, 1)
           for option in ('Active=no', 'Name=', f'Host={host}.example.org', f'Connections={number}')]


def open_settings(page, section):
    page.locator('#ConfigTabLink').click()
    page.locator('#ConfigContent').wait_for()
    page.locator(f'#ConfigNav a[href="#{section}"]').click()


def button(page, number, action):
    """A button of the news server with this number, as they are at the moment."""
    text = {'delete': 'btn_delete', 'up': 'btn_move_up', 'down': 'btn_move_down'}[action]
    page.locator(f'.config-button[data-multiid="{number}"]:visible', has=page.locator(f'[data-i18n={text}]')).click()
    if action == 'delete':
        page.locator('#ConfirmDialog_OK').click()
        page.locator('#ConfirmDialog').wait_for(state='hidden')
    page.wait_for_timeout(700)  # until it is at its place


def save(page, nzbget):
    page.evaluate('Config.saveChanges()')
    page.locator('#ConfigSaved').wait_for()
    return {option['Name']: option['Value'] for option in nzbget.call('loadconfig')}


@pytest.mark.parametrize('actions, expected', [
    ([(1, 'down'), (3, 'delete')], [2, 1, 4]),
    ([(4, 'up'), (3, 'up'), (1, 'delete')], [4, 2, 3]),
    ([(2, 'delete'), (3, 'up'), (1, 'down'), (3, 'delete')], [4, 1]),
    ([(1, 'down'), (2, 'down')], [2, 3, 1, 4]),
])
def test_move_and_delete_servers(start_nzbget, open_window, actions, expected):
    """After moving and then deleting, two servers had the same number, and one was not saved."""
    nzbget = start_nzbget(f'move-{"-".join(map(str, expected))}', *SERVERS)
    page = open_window(nzbget)
    open_settings(page, 'NEWS-SERVERS')
    for number, action in actions:
        button(page, number, action)
    titles = page.locator('.config-settitle:visible').all_inner_texts()
    assert [title.upper() for title in titles] == [f'SERVER{number}' for number in range(1, len(expected) + 1)]

    config = save(page, nzbget)
    servers = [(config[f'Server{number}.Host'], config[f'Server{number}.Connections']) for number in range(1, len(expected) + 1)]
    assert servers == [(f'{HOSTS[number - 1]}.example.org', str(number)) for number in expected]
    assert f'Server{len(expected) + 1}.Host' not in config
