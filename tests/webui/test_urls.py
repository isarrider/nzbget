"""Without a browser: NZB files from a URL."""

import base64
import http.server
import io
import threading
import zipfile

import pytest

from nzbget import make_nzb


def archive(*names, bad=()):
    data = io.BytesIO()
    with zipfile.ZipFile(data, 'w') as file:
        for name in names:
            file.writestr(name + '.nzb', 'no nzb' if name in bad else make_nzb([(name + '.bin', 2, 'ok')]))
    return data.getvalue()


SAME = make_nzb([('same.bin', 2, 'late')]).encode()  # it stays in the queue
FILES = {
    '/several.zip': archive('one', 'two', 'three'),
    '/mixed.zip': archive('first', 'second', 'third', bad=('first',)),
    '/broken.zip': archive('broken', bad=('broken',)),
    '/same1.nzb': SAME, '/same2.nzb': SAME,
    '/speed.nzb': make_nzb([('speed.bin', 5, 'ok')]).encode(),
}
REDIRECTS = {
    'complete': 'http://HOST/speed.nzb',
    'path': '/speed.nzb',
    'relative': 'speed.nzb',
    'host': '//HOST/speed.nzb',
    'parameter': '/speed.nzb?from=http://HOST/',
    'only-parameter': '?from=http://HOST/',
    'fragment': '/speed.nzb#top',
}
REDIRECTED = ('/redirect/relative/speed.nzb', '/speed.nzb?from=http://HOST/', '/redirect/only-parameter/file.nzb?from=http://HOST/')


@pytest.fixture(scope='module')
def address():
    class Handler(http.server.BaseHTTPRequestHandler):
        def do_GET(self):
            if self.path.startswith('/redirect/') and self.path.endswith('/file.nzb'):  # to one of REDIRECTS
                self.send_response(302)
                self.send_header('Location', REDIRECTS[self.path.split('/')[2]].replace('HOST', url.split('//')[1]))
                self.end_headers()
                return
            data = FILES['/speed.nzb'] if self.path.replace(self.headers['Host'], 'HOST') in REDIRECTED else FILES.get(self.path)
            if self.path == '/feed':
                items = ''.join(f'<item><title>Same {i}</title><link>{url}/same{i}.nzb</link></item>' for i in (1, 2))
                data = f'<?xml version="1.0"?><rss version="2.0"><channel><title>x</title>{items}</channel></rss>'.encode()
            self.send_response(200)
            self.send_header('Content-Length', str(len(data)))
            self.end_headers()
            self.wfile.write(data)

        def log_message(self, *args):
            pass

    server = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Handler)
    url = f'http://127.0.0.1:{server.server_port}'
    threading.Thread(target=server.serve_forever, daemon=True).start()
    yield url
    server.shutdown()


def entries(nzbget):
    return ([group['NZBName'] for group in nzbget.call('listgroups') if group['Kind'] == 'NZB'],
            [(entry['Name'].split('/')[-1], entry['Status']) for entry in nzbget.call('history')])


@pytest.mark.parametrize('file, queue, failed', [
    ('several.zip', {'one', 'two', 'three'}, set()),
    ('mixed.zip', {'second', 'third'}, {'first'}),
    ('broken.zip', set(), {'broken.zip'}),  # the URL itself, because nothing is left of it
])
def test_archive(nzbget, address, file, queue, failed):
    """The first good file takes the place of the URL in the queue, but the others need its properties too."""
    nzbget.call('append', '', f'{address}/{file}', '', 0, False, True, '', 0, 'FORCE', [])
    nzbget.wait_for(lambda: not [group for group in nzbget.call('listgroups') if group['Kind'] == 'URL'], 'The URL is still there')
    added, history = entries(nzbget)
    assert set(added) == queue
    # A bad file before the first good one is only in the messages. The order of the files depends on the file system.
    assert set(history) <= {(name, 'FAILURE/SCAN') for name in failed}
    assert added or history


def test_duplicate_from_feed(start_nzbget, news, address):
    """It is skipped without an entry in the history."""
    news.released.clear()  # so that the first one stays in the queue
    nzbget = start_nzbget('feed', 'Feed1.Name=feed', f'Feed1.URL={address}/feed', 'Feed1.Interval=60', 'Feed1.Backlog=no', 'UrlForce=yes')
    nzbget.wait_for(lambda: any('Skipping duplicate' in entry['Text'] for entry in nzbget.call('log', 0, 1000)), 'No duplicate')
    queue, history = entries(nzbget)
    assert len(queue) == 1 and not history


def test_speed_test_without_history(start_nzbget, address):
    """The download was used after it was deleted, because it is not kept in the history."""
    nzbget = start_nzbget('speed', 'KeepHistory=0')
    for number in range(3):
        assert nzbget.call('testserverspeed', address + '/speed.nzb', 1)
        done = lambda: sum('Successfully downloaded speed/speed.bin [5/5]' in message['Text'] for message in nzbget.call('log', 0, 1000))
        nzbget.wait_for(lambda: done() == number + 1 and not nzbget.call('listgroups'), 'Not finished')
    assert nzbget.call('history') == []


def test_bad_files_without_history(start_nzbget):
    """The same for a file that is not an NZB file and for a duplicate."""
    nzbget = start_nzbget('bad', 'KeepHistory=0')
    for number in range(20):
        for name, content in ((f'bad{number}', b'<nzb>'), ('same', SAME)):
            nzbget.call('append', f'{name}.nzb', base64.b64encode(content).decode(), '', 0, False, True, 'same', 0, 'SCORE', [])
    assert nzbget.names() == ['same'] and nzbget.call('history') == []


@pytest.mark.parametrize('kind', REDIRECTS)
def test_redirect(nzbget, address, kind):
    """To another host without the protocol, or with a parameter that is an address itself."""
    nzbget.call('append', '', f'{address}/redirect/{kind}/file.nzb', '', 0, False, True, '', 0, 'FORCE', [])
    nzbget.wait_for(lambda: not [group for group in nzbget.call('listgroups') if group['Kind'] == 'URL'], 'The URL is still there')
    assert entries(nzbget) == (['file'], [])
