"""Without a browser: starting with damaged or outdated files in QueueDir, for example after a power failure."""

import base64
import glob
import os
import shutil
import subprocess

import pytest

from nzbget import make_nzb


def kill(nzbget):
    nzbget.process.kill()
    nzbget.process.wait()


def start(nzbget):
    nzbget.process = subprocess.Popen(nzbget.process.args, stdout=nzbget.log, stderr=subprocess.STDOUT)
    nzbget.wait_for(lambda: nzbget.call('version'), 'It does not start')


def queue_dir(nzbget):
    return next(option['Value'] for option in nzbget.call('config') if option['Name'] == 'QueueDir')


def history(nzbget):
    return sorted(entry['Name'] for entry in nzbget.call('history'))


def load(nzbget, name):
    count = len(nzbget.call('history'))
    nzbget.add(name, [('a.bin', 2, 'ok')])
    nzbget.wait_for(lambda: len(nzbget.call('history')) > count, 'Not finished')


@pytest.mark.parametrize('damage', ['outdated', 'empty'])
def test_progress(start_nzbget, tmp_path, damage):
    """The power fails when a download has just moved from the queue to the history. The whole history was lost."""
    nzbget = start_nzbget('progress-' + damage)
    folder = queue_dir(nzbget)
    load(nzbget, 'Before')
    nzbget.add('Last', [('b.bin', 2000, 'slow')])
    nzbget.wait_for(lambda: os.path.exists(folder + '/progress'), 'No progress')
    shutil.copy(folder + '/progress', tmp_path)
    nzbget.call('editqueue', 'GroupDelete', '', [nzbget.call('listgroups')[0]['NZBID']])
    nzbget.wait_for(lambda: len(nzbget.call('history')) == 2 and not nzbget.call('listgroups'), 'Not deleted')
    # It is saved a moment later. Before that the download is still in the saved queue.
    nzbget.wait_for(lambda: 'Last' in open(folder + '/history', encoding='utf-8').read(), 'Not saved')
    kill(nzbget)

    if damage == 'outdated':
        shutil.copy(tmp_path / 'progress', folder)
    else:
        open(folder + '/progress', 'w').close()
    start(nzbget)
    assert history(nzbget) == ['Before', 'Last']
    load(nzbget, 'After')  # saves the history again
    kill(nzbget)
    start(nzbget)
    assert history(nzbget) == ['After', 'Before', 'Last']


@pytest.mark.parametrize('name', ['queue', 'history'])
def test_damaged_file(start_nzbget, name):
    """What can be read is loaded, the other file is not touched, and the damaged one is kept."""
    nzbget = start_nzbget('damaged-' + name)
    folder = queue_dir(nzbget)
    for number in range(3):
        load(nzbget, f'Finished{number}')
    for number in range(3):
        nzbget.add(f'Waiting{number}', [('c.bin', 5, 'ok')], paused=True)
    kill(nzbget)

    with open(f'{folder}/{name}') as file:
        content = file.read()
    with open(f'{folder}/{name}', 'w') as file:
        file.write(content[:len(content) // 2])
    start(nzbget)
    assert len(history(nzbget)) == (1 if name == 'history' else 3)
    assert len(nzbget.names()) == (1 if name == 'queue' else 3)
    load(nzbget, 'After')
    kept = [entry for entry in os.listdir(folder) if entry.startswith(f'{name}.unreadable-')]
    assert len(kept) == 1
    with open(f'{folder}/{kept[0]}') as file:
        assert file.read() == content[:len(content) // 2]


def test_duplicate_mode(start_nzbget):
    """"All" and "Force" became "Score" with each restart, in the queue and in the history."""
    nzbget = start_nzbget('mode')
    modes = ['SCORE', 'ALL', 'FORCE']
    for paused in (False, True):
        for mode in modes:
            content = base64.b64encode(make_nzb([(f'{mode}{paused}.bin', 2, 'ok')]).encode()).decode()  # the same would be a duplicate
            nzbget.call('append', f'{mode}.nzb', content, '', 0, False, paused, f'{mode}{paused}', 7, mode, [])
        nzbget.wait_for(lambda: len(nzbget.call('history')) == 3, 'Not finished')
    kill(nzbget)
    start(nzbget)
    for entries in (nzbget.call('listgroups'), nzbget.call('history')):
        assert {entry['NZBName']: (entry['DupeMode'], entry['DupeScore']) for entry in entries} == {mode: (mode, 7) for mode in modes}


@pytest.mark.parametrize('damage', ['empty', 'half'])
def test_damaged_state_of_a_file(start_nzbget, damage):
    """The other downloads lost their progress. With a half-written state the program crashed when the download went on."""
    nzbget = start_nzbget('state-' + damage, 'ArticleCache=0')
    folder = queue_dir(nzbget)

    def groups():
        return {group['NZBName']: group for group in nzbget.call('listgroups')}

    for name in ('First', 'Second'):
        nzbget.add(name, [('e.bin', 60, 'slow')])
        nzbget.wait_for(lambda: groups()[name]['SuccessArticles'] > 5, 'No progress')
        nzbget.call('editqueue', 'GroupPause', '', [groups()[name]['NZBID']])
    nzbget.wait_for(lambda: not any(group['ActiveDownloads'] for group in groups().values()), 'Not paused')
    second = groups()['Second']['SuccessArticles']
    nzbget.wait_for(lambda: os.path.exists(f'{folder}/1s') and os.path.exists(f'{folder}/2s'), 'Not saved')
    nzbget.process.terminate()
    nzbget.process.wait()

    with open(f'{folder}/1s') as file:
        content = file.read()
    with open(f'{folder}/1s', 'w') as file:
        file.write(content[:len(content) // 2] if damage == 'half' else '')
    start(nzbget)
    assert groups()['First']['SuccessArticles'] == 0
    assert groups()['Second']['SuccessArticles'] == second
    nzbget.call('editqueue', 'GroupResume', '', [groups()['First']['NZBID']])
    nzbget.wait_for(lambda: nzbget.call('history'), 'Not finished', 60)
    assert nzbget.call('history')[0]['SuccessArticles'] == 60


@pytest.mark.parametrize('lost', [['1', '2'], ['2']])
def test_lost_list_of_articles(start_nzbget, lost):
    """The power fails right after a download was added. It never started, or it was a "success" without the lost file."""
    nzbget = start_nzbget(f'lost{len(lost)}')
    folder = queue_dir(nzbget)
    nzbget.add('Added', [('f.bin', 5, 'ok'), ('g.bin', 5, 'ok')], paused=True)
    kill(nzbget)
    for name in lost:
        open(f'{folder}/{name}', 'w').close()
    start(nzbget)
    group, = nzbget.call('listgroups')
    assert (group['RemainingFileCount'], group['Status']) == (2, 'PAUSED')
    nzbget.call('editqueue', 'GroupResume', '', [group['NZBID']])
    nzbget.wait_for(lambda: nzbget.call('history'), 'Not finished')
    entry, = nzbget.call('history')
    assert (entry['Status'], entry['SuccessArticles'], entry['TotalArticles']) == ('SUCCESS/HEALTH', 10, 10)


def test_lost_list_of_a_started_download(start_nzbget):
    """One file is finished, so the lost one counts as failed."""
    nzbget = start_nzbget('lost-later')
    folder = queue_dir(nzbget)
    nzbget.add('Started', [('h.bin', 5, 'ok'), ('i.bin', 5, 'ok')], paused=True)
    files = nzbget.call('listfiles', 0, 0, nzbget.call('listgroups')[0]['NZBID'])
    nzbget.call('editqueue', 'FileResume', '', [files[0]['ID']])
    nzbget.wait_for(lambda: nzbget.call('listgroups')[0]['RemainingFileCount'] == 1, 'Not finished')
    nzbget.add('Next', [('j.bin', 1, 'ok')], paused=True)  # saves the queue
    kill(nzbget)
    open(f'{folder}/{files[1]["ID"]}', 'w').close()
    start(nzbget)
    nzbget.wait_for(lambda: nzbget.call('history'), 'Not finished')
    entry, = nzbget.call('history')
    assert (entry['Status'], entry['SuccessArticles'], entry['FailedArticles']) == ('FAILURE/HEALTH', 5, 5)


@pytest.mark.parametrize('direct_write', ['yes', 'no'])
def test_name_that_is_too_long(start_nzbget, direct_write):
    """File systems take 255 characters at most. The names are cut, but stay different."""
    nzbget = start_nzbget('long-' + direct_write, f'DirectWrite={direct_write}')
    nzbget.add('Long', [('x' * 300 + 'one.mkv', 3, 'ok'), ('x' * 300 + 'two.mkv', 3, 'ok'), ('short.mkv', 3, 'ok')])
    nzbget.wait_for(lambda: nzbget.call('history'), 'Not finished')
    entry, = nzbget.call('history')
    names = os.listdir(entry['DestDir'])
    assert len(names) == 3 and 'short.mkv' in names
    assert all(name.endswith('.mkv') and len(name) <= 240 for name in names)
    assert all(os.path.getsize(f'{entry["DestDir"]}/{name}') == 300000 for name in names)


def test_nothing_left_of_a_download(start_nzbget):
    """All lists are damaged and the NZB file is gone. The download stayed in the queue forever."""
    nzbget = start_nzbget('nothing-left')
    folder = queue_dir(nzbget)
    nzbget.add('Lost', [('k.bin', 5, 'ok'), ('l.bin', 5, 'ok')], paused=True)
    nzbget.add('Next', [('m.bin', 5, 'ok')], paused=True)
    files = [file['ID'] for file in nzbget.call('listfiles', 0, 0, nzbget.call('listgroups')[0]['NZBID'])]
    kill(nzbget)
    for file in files:
        open(f'{folder}/{file}', 'w').close()
    for file in glob.glob(f'{nzbget.folder}/nzb/Lost*'):
        os.remove(file)
    start(nzbget)
    nzbget.wait_for(lambda: nzbget.call('history'), 'It is still in the queue')
    assert nzbget.names() == ['Next']
    entry, = nzbget.call('history')
    assert (entry['Name'], entry['Status']) == ('Lost', 'FAILURE/HEALTH')
