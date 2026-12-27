"""Settings page: what is in the configuration file after saving."""

import json

import pytest

from nzbget import fixed_answer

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
    page.wait_for_function("$(':animated').length === 0")  # a deleted one is visible until it is folded in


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


def test_statistics_of_a_server_without_name(start_nzbget, open_window):
    nzbget = start_nzbget('no-names', *SERVERS)
    page = open_window(nzbget)
    open_settings(page, 'NEWS-SERVERS')
    page.evaluate('Statistics.showVolumes = number => window.shownServer = number')
    page.locator('.config-button[data-multiid="3"]:visible', has=page.locator('[data-i18n=btn_volume_statistics]')).click()
    assert page.evaluate('window.shownServer') == 3


def test_language_keeps_changes(nzbget, open_window):
    """The page is built again with the texts of the other language."""
    page = open_window(nzbget)
    open_settings(page, 'PATHS')
    page.locator('#S_NzbDir').fill('/changed')
    page.evaluate("Config.setOptionValue(Config.findOptionByName('AppendCategoryDir'), 'no')")
    page.evaluate("I18n.setLanguage('de')")
    page.locator('#ConfigNav a[href="#PATHS"]', has_text='Pfade').wait_for()
    assert page.locator('#S_NzbDir').input_value() == '/changed'
    assert page.evaluate("Config.getOptionValue(Config.findOptionByName('AppendCategoryDir'))") == 'no'
    assert page.evaluate("Config.canLeaveTab($('#DownloadsTabLink')[0])") is False


LINE = '#' * 78 + '\n'
SCRIPT = (f'#!/usr/bin/env python3\n{LINE}### NZBGET POST-PROCESSING SCRIPT ###\n\n# Does something.\n#\n# More text.\n\n{LINE}'
          f'### OPTIONS ###\n\n# A value.\n#Value=1\n\n### NZBGET POST-PROCESSING SCRIPT ###\n{LINE}')
MANIFEST = {
    'main': 'main.py', 'name': 'Other', 'homepage': '', 'kind': 'POST-PROCESSING', 'displayName': 'Other', 'version': '1.0',
    'author': '', 'license': '', 'about': 'Does something else.', 'queueEvents': '', 'requirements': [], 'description': ['Text.'],
    'options': [{'section': 'Special settings', 'name': 'Value', 'displayName': 'Value', 'value': '1', 'description': ['A value.'], 'select': []}],
    'commands': [], 'taskTime': '',
}


@pytest.fixture
def with_scripts(start_nzbget, open_window, tmp_path):
    folder = tmp_path / 'scripts'
    (folder / 'Other').mkdir(parents=True)
    (folder / 'Other' / 'manifest.json').write_text(json.dumps(MANIFEST))
    for name in ('My Script (1).py', 'Third.py', 'Other/main.py'):
        (folder / name).write_text(SCRIPT)
        (folder / name).chmod(0o755)
    nzbget = start_nzbget(f'scripts-{tmp_path.name}', f'ScriptDir={folder}', 'Extensions=My Script (1), Other',
                          'ScriptOrder=My Script (1), Other, Third')
    page = open_window(nzbget)
    # Without the list from the internet
    fixed_answer(page, 'readurl', '[]')
    return page, nzbget


def test_extensions_with_other_names(with_scripts):
    """Names with blanks, and settings that are not in the section "OPTIONS"."""
    page, nzbget = with_scripts
    value = lambda name: page.evaluate(f"Config.getOptionValue(Config.findOptionByName('{name}'))")

    def row(name):
        open_settings(page, 'extension-manager')
        return page.locator('#ExtensionManagerTBody tr', has_text=name)

    row('Third').wait_for()  # the list is loaded when the page is opened
    active = {name: row(name).locator('.green-circle').count() for name in ('My Script', 'Other', 'Third')}
    assert active == {'My Script': 1, 'Other': 1, 'Third': 0}
    row('Third').locator('[id^=MvUpBtn]').click()
    assert value('ScriptOrder') == 'My Script (1), Third, Other'
    row('Other').locator('[id^=ActivateBtn]').click()
    assert value('Extensions') == 'My Script (1)'
    for name in ('My Script', 'Other'):
        row(name).locator('[id^=ConfigureBtn]').click()
        page.locator('.option-name:visible', has_text='Value').wait_for()
    row('My Script').locator('[id^=DeleteBtn]').click()
    page.locator('#DeleteExtensionItem').click()
    nzbget.wait_for(lambda: len(nzbget.call('loadextensions', True)) == 2, 'Not deleted')


def test_order_with_extensions_that_are_not_installed(with_scripts):
    """Moving goes from one row to the next one that is shown. The others keep their place."""
    page, _ = with_scripts
    open_settings(page, 'extension-manager')
    row = page.locator('#ExtensionManagerTBody tr', has_text='Third')
    row.wait_for()
    order = "Config.getOptionValue(Config.findOptionByName('ScriptOrder'))"
    page.evaluate("Config.setOptionValue(Config.findOptionByName('ScriptOrder'), 'Gone, My Script (1), Away, Other, Third')")
    for button, expected in (('Up', 'Gone, My Script (1), Away, Third, Other'), ('Up', 'Gone, Third, My Script (1), Away, Other'),
                             ('Down', 'Gone, My Script (1), Third, Away, Other'), ('Bottom', 'Gone, My Script (1), Away, Other, Third'),
                             ('Top', 'Gone, Third, My Script (1), Away, Other')):
        row.locator(f'[id^=Mv{button}Btn]').click()
        assert page.evaluate(order) == expected


def test_restore(with_scripts, tmp_path):
    """From a backup without the command of the second task. The third one must not lose it, and extensions have settings too."""
    page, nzbget = with_scripts
    backup = tmp_path / 'backup.conf'
    backup.write_text('MainDir=/x\nTask1.Time=1:00\nTask1.Command=PauseDownload\nTask1.WeekDays=1\nTask2.Time=2:00\nTask2.Command=PauseScan\n'
                      'Task3.Time=3:00\nTask3.Command=UnpauseDownload\nTask3.WeekDays=3\nOther:Value=restored\n')
    open_settings(page, 'PATHS')
    page.locator('#Config_RestoreInput').set_input_files(backup)
    page.locator('#RestoreSettingsDialog').wait_for()
    for section in ('SCHEDULER', 'Other_SPECIAL_SETTINGS'):
        page.locator('#RestoreSettingsDialog_SectionTable tr', has=page.locator(f'[data-section="{section}"]')).locator('.check').click()
    page.locator('#RestoreSettingsDialog_Restore').click()
    page.locator('#SettingsRestoredDialog').wait_for()
    page.wait_for_timeout(500)
    config = save(page, nzbget)
    assert [config.get(f'Task{number}.WeekDays') for number in (1, 2, 3)] == ['1', '1-7', '3']
    assert config['Other:Value'] == 'restored'
    assert config['MainDir'] != '/x'  # was not selected
