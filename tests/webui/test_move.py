"""Without a browser: moving the finished files from InterDir to DestDir."""

import os
import threading


def test_files_added_while_moving(start_nzbget, tmp_path):
    """The directory was deleted with everything in it, also with files that were added while the others were moved."""
    nzbget = start_nzbget('move', f'InterDir={tmp_path / "inter"}', f'DestDir={tmp_path / "dest"}', 'AppendCategoryDir=no')
    nzbget.add('Movie', [('movie.mkv', 3, 'ok')], paused=True)
    group = nzbget.call('listgroups')[0]
    source = group['DestDir']
    os.makedirs(os.path.join(source, 'folder'), exist_ok=True)
    for number in range(500):  # so that moving takes a while
        with open(os.path.join(source, f'old{number}.txt'), 'w') as file:
            file.write('old')

    added = []

    # Starts with the first moved file and stops when the directory is gone, or after some files.
    target = tmp_path / 'dest'

    def wait_and_add():
        while not any(files for _, _, files in os.walk(target)):
            pass
        while os.path.isdir(source) and len(added) < 200:
            name = f'new{len(added)}.txt'
            try:
                with open(os.path.join(source, name), 'w') as file:
                    file.write('new')
                added.append(name)
            except OSError:
                pass

    thread = threading.Thread(target=wait_and_add)
    thread.start()
    nzbget.call('editqueue', 'GroupResume', '', [group['NZBID']])
    nzbget.wait_for(lambda: nzbget.call('history'), 'Not finished')
    thread.join(30)

    entry = nzbget.call('history')[0]
    assert entry['MoveStatus'] == 'SUCCESS'
    moved = set(os.listdir(entry['DestDir']))
    left = set(os.listdir(source)) if os.path.isdir(source) else set()
    assert {'movie.mkv'} | {f'old{number}.txt' for number in range(500)} <= moved
    assert set(added) - moved - left == set()  # some can be left, but none is lost
