"""Without a browser: the answers of the API are valid as JSON and as XML, also with names that need care."""

import base64
import functools
import itertools
import json
import os
import shutil
import subprocess
import time
import urllib.request
import xml.dom.minidom
import xmlrpc.client

import pytest

from newsserver import CONTENTS
from nzbget import make_nzb

NAME = 'Name <&> "x" \\ %s %i 100% ü'

# Methods that only read, with their parameters. "ID" is the download, "OLD" the one in the history.
METHODS = [
    ('version',), ('status',), ('health',), ('sysinfo',), ('systemhealth',), ('listgroups', 5), ('listgroups',), ('history', True),
    ('history',), ('listfiles', 0, 0, 'ID'), ('listfiles',), ('postqueue', 10), ('log', 0, 100), ('loadlog', 'ID', 0, 100),
    ('loadlog', 'OLD', 0, 100), ('logscript', 0, 100), ('logupdate', 0, 100), ('config',), ('loadconfig',),
    ('configtemplates', False), ('configtemplates', True), ('loadextensions', True), ('servervolumes',), ('certificates',),
    ('fileparts', 'ID'), ('completedfiles', 'ID'), ('completedfiles', 'OLD'), ('repairinfo', 'ID'), ('connections', 0), ('urlqueue',),
    ('viewfeed', 1, False),
    # answers with an error
    ('unknownmethod',), ('listfiles', 'x'), ('loadlog', 99999, 0, 5), ('deleteextension', NAME),
]


def xml_value(value):
    if isinstance(value, bool):
        return f'<boolean>{int(value)}</boolean>'
    if isinstance(value, int):
        return f'<i4>{value}</i4>'
    return '<string>' + value.replace('&', '&amp;').replace('<', '&lt;') + '</string>'


def ask(nzbget, path, kind, body):
    request = urllib.request.Request(nzbget.url + path, body.encode(), {'Content-Type': kind})
    with urllib.request.urlopen(request, timeout=30) as answer:
        return answer.read()


@pytest.fixture
def ids(nzbget):
    nzbget.add(NAME + ' old', [('a.mkv', 3, 'ok')])
    nzbget.wait_for(lambda: nzbget.call('history'), 'It is not finished')
    nzbget.add(NAME, [('b "x" <y> %s.mkv', 200, 'slow'), ('b.vol0+5.par2', 3, 'slow')])
    nzbget.wait_for(lambda: nzbget.call('listgroups'), 'It is not in the list')
    return {'ID': nzbget.call('listgroups')[0]['NZBID'], 'OLD': nzbget.call('history')[0]['NZBID']}


def test_all_answers_are_valid(nzbget, ids):
    for method, *parameters in METHODS:
        parameters = [ids.get(value, value) if isinstance(value, str) else value for value in parameters]
        answer = ask(nzbget, 'jsonrpc', 'application/json', json.dumps({'method': method, 'params': parameters}))
        assert set(json.loads(answer)) & {'result', 'error'}, method
        values = ''.join(f'<param><value>{xml_value(value)}</value></param>' for value in parameters)
        answer = ask(nzbget, 'xmlrpc', 'text/xml',
                     f'<?xml version="1.0"?><methodCall><methodName>{method}</methodName><params>{values}</params></methodCall>')
        xml.dom.minidom.parseString(answer)


def test_volumes_without_some_of_the_lists(nzbget):
    """Each list can be left out. Half of the combinations had a comma too much."""
    lists = ['BytesPerSeconds', 'BytesPerMinutes', 'BytesPerHours', 'BytesPerDays', 'ArticlesPerDays']
    for wanted in itertools.product((True, False), repeat=len(lists)):
        answer = ask(nzbget, 'jsonrpc', 'application/json', json.dumps({'method': 'servervolumes', 'params': wanted}))
        for server in json.loads(answer)['result']:
            assert [name for name in lists if name in server] == [name for name, use in zip(lists, wanted) if use]


def test_names_come_back_unchanged(nzbget, ids):
    assert '%s %i 100%' in nzbget.call('listgroups')[0]['NZBName']


def test_percent_sign_in_an_error(nzbget):
    """The text of an error was used as a template, so "%i" became a random number."""
    answer = json.loads(ask(nzbget, 'jsonrpc', 'application/json', json.dumps({'method': 'deleteextension', 'params': ['50%i 100%']})))
    assert "'50%i 100%'" in answer['error']['message']


def test_delete_at_any_moment(nzbget):
    """Between two steps of the post-processing the program kept a pointer to the deleted download and crashed later."""
    for index in range(30):
        for number in range(3):
            nzbget.add(f'Delete {index} {number}', [(f'x{number}.mkv', 2 + index % 4, 'ok'), ('b.vol0+5.par2', 3, 'ok')])
        time.sleep(index * 0.012)
        nzbget.clear()  # notices if the program has stopped


def test_two_split_files_in_one_download(nzbget):
    """All parts in the folder were counted together, so neither of the two files was joined."""
    data = {'a.mkv': os.urandom(250000), 'b.mkv': os.urandom(210000)}
    parts = {f'{name}.{number + 1:03}': content[number * 100000:(number + 1) * 100000]
             for name, content in data.items() for number in range(3)}
    CONTENTS.update(parts)
    try:
        nzbget.add('Split', [(name, 1, 'ok') for name in parts])
        nzbget.wait_for(lambda: nzbget.call('history'), 'It is not finished', 60)
    finally:
        for name in parts:
            del CONTENTS[name]
    entry = nzbget.call('history')[0]
    assert entry['Status'] == 'SUCCESS/UNPACK'
    for name, content in data.items():
        with open(os.path.join(entry['DestDir'], name), 'rb') as file:
            assert file.read() == content


@pytest.mark.skipif(not shutil.which('7z'), reason='needs 7z')
def test_process_again_with_existing_folders(start_nzbget, tmp_path):
    """The folders of the archive are already there from the first time. That was an error, although nothing was wrong."""
    nzbget = start_nzbget('again', 'UnpackCleanupDisk=no')  # it is not unpacked again without the archive
    source = tmp_path / 'source'
    (source / 'Sample' / 'deep').mkdir(parents=True)
    names = ['film.mkv', 'Sample/s.mkv', 'Sample/deep/x.txt']
    for name in names:
        (source / name).write_bytes(os.urandom(1000))
    subprocess.run(['7z', 'a', '-mx0', str(tmp_path / 'm.7z'), '.'], cwd=source, check=True, stdout=subprocess.DEVNULL)
    CONTENTS['m.7z'] = (tmp_path / 'm.7z').read_bytes()
    try:
        nzbget.add('Again', [('m.7z', 1, 'ok')])
        nzbget.wait_for(lambda: nzbget.call('history'), 'It is not finished', 60)
    finally:
        del CONTENTS['m.7z']
    entry = nzbget.call('history')[0]
    assert entry['Status'] == 'SUCCESS/UNPACK'
    with open(os.path.join(entry['DestDir'], 'Sample', 's.mkv'), 'wb') as file:
        file.write(b'old')
    own = os.path.join(entry['DestDir'], 'Sample', 'subtitles.srt')
    with open(own, 'wb') as file:
        file.write(b'added by the user')

    nzbget.call('editqueue', 'HistoryProcess', '', [entry['NZBID']])
    nzbget.wait_for(lambda: not nzbget.call('history'), 'It does not start')
    nzbget.wait_for(lambda: nzbget.call('history'), 'It is not finished again', 60)
    entry = nzbget.call('history')[0]
    assert entry['Status'] == 'SUCCESS/UNPACK'
    found = {os.path.relpath(os.path.join(folder, name), entry['DestDir']).replace(os.sep, '/')
             for folder, _, files in os.walk(entry['DestDir']) for name in files}
    assert found == {*names, 'm.7z', 'Sample/subtitles.srt'}  # and no "_unpack"
    with open(os.path.join(entry['DestDir'], 'Sample', 's.mkv'), 'rb') as file:
        assert len(file.read()) == 1000  # from the archive again


def three_paused(nzbget, files=2):
    """Three downloads "One", "Two" and "Three". Returns the number of each one."""
    for name in ('One', 'Two', 'Three'):
        nzbget.add(name, [(f'{letter}.mkv', 3, 'ok') for letter in 'abcd'[:files]], paused=True)
    nzbget.wait_for(lambda: len(nzbget.call('listgroups')) == 3, 'They are not in the list')
    return {group['NZBName']: group['NZBID'] for group in nzbget.call('listgroups')}


def file_ids(nzbget, nzb_id):
    return [file['ID'] for file in nzbget.call('listfiles', 0, 0, nzb_id)]


def test_split_paused_files(nzbget):
    """The new download counted its paused files wrong. With one of two files it was never started again."""
    groups = three_paused(nzbget)
    assert nzbget.call('editqueue', 'FileSplit', 'Split', file_ids(nzbget, groups['One'])[:1])
    nzbget.call('editqueue', 'GroupResume', '', [group['NZBID'] for group in nzbget.call('listgroups')])
    nzbget.wait_for(lambda: not nzbget.call('listgroups'), 'They are not downloaded')
    assert {item['Name'] for item in nzbget.call('history')} == {'One', 'Two', 'Three', 'Split'}


def test_same_id_twice(nzbget):
    """The second one was an object that did not exist any more, so the program crashed."""
    groups = three_paused(nzbget)
    first = file_ids(nzbget, groups['One'])[0]
    assert nzbget.call('editqueue', 'FileSplit', 'Split', [first, first])
    nzbget.call('editqueue', 'GroupMerge', '', [groups['One'], groups['Two'], groups['Two']])
    assert {group['NZBName']: group['FileCount'] for group in nzbget.call('listgroups')} == {'One': 3, 'Three': 2, 'Split': 1}
    nzbget.call('editqueue', 'GroupFinalDelete', '', [groups['Three'], groups['Three']])
    assert {group['NZBName'] for group in nzbget.call('listgroups')} == {'One', 'Split'}


def test_split_files_of_two_downloads(nzbget):
    groups = three_paused(nzbget)
    files = [file_ids(nzbget, groups[name])[0] for name in ('One', 'Two')]
    assert not nzbget.call('editqueue', 'FileSplit', 'Split', files)  # crashed
    assert {group['NZBName']: group['FileCount'] for group in nzbget.call('listgroups')} == {'One': 2, 'Two': 2, 'Three': 2}


def test_result_of_merge_and_move(nzbget):
    groups = three_paused(nzbget)
    order = lambda: [group['NZBName'] for group in nzbget.call('listgroups')]
    assert not nzbget.call('editqueue', 'GroupMoveBefore', '99999', [groups['One']])  # it moved to the bottom
    assert order() == ['One', 'Two', 'Three']
    assert nzbget.call('editqueue', 'GroupMoveAfter', str(groups['Two']), [groups['One']])
    assert order() == ['Two', 'One', 'Three']
    assert nzbget.call('editqueue', 'GroupMerge', '', [groups['One'], groups['Two']])  # the answer was "false"
    assert order() == ['One', 'Three']


PASSWORD = 'a"b\\c<&>/ \t%s ü€😀'


@pytest.mark.parametrize('form', ['documented', 'short', 'flat', 'xml'])
def test_parameters_of_a_new_download(nzbget, form):
    """A password with any characters arrives as it is, whatever form the parameters have."""
    nzb = base64.b64encode(make_nzb([('movie.mkv', 1, 'ok')]).encode()).decode()
    fields = [{'Name': '*Unpack:Password', 'Value': PASSWORD}, {'Name': 'My "parameter"', 'Value': '1'}]
    parameters = {'documented': fields, 'xml': fields,
                  'short': [{field['Name']: field['Value']} for field in fields],
                  'flat': [text for field in fields for text in (field['Name'], field['Value'])]}[form]
    call = xmlrpc.client.ServerProxy(nzbget.url + 'xmlrpc').append if form == 'xml' else functools.partial(nzbget.call, 'append')
    assert call('Name ü.nzb', nzb, 'Müll', 0, False, True, '', 0, 'FORCE', parameters) > 0
    group, = nzbget.call('listgroups')
    assert (group['NZBName'], group['Category']) == ('Name ü', 'Müll')
    stored = {entry['Name']: entry['Value'] for entry in group['Parameters']}
    assert stored['*Unpack:Password'] == PASSWORD and stored['My "parameter"'] == '1'
    assert not {'Name', 'Value'} & set(stored)


def test_settings_with_special_characters(start_nzbget):
    """What the settings page loads and saves again must not change."""
    nzbget = start_nzbget('settings-characters')
    names = ['Müll "A" \\ <&>', '🎬 Filme €']
    settings = [{'Name': f'Category{number}.Name', 'Value': name} for number, name in enumerate(names, 1)]
    assert nzbget.call('saveconfig', nzbget.call('loadconfig') + settings)
    for _ in range(2):
        loaded = nzbget.call('loadconfig')
        found = [entry['Value'] for entry in loaded if entry['Name'] in ('Category1.Name', 'Category2.Name')]
        assert found[-2:] == names
        assert nzbget.call('saveconfig', loaded)


def test_high_speed_limit_does_not_overflow(nzbget):
    """In bytes it has to fit into an int. 4194304 KB/s became 0, which means no limit at all."""
    try:
        for rate, limit in ((1500, 1536000), (2097152, 2147482624), (3000000, 2147482624), (4194304, 2147482624)):
            assert nzbget.call('rate', rate)
            assert nzbget.call('status')['DownloadLimit'] == limit
    finally:
        nzbget.call('rate', 0)
