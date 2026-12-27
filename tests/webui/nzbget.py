"""Starts NZBGet for the tests and talks to its API."""

import base64
import html
import http.client
import json
import os
import re
import socket
import subprocess
import time
import urllib.request

from newsserver import CONTENTS, PART_SIZE

SOURCE_DIR = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

def free_port():
    with socket.socket() as s:
        s.bind(('127.0.0.1', 0))
        return s.getsockname()[1]


def make_nzb(files):
    """"files" is a list of (name, number of parts, kind of the articles), see newsserver.py. With a list of kinds each part
    has its own."""
    nzb = '<?xml version="1.0" encoding="UTF-8"?><nzb xmlns="http://www.newzbin.com/DTD/2003/nzb">'
    for name, parts, kind in files:
        nzb += (f'<file poster="test" date="{int(time.time()) - 86400 * 3}" subject="&quot;{html.escape(name)}&quot; yEnc (1/{parts})">'
                '<groups><group>alt.binaries.test</group></groups><segments>')
        size = 103 * max(PART_SIZE, len(CONTENTS.get(name, b''))) // 100
        for part in range(1, parts + 1):
            nzb += f'<segment bytes="{size}" number="{part}">{kind if isinstance(kind, str) else kind[part - 1]}-{html.escape(name)}-{part}-{parts}@test</segment>'
        nzb += '</segments></file>'
    return nzb + '</nzb>'


def fixed_answer(page, method, result, first=None):
    """The page gets this answer from the API, "None" for no answer at all. With "first" only if it is the first parameter.
    Not with "page.route", because Playwright does not show the text of a request in WebKit."""
    page.evaluate("""([method, result, first]) => {
        const call = RPC.call;
        RPC.call = function(name, params, done) {
            if (name !== method || (first !== null && params[0] !== first)) return call.apply(this, arguments);
            if (result !== null) setTimeout(() => done(result));
        };
    }""", [method, result, first])


class NZBGet:
    def __init__(self, binary, folder, news_port, options=(), web_dir=None):
        self.folder = str(folder)
        self.port = free_port()
        self.url = f'http://127.0.0.1:{self.port}/'
        login = dict(option.split('=', 1) for option in options if option.startswith('Control'))
        self.login = base64.b64encode(f"{login.get('ControlUsername')}:{login.get('ControlPassword')}".encode()).decode()
        settings = [
            f'MainDir={self.folder}', 'ControlIP=127.0.0.1', f'ControlPort={self.port}', 'ControlPassword=', 'OutputMode=log',
            'Server1.Host=127.0.0.1', f'Server1.Port={news_port}', 'Server1.Encryption=no', 'Server1.Connections=4',
            'Server1.Username=', 'Server1.Password=', 'HealthCheck=none', 'DiskSpace=0', 'DetailTarget=both', 'UpdateCheck=none',
        ]
        if web_dir:  # only for a program without the built-in web-interface
            settings += [f'WebDir={web_dir}', f'ConfigTemplate={SOURCE_DIR}/nzbget.conf']
        settings += options
        self.config = os.path.join(self.folder, 'nzbget.conf')
        # Everything is in the configuration file and not in the command line, so the settings page can be tested too.
        with open(os.path.join(SOURCE_DIR, 'nzbget.conf'), encoding='utf-8') as template:
            text = template.read()
        for setting in settings:
            # In the place of the old line: other options use the value of MainDir, and only see it if it is above them.
            name = re.escape(setting.split('=')[0])
            text, found = re.subn(rf'(?m)^{name}=.*$', lambda _: setting, text, count=1)
            if not found:  # e.g. the second news server is only there as a comment
                text, found = re.subn(rf'(?m)^#{name}=.*$', lambda _: setting, text, count=1)
            if not found and re.match(r'(?:Server|Task|Feed|Category)\d+\.', setting):  # there can be any number of them
                text, found = f'{text.rstrip()}\n{setting}\n', True
            assert found, f'There is no option for "{setting}"'
        with open(self.config, 'w', encoding='utf-8') as file:
            file.write(text)
        self.log = open(os.path.join(self.folder, 'output.txt'), 'w', encoding='utf-8')
        self.process = subprocess.Popen([binary, '-c', self.config, '-s'], stdout=self.log, stderr=subprocess.STDOUT)
        self.wait_for(lambda: self.call('version'), 'NZBGet does not answer')

    def call(self, method, *params):
        request = urllib.request.Request(self.url + 'jsonrpc', json.dumps({'method': method, 'params': params}).encode(),
                                         {'Content-Type': 'application/json', 'Authorization': 'Basic ' + self.login})
        with urllib.request.urlopen(request, timeout=10) as answer:
            return json.load(answer)['result']

    def wait_for(self, condition, message, seconds=30):
        end = time.time() + seconds
        while time.time() < end:
            if self.process.poll() is not None:
                raise AssertionError(f'NZBGet has stopped with code {self.process.returncode}, see {self.folder}/output.txt')
            try:
                if result := condition():
                    return result
            except (OSError, http.client.HTTPException):
                pass
            time.sleep(0.2)
        raise AssertionError(message)

    def add(self, name, files, paused=False):
        nzb = base64.b64encode(make_nzb(files).encode()).decode()
        number = self.call('append', name + '.nzb', nzb, '', 0, False, paused, '', 0, 'FORCE', [])
        assert number > 0, f'{name} was not added'
        return number

    def reload(self):
        """Returns when it runs again. The old one still answers for a moment, but does not add anything."""
        before = time.time() - self.call('status')['UpTimeSec']
        self.wait_for(lambda: time.time() - before > 3, 'The time stands still')  # to see the difference below
        self.call('reload')
        self.wait_for(lambda: self.call('status')['UpTimeSec'] < time.time() - before - 1.5, 'It does not start again')

    def names(self):
        return [group['NZBName'] for group in self.call('listgroups')]

    def clear(self):
        """Back to an empty list and history, not paused, no speed limit."""
        self.call('rate', 0)
        self.call('scheduleresume', 0)
        for what in ('pausedownload', 'pausepost', 'pausescan'):
            self.call(what)
        self.wait_for(self.delete_all, 'The list does not become empty')
        for what in ('resumedownload', 'resumepost', 'resumescan'):
            self.call(what)

    def delete_all(self):
        """True as soon as the list and the history are empty. A download can get into post-processing at any time, then only
        PostDelete stops it, and the rest works in the next round."""
        for method, commands in (('listgroups', ('PostDelete', 'GroupFinalDelete')), ('history', ('HistoryFinalDelete',))):
            if ids := [entry['NZBID'] for entry in self.call(method)]:
                for command in commands:
                    self.call('editqueue', command, '', ids)
        return not self.call('listgroups') and not self.call('history')

    def stop(self):
        if self.process.poll() is None:
            try:
                self.call('shutdown')
                self.process.wait(20)
            except (OSError, subprocess.TimeoutExpired):
                self.process.kill()
        self.log.close()
