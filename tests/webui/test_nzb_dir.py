"""Without a browser: NZB files in the folder "NzbDir"."""

import os
import time
import zipfile

from nzbget import make_nzb


def test_nzb_dir(start_nzbget):
    nzbget = start_nzbget('nzb-dir', 'NzbDirInterval=1', 'NzbDirFileAge=4')
    nzbget.call('pausedownload')
    folder = os.path.join(nzbget.folder, 'nzb')

    # A file that is still being copied is taken when it has not changed for "NzbDirFileAge" seconds.
    nzb = make_nzb([('file.bin', 20, 'ok')]).encode()
    with open(os.path.join(folder, 'slow.nzb'), 'wb', buffering=0) as file:
        file.write(nzb[:500])
        time.sleep(3)
        file.write(nzb[500:])
        written = time.time()
    nzbget.wait_for(lambda: 'slow.nzb.queued' in os.listdir(folder), f'The file was not added: {os.listdir(folder)}')
    assert time.time() - written >= 3
    assert nzbget.names() == ['slow']

    # The folder can disappear, for example if it is on another computer.
    os.rename(folder, folder + '-gone')
    time.sleep(3)
    os.rename(folder + '-gone', folder)
    with open(os.path.join(folder, 'next.nzb'), 'wb') as file:
        file.write(make_nzb([('other.bin', 20, 'ok')]).encode())
    nzbget.wait_for(lambda: 'next' in nzbget.names(), 'The next file was not added')
    with open(os.path.join(nzbget.folder, 'output.txt'), encoding='utf-8') as output:
        assert output.read().count('Could not read directory') == 1


def test_archives_with_the_same_nzb_name(start_nzbget):
    """The second NZB must not get lost because the first one is still in the folder."""
    nzbget = start_nzbget('archives', 'NzbDirInterval=1', 'NzbDirFileAge=0', 'NzbDirArchiveAction=delete')
    nzbget.call('pausescan')
    for number in (1, 2):
        with zipfile.ZipFile(f'{nzbget.folder}/nzb/archive{number}.zip', 'w') as archive:
            archive.writestr('download.nzb', make_nzb([(f'file{number}.mkv', 3, 'ok')]))
    nzbget.call('resumescan')
    nzbget.wait_for(lambda: len(nzbget.call('history')) == 2, 'Not both are finished')
    assert sorted(entry['Name'] for entry in nzbget.call('history')) == ['download', 'download (1)']
    names = sorted(name for entry in nzbget.call('history') for name in os.listdir(entry['DestDir']))
    assert names == ['file1.mkv', 'file2.mkv']
