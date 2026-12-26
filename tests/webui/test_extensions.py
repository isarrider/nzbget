"""Without a browser: updating an extension."""

import http.server
import io
import json
import os
import threading
import zipfile

import pytest

MANIFEST = {
    'main': 'main.py', 'name': 'Example', 'homepage': '', 'kind': 'POST-PROCESSING', 'displayName': 'Example', 'version': '1.0',
    'author': 'Test', 'license': 'GNU', 'about': 'Test', 'queueEvents': '', 'taskTime': '', 'description': [], 'requirements': [],
    'options': [], 'commands': [],
}


def files(version):
    return {'Example/manifest.json': json.dumps(MANIFEST | {'version': version}), 'Example/main.py': f'print("{version}")'}


@pytest.fixture(scope='module')
def address():
    data = io.BytesIO()
    with zipfile.ZipFile(data, 'w') as archive:
        for name, content in files('2.0').items():
            archive.writestr(name, content)

    class Handler(http.server.BaseHTTPRequestHandler):
        def do_GET(self):
            answer = data.getvalue() if self.path == '/good.zip' else b'<html>Not found</html>'
            self.send_response(200)
            self.send_header('Content-Length', str(len(answer)))
            self.end_headers()
            self.wfile.write(answer)

        def log_message(self, *args):
            pass

    server = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    yield f'http://127.0.0.1:{server.server_port}'
    server.shutdown()


def test_update_that_fails_keeps_the_old_version(start_nzbget, tmp_path, address):
    """The old version was deleted before the new one was unpacked. After a broken download the extension was gone."""
    for name, content in files('1.0').items():
        path = tmp_path / name
        path.parent.mkdir(exist_ok=True)
        path.write_text(content)
    nzbget = start_nzbget('extensions', f'ScriptDir={tmp_path}')
    version = lambda: [extension['Version'] for extension in nzbget.call('loadextensions', True)]
    assert version() == ['1.0']

    with pytest.raises(Exception):
        nzbget.call('updateextension', address + '/broken.zip', 'Example')
    assert version() == ['1.0']
    assert sorted(os.listdir(tmp_path / 'Example')) == ['main.py', 'manifest.json']

    assert nzbget.call('updateextension', address + '/good.zip', 'Example')
    assert version() == ['2.0']
    assert [name for name in os.listdir(tmp_path) if 'Example' in name] == ['Example']
