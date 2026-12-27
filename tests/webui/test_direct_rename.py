"""Direct Rename: files get their real names from the small par2-file while they are loading."""

import time

from newsserver import CONTENTS, PART_SIZE, content
from par2 import index_file


def test_renamed_while_loading(start_nzbget):
    nzbget = start_nzbget('rename', 'DirectRename=yes', 'ParCheck=auto')
    CONTENTS['abc.par2'] = index_file({'Movie.mkv': content(60)}, PART_SIZE)
    # All files of the test news server start with the same bytes, so the sample gets the name too. Only its ID stays.
    nzbget.add('Download', [('abc.mkv', 60, 'slow'), ('sample.mkv', 60, 'slow'), ('abc.par2', 1, 'ok')], paused=True)
    group = nzbget.call('listgroups')[0]['NZBID']
    ids = {file['Filename']: file['ID'] for file in nzbget.call('listfiles', 0, 0, group)}

    def file(name):
        return next(file for file in nzbget.call('listfiles', 0, 0, group) if file['ID'] == ids[name])

    # The user does not want the sample.
    nzbget.call('editqueue', 'FileResume', '', [ids['abc.mkv'], ids['abc.par2']])

    # No other file is completed after the par2-file, so nothing else can start the renaming.
    nzbget.wait_for(lambda: file('abc.mkv')['Filename'] == 'Movie.mkv', 'The file was not renamed while loading', seconds=12)
    time.sleep(1)
    assert file('abc.mkv')['RemainingSizeLo'] > 0 and not file('abc.mkv')['Paused']
    assert file('sample.mkv')['Paused']
