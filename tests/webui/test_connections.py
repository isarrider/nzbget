"""What each connection does: the API method, the page "Connections" and the panel of the strip."""

import time

from conftest import DESKTOP, PHONE

# One answer for all states, so that the pictures and numbers are always the same
FILES = [{'ID': 7, 'NZBID': 1, 'NZBName': 'Show', 'Filename': '<b>movie</b>.part01.rar', 'Parts': 340}]


def connection(number, state, part, events, server=1, received=0, loaded=0):
    return {'ServerID': server, 'Number': number, 'State': state, 'FileID': 7 if part else 0, 'Part': part, 'Size': 1000 if part else 0,
            'Loaded': loaded, 'ReceivedLo': received, 'ReceivedHi': 0, 'Events': events}


def fixed_answer(page, connections, last=1000):
    """The page gets this instead of the answer of the program; only the first answer has the events. The function of the
    page is replaced and not the network request, because Safari does not tell the test what a request contains."""
    page.evaluate("""([files, connections, last]) => {
        const call = RPC.call
        RPC.call = function(method, params, completed) {
            if (method !== 'connections') {
                return call.apply(RPC, arguments)
            }
            const events = params[0] < last
            setTimeout(() => completed({ Last: last, Files: files.map(file => ({ ...file })),
                Connections: connections.map(entry => events ? entry : { ...entry, Events: '' }) }), 10)
        } }""", [FILES, connections, last])


def shown(page):
    """The page fades in; the picture is taken after that."""
    page.wait_for_function("() => getComputedStyle(document.querySelector('.tab-pane.active')).opacity === '1'")


def test_api(nzbget):
    nzbget.add('Loading', [('movie.mkv', 60, 'drip')])
    everything = {}

    def loading():
        answer = nzbget.call('connections', 0)
        everything.update(answer)
        return any(entry['State'] == 'l' and entry['Loaded'] > 0 for entry in answer['Connections'])

    nzbget.wait_for(loading, 'No connection is loading')
    entry = next(entry for entry in everything['Connections'] if entry['State'] == 'l' and entry['Loaded'] > 0)
    assert entry['ServerID'] == 1 and 1 <= entry['Number'] <= 4
    assert 1 <= entry['Part'] <= 60 and entry['Loaded'] <= entry['Size'] == 103000
    events = [event.split(',') for event in entry['Events'].split(';')]
    assert events[-1][1:] == ['l', str(entry['FileID']), str(entry['Part'])]
    assert events[-2][1:] == ['w', str(entry['FileID']), str(entry['Part'])]
    ages = [int(event[0]) for event in events]
    assert ages == sorted(ages, reverse=True)
    file = next(file for file in everything['Files'] if file['ID'] == entry['FileID'])
    assert (file['Filename'], file['NZBName'], file['Parts']) == ('movie.mkv', 'Loading', 60)

    # half an hour or one second
    assert nzbget.call('connections', 0, 1800)['Connections'][0]['Events'].count(';') >= nzbget.call('connections', 0, 1)['Connections'][0]['Events'].count(';')

    # only what is new
    later = nzbget.call('connections', everything['Last'])
    assert later['Last'] >= everything['Last']
    assert sum(len(entry['Events'].split(';')) for entry in later['Connections'] if entry['Events']) <= later['Last'] - everything['Last']


def test_api_missing_and_closed(start_nzbget):
    nzbget = start_nzbget('missing')
    nzbget.add('Missing', [('movie.mkv', 6, ['ok', 'missing', 'ok', 'missing', 'ok', 'ok'])])
    nzbget.wait_for(lambda: nzbget.call('history'), 'The download did not finish')
    answer = nzbget.call('connections', 0)
    events = [event.split(',') for entry in answer['Connections'] for event in entry['Events'].split(';')]
    assert {event[3] for event in events if event[1] == 'm'} == {'2', '4'}
    assert {event[3] for event in events if event[1] == 'l'} == {'1', '3', '5', '6'}
    assert {entry['State'] for entry in answer['Connections']} <= {'i', 'c'}


def test_page(nzbget, open_window, screenshot):
    """With a real download: the parts move through the rows."""
    nzbget.add('Loading', [('movie.mkv', 300, 'drip')])
    page = open_window(nzbget, Volumes='speed')
    page.locator('#ConnectionsTabLink').click()
    page.locator('#Connections_Rows .conn-row').nth(3).wait_for()
    assert page.locator('#Connections_Servers .conn-tile').count() == 4
    page.locator('.conn-part', has_text='/ 300').first.wait_for()
    page.wait_for_function("() => $('.conn-bar > i').get().some(bar => bar.offsetWidth > 5)")
    page.locator('.conn-file', has_text='movie.mkv').first.wait_for()
    page.locator('.conn-speed', has_text='/s').first.wait_for()
    newest = "() => $('#Connections_Rows canvas').get().map(canvas => $(canvas).data('bars').pop().event.part).join()"
    before = page.evaluate(newest)
    page.wait_for_function('before => (' + newest + ')() !== before', arg=before)

    # the number in the menu, blue if all connections are in use
    badge = page.locator('#ConnectionsTabBadge')
    page.wait_for_function("() => $('#ConnectionsTabBadge').text() === '4'")
    assert badge.is_visible() and 'badge-info' in badge.get_attribute('class')
    shown(page)
    screenshot(page, 'connections-real')
    nzbget.call('pausedownload')
    badge.wait_for(state='hidden')
    nzbget.call('resumedownload')
    badge.wait_for()

    # Nothing is asked any more when another page is open.
    page.locator('#DownloadsTabLink').click()
    time.sleep(1.5)
    asked = []
    page.on('request', lambda request: asked.append(request.post_data or '') if 'connections' in (request.post_data or '') else None)
    time.sleep(2.5)
    assert asked == []


def test_states(start_nzbget, open_window, screenshot):
    nzbget = start_nzbget('states', 'Server1.Name=Main', 'Server1.Connections=8', 'Server2.Host=localhost', 'Server2.Name=Backup',
                          'Server2.Level=1', 'Server2.Connections=3', 'Server2.Active=yes', 'Server2.Port=119')
    page = open_window(nzbget, Volumes='speed')
    fixed_answer(page, [
        connection(1, 'l', 26, '18500,l,7,21;16000,w,7,22;15000,l,7,22;12000,w,7,23;11600,l,7,23;9000,w,7,24;8800,m,7,24;8800,w,7,25;'
                               '8000,l,7,25;3000,w,7,26;2500,l,7,26', loaded=450),
        connection(2, 'w', 30, '15000,o,0,0;14000,w,7,28;13000,l,7,28;9000,f,7,28;9000,w,7,29;8000,l,7,29;1000,w,7,30'),
        connection(3, 'i', 0, '12000,l,7,31;4000,i,0,0'),
        connection(4, 'c', 0, '90000,c,0,0'),
        connection(1, 'l', 24, '6000,w,7,24;5000,l,7,24', server=2, loaded=999),
    ])
    page.locator('#ConnectionsTabLink').click()
    page.locator('.conn-row[data-key="1-1"]').wait_for()
    assert page.locator('#Connections_Rows .conn-row').evaluate_all("rows => rows.map(row => row.dataset.key)") == ['1-1', '1-2', '1-3', '2-1']
    cells = "row => ['number', 'state', 'part'].map(name => $('.conn-' + name, row).text())"
    assert page.locator('.conn-row[data-key="1-1"]').evaluate(cells) == ['Main 1', 'Loading', '26 / 340']
    assert page.locator('.conn-row[data-key="1-2"]').evaluate(cells) == ['Main 2', 'Waiting', '30 / 340']
    assert page.locator('.conn-row[data-key="1-1"] .conn-bar > i').evaluate('bar => bar.style.width') == '45%'
    assert not page.locator('.conn-row[data-key="1-3"] .conn-part').is_visible()
    # the square is filled as far as the part is loaded
    assert page.locator('#Connections_Servers [data-key="1-1"] > i').evaluate('fill => fill.style.height') == '45%'
    assert page.locator('.conn-row[data-key="1-1"] .conn-file').inner_text() == '<b>movie</b>.part01.rar'
    assert page.locator('#Connections_Servers .conn-server').all_inner_texts()[1].startswith('Backup')
    assert page.locator('#Connections_Servers .conn-tile').count() == 8 + 3
    legend = page.locator('#Connections_Legend').inner_text().replace('\n', ' ')
    for text in ('Loading 2', 'Waiting for the server 1', 'Part missing on the server 1', 'Part damaged 1', 'Nothing to do 1', 'Not connected 7'):
        assert text in legend
    shown(page)
    screenshot(page, 'connections')

    # the columns are in line
    left = page.locator('#ConnectionsTab .conn-part').evaluate_all('parts => parts.map(part => Math.round(part.getBoundingClientRect().left))')
    assert len(set(left)) == 1, left

    # the part under the mouse
    canvas = page.locator('.conn-row[data-key="1-1"] canvas')
    box = canvas.bounding_box()
    left = canvas.evaluate("canvas => $(canvas).data('bars').find(bar => bar.event.part === 25 && bar.event.state === 'l').left")
    page.mouse.move(box['x'] + left + 20, box['y'] + 8)
    page.locator('.parts-tip:visible', has_text='Part 25 of 340').filter(has_text='<b>movie</b>.part01.rar').filter(has_text='Loading, 5.0 s').wait_for()

    assert page.locator('#Connections_Servers .conn-marked').get_attribute('data-key') == '1-1'

    # the search
    page.keyboard.press('Shift+F')
    page.keyboard.type('backup')
    assert page.locator('#Connections_Rows .conn-row:visible').count() == 1
    page.locator('#ConnectionsTable_clearfilter').click()
    assert page.locator('#Connections_Rows .conn-row:visible').count() == 4

    # a longer time line, that is also kept
    assert page.locator('#Connections_Axis').inner_text().split('\n') == ['1 min', '45 s', '30 s', '15 s', 'Now']
    page.locator('#Connections_Seconds button').last.click()
    assert page.locator('#Connections_Last').inner_text() == 'Last 30 min'
    assert page.locator('#Connections_Axis').inner_text().split('\n') == ['30 min', '25 min', '20 min', '15 min', '10 min', '5 min', 'Now']
    assert page.evaluate("localStorage.getItem('ConnectionSeconds')") == '1800'


def test_half_an_hour(nzbget, open_window, screenshot):
    """32 connections with a part each 3 seconds. The names of the files stay on one line."""
    page = open_window(nzbget, size=(2560, 1300), ConnectionSeconds='1800')
    page.evaluate("() => { const option = Options.option; Options.option = name => name === 'Server1.Connections' ? '32' : option.call(Options, name) }")
    name = 'A.very.long.name.of.a.movie.2026.Theatrical.Cut.REPACK.2160p.UHD.Blu-ray.Remux.DV.HDR.DTS-HD.MA.5.1-GROUP.mkv'
    connections = []
    for number in range(1, 33):
        events, part = [], number
        for ago in range(1800000 - number * 90, 0, -3000):
            events += [f'{ago},w,7,{part}', f'{ago - 250},{"m" if part % 1000 == 7 else "l"},7,{part}']
            part += 32
        connections.append(connection(number, 'l', part, ';'.join(events), loaded=500))
    fixed_answer(page, connections)
    page.evaluate("name => { const call = RPC.call; RPC.call = function(method, params, completed) { call.call(RPC, method, params, "
                  "method === 'connections' ? answer => { answer.Files.forEach(file => { file.Filename = name }); completed(answer) } : completed) } }", name)
    page.locator('#ConnectionsTabLink').click()
    page.locator('.conn-row[data-key="1-32"]').wait_for()
    assert page.evaluate("() => $('.conn-row[data-key=\"1-1\"] canvas').data('bars').length") > 550
    file = page.locator('.conn-row[data-key="1-1"] .conn-file')
    assert file.evaluate('cell => [cell.scrollWidth <= cell.clientWidth, cell.offsetHeight < 30]') == [True, True]
    shown(page)
    screenshot(page, 'connections-30-minutes')

    # a small window: still one line, the rest of the name is in the tip
    page.set_viewport_size({'width': 1280, 'height': 900})
    page.wait_for_timeout(300)
    assert file.evaluate('cell => [cell.scrollWidth > cell.clientWidth, cell.offsetHeight < 30, cell.title]') == [True, True, name]
    assert page.evaluate('document.documentElement.scrollWidth <= window.innerWidth')
    page.locator('#Connections_Seconds button').nth(1).click()
    page.wait_for_function("() => $('.conn-row[data-key=\"1-1\"] canvas').data('bars').length < 100")
    screenshot(page, 'connections-2-minutes')


def test_panel(start_nzbget, open_window, screenshot):
    """A click on the strip opens a large panel in the middle, with a square for each connection."""
    nzbget = start_nzbget('panel', 'Server1.Connections=50')
    page = open_window(nzbget, Volumes='speed')
    fixed_answer(page, [connection(n, 'w' if n % 6 == 0 else 'l', n, f'2000,w,7,{n};1500,{"w" if n % 6 == 0 else "l"},7,{n}') for n in range(1, 49)])
    page.locator('#VolumeStrip').click()
    page.locator('#VolumePanel .conn-tile').nth(49).wait_for()
    box = page.locator('#VolumePanel').bounding_box()
    assert box['width'] >= 700
    assert abs(box['x'] + box['width'] / 2 - DESKTOP[0] / 2) < 10 and abs(box['y'] + box['height'] / 2 - DESKTOP[1] / 2) < 10
    screenshot(page, 'panel')
    # still there while it is used
    page.locator('#VolumePanel_Ranges button').first.click()
    assert page.locator('#VolumePanel').is_visible()
    page.locator('#VolumePanel_MoreConnections').click()
    page.locator('#Connections_Rows .conn-row').nth(47).wait_for()
    assert not page.locator('#VolumePanel').is_visible()
    shown(page)
    screenshot(page, 'connections-50')


def test_nothing_to_show(start_nzbget, open_window):
    nzbget = start_nzbget('idle')
    page = open_window(nzbget)
    page.locator('#ConnectionsTabLink').click()
    page.locator('#Connections_None').wait_for()
    assert not page.locator('#Connections_Head').is_visible()


def test_phone(nzbget, open_window, screenshot):
    page = open_window(nzbget, size=PHONE)
    fixed_answer(page, [connection(n, 'l', n, f'8000,l,7,{n + 50};4000,w,7,{n};3000,l,7,{n}', loaded=300) for n in range(1, 5)])
    page.locator('#ConnectionsTabLink').click()
    page.locator('#Connections_Rows .conn-row').nth(3).wait_for()
    assert page.evaluate('document.documentElement.scrollWidth <= window.innerWidth')
    shown(page)
    screenshot(page, 'connections-phone')
