"""Without a browser: what is left after unpacking. Needs 7z."""

import base64
import os
import shutil
import subprocess

import pytest

from newsserver import CONTENTS
from nzbget import make_nzb


@pytest.mark.skipif(not shutil.which('7z'), reason='7z is not installed')
@pytest.mark.parametrize('temp_dir', ['yes', 'no'])
def test_archives_in_the_archive(start_nzbget, tmp_path, temp_dir):
    """The archives of the download are deleted, but not the ones that come out of them, such as subtitles."""
    for name in ('film.mkv', 'subs.rar', 'extra.7z', 'folder/more.rar'):
        path = tmp_path / name
        path.parent.mkdir(exist_ok=True)
        path.write_bytes(os.urandom(1000))
    subprocess.run(['7z', 'a', 'all.7z', 'film.mkv', 'subs.rar', 'extra.7z', 'folder'], cwd=tmp_path, check=True, stdout=subprocess.DEVNULL)
    CONTENTS['all.7z'] = (tmp_path / 'all.7z').read_bytes()

    nzbget = start_nzbget(f'unpack-{temp_dir}', 'InterDir=', f'UseTempUnpackDir={temp_dir}')
    nzbget.call('append', 'download.nzb', base64.b64encode(make_nzb([('all.7z', 1, 'ok')]).encode()).decode(),
                '', 0, False, False, '', 0, 'FORCE', [])
    nzbget.wait_for(lambda: nzbget.call('history'), 'Not finished')
    entry = nzbget.call('history')[0]
    assert entry['Status'] == 'SUCCESS/UNPACK'
    assert sorted(os.listdir(entry['DestDir'])) == ['extra.7z', 'film.mkv', 'folder', 'subs.rar']
    assert os.listdir(os.path.join(entry['DestDir'], 'folder')) == ['more.rar']


def test_full_disk(start_nzbget, tmp_path):
    """7-Zip only passes on the message of the system. It counted as a damaged archive."""
    CONTENTS['full.7z'] = b"7z\xbc\xaf\x27\x1c" + os.urandom(1000)
    program = tmp_path / '7z'
    program.write_text('#!/bin/sh\necho "System ERROR:"\necho "errno=28 : Auf dem Gerät ist kein Speicherplatz mehr verfügbar"\nexit 2\n')
    program.chmod(0o755)
    nzbget = start_nzbget('full-disk', f'SevenZipCmd={program}')
    nzbget.add('Full', [('full.7z', 1, 'ok')])
    nzbget.wait_for(lambda: nzbget.call('history'), 'Not finished')
    entry, = nzbget.call('history')
    assert (entry['UnpackStatus'], entry['Status']) == ('SPACE', 'WARNING/SPACE')
