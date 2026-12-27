"""Without a browser: RSS feeds."""

import http.server
import threading
import time
from concurrent.futures import ThreadPoolExecutor

import pytest


@pytest.fixture
def address():
    class Handler(http.server.BaseHTTPRequestHandler):
        def do_GET(self):
            items = ''.join(f'<item><title>Item {i}</title><link>{url}/{i}.nzb</link></item>' for i in range(1000))
            image = '<image><title>Logo</title></image>'  # it can be after the items
            data = f'<?xml version="1.0"?><rss version="2.0"><channel><title>x</title>{items}{image}</channel></rss>'.encode()
            self.send_response(200)
            self.send_header('Content-Length', str(len(data)))
            self.end_headers()
            for start in range(0, len(data), 10000):
                self.wfile.write(data[start:start + 10000])
                time.sleep(.01)

        def log_message(self, *args):
            pass

    server = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Handler)
    url = f'http://127.0.0.1:{server.server_port}'
    threading.Thread(target=server.serve_forever, daemon=True).start()
    yield url
    server.shutdown()


def test_previews_at_the_same_time(start_nzbget, address):
    """All of them wrote into the same file. And the title of the image became the title of the last item."""
    nzbget = start_nzbget('feeds', 'Feed1.Name=feed', f'Feed1.URL={address}/feed', 'Feed1.Interval=0')
    with ThreadPoolExecutor(5) as pool:
        previews = list(pool.map(lambda _: nzbget.call('viewfeed', 1, False), range(5)))
    for preview in previews:
        assert [item['Title'] for item in preview] == [f'Item {number}' for number in range(1000)]


def test_preview_with_every_signature(start_nzbget, address):
    """Older programs do not send the last parameters. They are optional."""
    nzbget = start_nzbget('feed-signatures')
    old = ('feed', f'{address}/feed', 'Item 7*', False, '', 0, False, 0, 'x')
    current = (0, 'feed', f'{address}/feed', 'Item 7*', False, False, '', 0, 15, '', False, 0, 'x')
    for parameters in (old, current, (*current, 'Auto')):
        for _ in range(5):
            preview = nzbget.call('previewfeed', *parameters)
            assert len(preview) == 111 and all(item['Title'].startswith('Item 7') for item in preview)
