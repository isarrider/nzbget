"""Without a browser: NZB files in the folder "NzbDir"."""

import os
import time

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
