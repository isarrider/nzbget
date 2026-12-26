"""What people do every day: add, watch, pause, move and delete downloads."""

import base64
import os
import re
import time

import pytest

from conftest import DESKTOP, PHONE
from nzbget import make_nzb


def test_add_a_file(nzbget, open_window):
    page = open_window(nzbget)
    page.locator('#DownloadsToolbar .btn').first.click()
    page.locator('#AddDialog').wait_for()
    page.locator('#AddDialog input[type=file]').set_input_files(
        {'name': 'From the browser.nzb', 'mimeType': 'application/x-nzb', 'buffer': make_nzb([('movie.mkv', 30, 'ok')]).encode()})
    page.locator('#AddDialog_Submit').click()
    entry = nzbget.wait_for(lambda: nzbget.call('history'), 'The download does not finish')[0]
    assert entry['Name'] == 'From the browser' and entry['Status'].startswith('SUCCESS'), entry['Status']
    page.locator('#HistoryTabLink').click()
    page.locator('#HistoryTable', has_text='From the browser').wait_for()


def test_big_button_pauses(nzbget, open_window):
    nzbget.add('Loading', [('movie.mkv', 400, 'slow')])
    page = open_window(nzbget)
    page.locator('#PauseButton .PlayBlockInner').click()
    nzbget.wait_for(lambda: nzbget.call('status')['DownloadPaused'], 'It is not paused')
    page.locator('#PlayPauseButton').click()
    nzbget.wait_for(lambda: not nzbget.call('status')['DownloadPaused'], 'It does not continue')


def test_control_panel(nzbget, open_window, screenshot):
    page = open_window(nzbget)
    page.locator('#PlayCaretButton').click()
    page.locator('#ControlPanel').wait_for()
    screenshot(page, 'Panel')

    page.locator('.control-tile[data-what=post]').click()
    nzbget.wait_for(lambda: nzbget.call('status')['PostPaused'], 'Unpacking is not paused')
    assert not nzbget.call('status')['DownloadPaused']
    page.locator('.control-time[data-minutes="30"]').click()
    status = nzbget.wait_for(lambda: (s := nzbget.call('status'))['ResumeTime'] and s, 'It is not paused for a time')
    assert 1700 < status['ResumeTime'] - status['ServerTime'] <= 1800
    page.locator('#ControlPanel_Main', has_text='Continue').click()
    nzbget.wait_for(lambda: not nzbget.call('status')['DownloadPaused'], 'It does not continue')

    page.evaluate("$('#ControlPanel_Slider').val(0).trigger('input').trigger('change')")
    nzbget.wait_for(lambda: nzbget.call('status')['DownloadLimit'] > 0, 'There is no speed limit')
    page.evaluate("$('#ControlPanel_Slider').val(100).trigger('input').trigger('change')")
    nzbget.wait_for(lambda: nzbget.call('status')['DownloadLimit'] == 0, 'There is still a speed limit')


@pytest.mark.parametrize('size', [DESKTOP, PHONE], ids=['desktop', 'phone'])
def test_files_of_a_download(nzbget, open_window, size):
    nzbget.add('Loading', [('movie.mkv', 400, 'slow'), ('damaged.mkv', 8, 'missing')])
    page = open_window(nzbget, size, FilesOpen='none')
    assert page.locator('.files-panel').count() == 0
    page.locator('#DownloadsTable .files-arrow').first.click()
    page.locator('.files-panel', has_text='movie.mkv').wait_for()
    page.locator('.files-panel canvas').first.wait_for()


def test_arrow_in_the_panel(nzbget, open_window):
    nzbget.add('Many', [(f'movie.r{n:02}', 5, 'ok') for n in range(20)], paused=True)
    page = open_window(nzbget, FilesOpen='all', FilesWaiting='none')
    arrow = page.locator('.files-line--link .files-arrow').first
    arrow.click()
    page.locator('.files-line--link .files-arrow--open').first.wait_for()
    arrow.click()
    page.locator('.files-line--link .files-arrow:not(.files-arrow--open)').first.wait_for()


def test_map_for_all_files(nzbget, open_window, screenshot):
    """"Automatic" only opens the squares of two files that are loading, "All" also those of the files that wait."""
    nzbget.add('Many', [(f'movie.r{n:02}', 60, 'ok') for n in range(30)] + [('movie.vol0+8.par2', 8, 'ok')], paused=True)
    page = open_window(nzbget, FilesOpen='all', FilesWaiting='all', FilesPars='each')
    page.locator('.files-file').nth(30).wait_for()
    assert page.locator('.files-panel .parts-map').count() == 0
    page.evaluate("$('.appearance-btn[data-name=FilesMap][data-val=all]').click()")
    page.locator('.files-panel .parts-map').nth(30).wait_for()
    screenshot(page, 'all-maps')
    # A click closes one of them, and it stays closed.
    page.locator('.files-file > .files-row').first.click()
    page.wait_for_function("$('.files-panel .parts-map').length === 30")


@pytest.mark.parametrize('size', [DESKTOP, PHONE], ids=['desktop', 'phone'])
def test_complete_names_of_files(nzbget, open_window, screenshot, size):
    """Names are never cut off: the bar takes the space that is left, or goes below the name."""
    long = 'Some.Movie.2006.Directors.Final.Cut.2160p.UHD.BluRay.REMUX.DV.HDR.HEVC.DTS.HD.MA.5.1.GROUP'
    names = [long + '.mkv', 'movie.nfo', '.'.join([long] * 2) + '.mkv', 'x' * 200 + '.mkv']
    nzbget.add('Loading', [(name, 40, 'slow') for name in names], paused=size == PHONE)
    page = open_window(nzbget, size, FilesOpen='all', FilesWaiting='all', FilesMap='click', Theme='black')
    page.locator('.files-file').nth(3).wait_for()
    page.locator('.files-row canvas').nth(3).wait_for()
    boxes = page.evaluate("""() => $('.files-row').get().map(row => {
        const name = $('.files-name', row), bar = $('.parts-bar', row)[0].getBoundingClientRect(), text = name[0].getBoundingClientRect()
        return { text: name.text(), cut: name[0].scrollWidth > name[0].clientWidth + 1, left: bar.left, right: Math.round(bar.right), width: bar.width,
            canvas: $('canvas', row).width(), below: bar.top >= text.bottom - 1 } })""")
    boxes = {box['text']: box for box in boxes}
    assert set(boxes) == set(names)
    assert not any(box['cut'] for box in boxes.values())
    assert all(box['width'] >= 60 and abs(box['canvas'] - box['width']) <= 1 for box in boxes.values())
    assert boxes[names[2]]['below'] and boxes[names[3]]['below']
    if size == DESKTOP:
        assert len({box['right'] for box in boxes.values()}) == 1
        assert boxes[names[0]]['left'] > boxes[names[1]]['left'] and not boxes[names[0]]['below'] and not boxes[names[1]]['below']
    assert page.evaluate('document.documentElement.scrollWidth <= window.innerWidth')
    screenshot(page, 'names-' + ('desktop' if size == DESKTOP else 'phone'))


def test_repair_files_if_needed(nzbget, open_window, screenshot):
    # The small repair file is loaded first, the others are paused.
    nzbget.add('Loading', [('movie.r00', 300, 'slow'), ('movie.r01', 300, 'slow'), ('movie.par2', 1, 'slow')] +
               [(f'movie.vol{first:03}+{blocks:02}.par2', blocks, 'slow') for first, blocks in ((0, 16), (16, 32), (48, 64))])
    page = open_window(nzbget, FilesOpen='all', FilesWaiting='all', Theme='black')
    panel = page.locator('.files-panel')
    line = panel.locator('.files-line--link', has_text='repair files')
    line.filter(has_text=re.compile(r'3 repair files · [\d.]+ MB · 112 blocks of about 0\.10 MB · enough for about 18% damage · only loaded if needed')).wait_for()
    assert panel.locator('.files-name', has_text='.par2').count() == 0
    screenshot(page, 'pars')
    # As if one of them was needed.
    group = nzbget.call('listgroups')[0]['NZBID']
    needed = next(file['ID'] for file in nzbget.call('listfiles', 0, 0, group) if '+32' in file['Filename'])
    nzbget.call('editqueue', 'FileResume', '', [needed])
    panel.locator('.files-name', has_text='vol016+32').wait_for()
    line.filter(has_text='2 repair files').wait_for()
    assert panel.locator('.files-name', has_text='.par2').count() == 1
    screenshot(page, 'pars-needed')
    line.click()
    panel.locator('.files-name', has_text='vol048+64').wait_for()


def test_sizes_of_the_parts(nzbget, open_window, screenshot):
    nzbget.add('Loading', [('movie.mkv', 400, 'slow'), ('extras.mkv', 60, 'slow'), ('damaged.mkv', 8, 'missing')])
    page = open_window(nzbget, FilesOpen='all', Theme='black')
    head = page.locator('.files-panel .files-head')
    head.filter(has_text=re.compile(r'On disk \d+ \([\d.]+ [KM]B, (< 1|\d+) %\)')).wait_for()
    text = head.inner_text()
    assert re.search(r'Waiting \d+ / 468 \([\d.]+ MB, \d+ %\)', text), text
    assert 'Part size' in text, text
    screenshot(page, 'sizes')
    percents = [int(number) for number in re.findall(r', (\d+) %', text)]
    assert 90 <= sum(percents) <= 100, text


@pytest.mark.parametrize('theme', ['dark', 'black'])
def test_empty_list_is_dark(nzbget, open_window, theme, screenshot):
    page = open_window(nzbget, Theme=theme)
    message = page.locator('#DownloadQueueEmpty')
    message.wait_for()
    color = message.evaluate('element => getComputedStyle(element).backgroundColor')
    assert max(int(number) for number in re.findall(r'\d+', color)[:3]) < 80, color
    screenshot(page, f'empty-{theme}')


def test_dialog_of_a_download(nzbget, open_window):
    nzbget.add('Waiting', [('movie.mkv', 30, 'ok'), ('extras.mkv', 5, 'ok')], paused=True)
    page = open_window(nzbget)
    page.locator('#DownloadsTable a', has_text='Waiting').first.click()
    page.locator('#DownloadsEditDialog').wait_for()
    for tab, text in (('File', 'extras.mkv'), ('Log', 'Waiting')):
        page.locator(f'#DownloadsEdit_{tab}').click()
        page.locator(f'#DownloadsEdit_{tab}Tab', has_text=text).wait_for()
        page.locator('#DownloadsEdit_Back').click()
        page.locator('#DownloadsEdit_GeneralTab').wait_for()
    page.locator('#DownloadsEdit_NZBName').fill('New name')
    page.locator('#DownloadsEdit_Save').click()
    nzbget.wait_for(lambda: nzbget.names() == ['New name'], 'The name was not changed')


def test_select_and_delete(nzbget, open_window):
    for name in ('First', 'Second', 'Third'):
        nzbget.add(name, [('movie.mkv', 30, 'ok')], paused=True)
    page = open_window(nzbget)
    page.locator('#DownloadsTable tr', has_text='Second').locator('.check').click()
    page.locator('#DownloadsToolbar .btn:visible', has_text='Delete').click()
    page.locator('#ConfirmDialog').wait_for()
    page.locator('#ConfirmDialog_OK').click()
    nzbget.wait_for(lambda: nzbget.names() == ['First', 'Third'], 'It was not deleted')


def test_move_with_the_mouse(nzbget, open_window):
    for name in ('First', 'Second', 'Third'):
        nzbget.add(name, [('movie.mkv', 30, 'ok')], paused=True)
    page = open_window(nzbget)
    start = page.locator('#DownloadsTable tr', has_text='First').locator('.check').bounding_box()
    end = page.locator('#DownloadsTable tr', has_text='Third').bounding_box()
    page.mouse.move(start['x'] + 5, start['y'] + 5)
    page.mouse.down()
    page.mouse.move(start['x'] + 5, start['y'] + 20, steps=3)
    page.mouse.move(start['x'] + 5, end['y'] + end['height'], steps=5)
    page.mouse.up()
    nzbget.wait_for(lambda: nzbget.names() == ['Second', 'Third', 'First'], f'Wrong order: {nzbget.names()}')


def test_search(nzbget, open_window):
    for name in ('Apple', 'Banana'):
        nzbget.add(name, [('movie.mkv', 30, 'ok')], paused=True)
    page = open_window(nzbget)
    page.locator('#DownloadsTable_filter').fill('banana')
    page.keyboard.press('Enter')
    page.locator('#DownloadsTable', has_text='Apple').wait_for(state='hidden')
    assert page.locator('#DownloadsTable', has_text='Banana').is_visible()
    page.locator('#DownloadsTable_clearfilter').click()
    page.locator('#DownloadsTable', has_text='Apple').wait_for()


def test_add_while_reloading(start_nzbget):
    """Another program adds a download in the moment the settings are saved: it is added completely or gets a clear "no"."""
    nzbget = start_nzbget('adding', 'Category1.Name=Movies')
    content = base64.b64encode(make_nzb([('movie.r00', 3, 'ok')]).encode()).decode()
    nzbget.call('reload')
    start = time.time()
    number = nzbget.call('append', 'While reloading', content, 'Movies', 50, False, True, '', 0, 'SCORE')
    assert time.time() - start < 3, 'The request was only answered when it was killed'
    nzbget.wait_for(lambda: nzbget.call('status')['UpTimeSec'] < 5, 'It is not back')
    files = os.listdir(os.path.join(nzbget.folder, 'nzb'))
    if number > 0:
        assert [(entry['Category'], entry['MaxPriority']) for entry in nzbget.call('listgroups')] == [('Movies', 50)]
    else:
        assert not files, 'It would be added later without its category'
