"""The comparison with the par2-file while the download is still loading."""

import pytest

import par2
from newsserver import CONTENTS, content

BLOCK = 40000  # an article has 100000 bytes
PARS = [(f'm.vol{name}.par2', 1, 'ok') for name in ('00+01', '01+02', '03+04', '07+08')]
GOOD = ['ok'] * 10
DAMAGED = ['ok', 'ok', 'ok', 'missing'] + ['ok'] * 6  # bytes 300000 to 400000 are the blocks 7, 8 and 9


@pytest.fixture
def download(nzbget, news):
    """Adds a download with a damaged file and one that does not end before "news.released" is set."""
    news.released.clear()

    def add(kinds, described=None, index='ok'):
        files = {'m.part1.rar': described or content(10), 'm.part2.rar': content(3)}
        CONTENTS['m.par2'] = par2.index_file(files, BLOCK)
        nzbget.add('Live', [('m.part1.rar', 10, kinds), ('m.part2.rar', 3, ['ok', 'late', 'ok']), ('m.par2', 1, index), *PARS])
        nzbget.wait_for(lambda: nzbget.call('listgroups'), 'It is not in the list')
        return nzbget.call('listgroups')[0]['NZBID']

    yield add
    # Delete first: a download that is finished now would be in post-processing, there it cannot be deleted like this.
    if ids := [group['NZBID'] for group in nzbget.call('listgroups')]:
        nzbget.call('editqueue', 'GroupFinalDelete', '', ids)
        nzbget.wait_for(lambda: not nzbget.call('listgroups'), 'It is not deleted')
    news.released.set()


def info_when(nzbget, nzb_id, condition):
    nzbget.wait_for(lambda: condition(nzbget.call('repairinfo', nzb_id)), 'It was not compared')
    return nzbget.call('repairinfo', nzb_id)


def resumed_pars(nzbget, nzb_id):
    """The repair files that are loaded or will be, without the small one."""
    waiting = [file['Filename'] for file in nzbget.call('listfiles', 0, 0, nzb_id) if not file['Paused'] and '.vol' in file['Filename']]
    finished = [file['Filename'] for file in nzbget.call('completedfiles', nzb_id) if '.vol' in file['Filename']]
    return sorted({*waiting, *finished})  # a file can get finished between the two questions


def test_nothing_damaged(nzbget, download):
    nzb_id = download(GOOD)
    info = info_when(nzbget, nzb_id, lambda info: info['CheckedFiles'] == 1)
    assert info['Live'] and not info['Checked']
    assert (info['TotalFiles'], info['GoodFiles'], info['MissingBlocks'], info['DifferentFiles']) == (2, 1, 0, 0)
    assert info['MoreRepairBlocks'] == 15
    assert not resumed_pars(nzbget, nzb_id)


def test_missing_article(nzbget, download, news):
    nzb_id = download(DAMAGED)
    info = info_when(nzbget, nzb_id, lambda info: info['CheckedFiles'] == 1)
    assert info['MissingBlocks'] == 3
    assert info['DamagedFiles'] == [{'Filename': 'm.part1.rar', 'Blocks': 25, 'MissingBlocks': 3, 'States': '7g3m15g'}]
    assert resumed_pars(nzbget, nzb_id) == ['m.vol03+04.par2']  # the smallest one that is enough
    news.released.set()
    nzbget.wait_for(lambda: nzbget.call('history'), 'It is not finished', 60)


def test_missing_article_in_a_file_that_is_still_loading(nzbget, download):
    # The last article waits, so the file never gets finished here.
    nzb_id = download(['ok', 'missing'] + ['ok'] * 7 + ['late'])
    info = info_when(nzbget, nzb_id, lambda info: info['MissingBlocks'] > 0)
    assert info['CheckedFiles'] == 0
    assert info['DamagedFiles'][0]['States'] == '2g3m20g'
    assert resumed_pars(nzbget, nzb_id) == ['m.vol03+04.par2']


def test_index_file_is_missing(nzbget, download):
    """Without any par2-file there would be no repair. The smallest repair file has the same description of the files."""
    nzb_id = download(DAMAGED, index='missing')
    nzbget.wait_for(lambda: resumed_pars(nzbget, nzb_id), 'No other file is loaded')
    assert resumed_pars(nzbget, nzb_id) == ['m.vol00+01.par2']


def test_other_content(nzbget, download):
    """All articles are good, but somebody has uploaded another file."""
    nzb_id = download(GOOD, described=content(10)[::-1])
    info = info_when(nzbget, nzb_id, lambda info: info['CheckedFiles'] == 1)
    assert (info['DifferentFiles'], info['MissingBlocks'], info['GoodFiles']) == (1, 0, 0)


def test_paused_download_loads_nothing(nzbget, download):
    nzb_id = download(['ok', 'missing'] + ['ok'] * 7 + ['late'])
    info_when(nzbget, nzb_id, lambda info: info['MissingBlocks'] > 0)
    nzbget.call('editqueue', 'GroupPause', '', [nzb_id])
    assert not [file for file in nzbget.call('listfiles', 0, 0, nzb_id) if not file['Paused']]


def test_known_again_after_a_reload(nzbget, download):
    nzb_id = download(DAMAGED)
    info_when(nzbget, nzb_id, lambda info: info['CheckedFiles'] == 1)
    nzbget.reload()
    info = info_when(nzbget, nzb_id, lambda info: info['CheckedFiles'] == 1)
    assert info['DamagedFiles'][0]['States'] == '7g3m15g'


def test_block_size_without_numbers_in_the_names(nzbget, download, open_window, monkeypatch):
    """The names do not tell the number of blocks. The first par2-file has their size, the number comes from the size of the files."""
    monkeypatch.setitem(globals(), 'PARS', [('m.vol-01.par2', 2, 'ok'), ('m.vol-02.par2', 4, 'ok')])
    nzb_id = download(GOOD)
    info_when(nzbget, nzb_id, lambda info: info['CheckedFiles'] == 1)
    page = open_window(nzbget, FilesOpen='all')
    line = page.locator('.files-line[data-key=pars]')
    line.filter(has_text='2 repair files · 0.59 MB · about 15 blocks of about 0.04 MB').wait_for()

    nzbget.clear()
    nzbget.add('Unknown', [('m.part1.rar', 10, 'ok'), ('m.par2', 1, 'ok'), *PARS], paused=True)
    line.filter(has_text='3 repair files · 0.69 MB · block size not known yet').wait_for()


def test_line_in_the_list(nzbget, download, open_window, screenshot):
    nzb_id = download(DAMAGED)
    info_when(nzbget, nzb_id, lambda info: info['CheckedFiles'] == 1)
    page = open_window(nzbget, FilesOpen='all')
    line = page.locator('.files-line[data-key=live]')
    line.wait_for()
    assert '3 blocks missing' in line.inner_text()
    assert '15 repair blocks available' in line.inner_text()
    line.click()
    page.locator('.files-file[data-key="dm.part1.rar"]').wait_for()
    screenshot(page, 'live-check')
