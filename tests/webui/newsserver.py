"""Small news server for the tests of the web-interface.

The message-id says what is sent: "<kind>-<file>-<part>-<parts>@test". The kinds are:
  ok      the article
  slow    the article, but it takes a second, so that a download can be watched
  drip    the article in small pieces, so that it takes a second to load; the server also thinks before it
  missing "430 no such article"
  late    the article, but only after "released" of the server was set
Nothing is read from the disk, the content of an article is made from its number. Other content is in CONTENTS.
"""

import collections
import socketserver
import threading
import time
import zlib

PART_SIZE = 100 * 1000
CONTENTS = {}  # {name: content} of files that have only one part


def content(parts):
    """The content of a file with this number of parts."""
    return b''.join(bytes([60 + part % 100]) * PART_SIZE for part in range(1, parts + 1))


def real_article(name, data):
    """A file with any content in one article."""
    encoded = bytearray()
    for start in range(0, len(data), 128):
        for byte in data[start:start + 128]:
            byte = (byte + 42) % 256
            encoded += bytes([61, (byte + 64) % 256]) if byte in b'\0\n\r=.' else bytes([byte])
        encoded += b'\r\n'
    return (
        f'=ybegin part=1 total=1 line=128 size={len(data)} name={name}\r\n=ypart begin=1 end={len(data)}\r\n'
    ).encode() + encoded + f'=yend size={len(data)} part=1 pcrc32={zlib.crc32(data):08x}\r\n.\r\n'.encode()


def article(name, part, parts):
    """One yEnc encoded part of a file: always the same byte, one that needs no escaping."""
    data = bytes([60 + part % 100]) * PART_SIZE
    begin = (part - 1) * PART_SIZE
    encoded = bytes([data[0] + 42])
    lines, rest = divmod(PART_SIZE, 128)
    return (
        f'=ybegin part={part} total={parts} line=128 size={PART_SIZE * parts} name={name}\r\n'
        f'=ypart begin={begin + 1} end={begin + PART_SIZE}\r\n'
    ).encode() + (encoded * 128 + b'\r\n') * lines + (encoded * rest + b'\r\n' if rest else b'') + (
        f'=yend size={PART_SIZE} part={part} pcrc32={zlib.crc32(data):08x}\r\n.\r\n'
    ).encode()


class Connection(socketserver.StreamRequestHandler):
    def handle(self):
        try:
            self.answer(b'200 ready')
            while line := self.rfile.readline():
                command, _, parameter = line.decode('latin1').strip().partition(' ')
                command = command.upper()
                if command in ('BODY', 'ARTICLE'):
                    self.send_article(parameter.strip('<>'))
                elif command == 'AUTHINFO':
                    self.answer(b'381 password' if parameter.upper().startswith('USER') else b'281 ok')
                elif command == 'QUIT':
                    self.answer(b'205 bye')
                    return
                else:
                    self.answer(b'500 unknown command')
        except OSError:
            pass  # NZBGet has closed the connection

    def answer(self, line):
        self.wfile.write(line + b'\r\n')

    def send_article(self, message_id):
        kind, name, part, parts = message_id.split('@')[0].split('-')
        self.server.requests[message_id] += 1
        if kind == 'missing':
            self.answer(b'430 no such article')
            return
        if kind == 'slow':
            time.sleep(1)
        if kind == 'late':
            self.server.released.wait(60)
        if kind == 'drip':
            time.sleep(0.3)
        self.answer(b'222 0 <' + message_id.encode() + b'>')
        if kind == 'drip':
            data = article(name, int(part), int(parts))
            for start in range(0, len(data), 10000):
                self.wfile.write(data[start:start + 10000])
                time.sleep(0.1)
            return
        self.wfile.write(real_article(name, CONTENTS[name]) if name in CONTENTS else article(name, int(part), int(parts)))


class NewsServer(socketserver.ThreadingTCPServer):
    allow_reuse_address = True
    daemon_threads = True

    def __init__(self):
        super().__init__(('127.0.0.1', 0), Connection)
        self.port = self.server_address[1]
        self.released = threading.Event()
        self.requests = collections.Counter()  # how often each article was asked for
        threading.Thread(target=self.serve_forever, daemon=True).start()
