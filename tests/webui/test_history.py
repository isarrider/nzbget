"""Without a browser: which files are deleted together with an entry of the history.

Without "InterDir" all downloads with the same name use the same folder.
"""

import base64
import glob
import os

import pytest

from nzbget import make_nzb


@pytest.fixture(scope='module')
def one_folder(start_nzbget):
    return start_nzbget('one-folder', 'InterDir=')


def load(nzbget, name, file, kind, mode='SCORE'):
    """Returns the entry of the history."""
    nzb = base64.b64encode(make_nzb([(file, 3, kind)]).encode()).decode()
    number = nzbget.call('append', name + '.nzb', nzb, '', 0, False, False, '', 0, mode, [])
    nzbget.wait_for(lambda: number in [entry['NZBID'] for entry in nzbget.call('history')], f'{file} is not finished')
    return next(entry for entry in nzbget.call('history') if entry['NZBID'] == number)


@pytest.mark.parametrize('command', ['HistoryDelete', 'HistoryFinalDelete', 'HistoryRedownload'])
@pytest.mark.parametrize('same, status', [(True, 'DELETED/COPY'), (False, 'DELETED/DUPE')])
def test_duplicate(one_folder, same, status, command):
    """A skipped duplicate has the folder of the good download, but no files in it."""
    one_folder.clear()
    name = f'{command}_{same}'  # other names each time, because the program still knows the deleted ones
    good = load(one_folder, name, name + '.mkv', 'ok')
    good_file = os.path.join(good['DestDir'], name + '.mkv')
    assert os.path.getsize(good_file) == 300000

    duplicate = load(one_folder, name, name + ('.mkv' if same else '_other.mkv'), 'ok')
    assert duplicate['Status'] == status and duplicate['DestDir'] == good['DestDir']
    one_folder.call('editqueue', command, '', [duplicate['NZBID']])
    one_folder.wait_for(lambda: not one_folder.call('listgroups'), 'Not finished')
    assert os.path.getsize(good_file) == 300000


def test_stopped(one_folder, news):
    """The files of a stopped download are deleted, but not if the folder also belongs to a download in the queue."""
    news.released.clear()  # so that the second file does not come
    one_folder.clear()

    def add(*files):
        nzb = base64.b64encode(make_nzb(files).encode()).decode()
        return one_folder.call('append', 'stopped.nzb', nzb, '', 0, False, False, '', 0, 'FORCE', [])

    for other_in_queue in (True, False):
        number = add((f'first_{other_in_queue}.mkv', 3, 'ok'), (f'second_{other_in_queue}.mkv', 3, 'late'))
        file = os.path.join(one_folder.call('listgroups')[0]['DestDir'], f'first_{other_in_queue}.mkv')
        one_folder.wait_for(lambda: os.path.exists(file), 'The first file is not finished')
        one_folder.call('editqueue', 'GroupParkDelete', '', [number])
        one_folder.wait_for(lambda: one_folder.call('history'), 'Not stopped')
        assert one_folder.call('history')[0]['Status'] == 'DELETED/MANUAL' and os.path.exists(file)
        waiting = add(('waiting.mkv', 3, 'late')) if other_in_queue else None
        one_folder.call('editqueue', 'HistoryFinalDelete', '', [number])
        assert os.path.exists(file) == other_in_queue
        if waiting:
            one_folder.call('editqueue', 'GroupFinalDelete', '', [waiting])
            one_folder.wait_for(lambda: not one_folder.call('listgroups'), 'Not deleted')


@pytest.mark.parametrize('gone', [0, 1, 2])
def test_backup_without_its_nzb_file(start_nzbget, gone):
    """If the best one of the other downloads can not be loaded, it is the turn of the next one."""
    nzbget = start_nzbget(f'backups-{gone}')
    def add(name, score):
        content = base64.b64encode(make_nzb([(f'{name}.bin', 2, 'ok')]).encode()).decode()
        return nzbget.call('append', f'{name}.nzb', content, '', 0, False, False, 'same', score, 'SCORE', [])
    first = add('First', 100)
    nzbget.wait_for(lambda: nzbget.call('history'), 'Not finished')
    for name, score in (('Best', 90), ('Middle', 80), ('Last', 70)):
        add(name, score)
    nzbget.wait_for(lambda: len(nzbget.call('history')) == 4, 'No duplicates')
    folder = next(option['Value'] for option in nzbget.call('config') if option['Name'] == 'NzbDir')
    for name in ('Best', 'Middle')[:gone]:
        for file in glob.glob(f'{folder}/{name}*'):
            os.remove(file)
    nzbget.call('editqueue', 'HistoryMarkBad', '', [first])
    expected = ('Best', 'Middle', 'Last')[gone]
    status = lambda: {entry['Name']: entry['Status'] for entry in nzbget.call('history')}
    nzbget.wait_for(lambda: status().get(expected, '').startswith('SUCCESS'), f'{expected} is not loaded')
    assert sum(value.startswith('SUCCESS') for value in status().values()) == 1
