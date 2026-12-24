"""Small news server for the tests of the web-interface.

The message-id says what is sent: "<kind>-<file>-<part>-<parts>@test". The kinds are:
  ok      the article
  slow    the article, but it takes a second, so that a download can be watched
  missing "430 no such article"
Nothing is read from the disk, the content of an article is made from its number.
"""

import socketserver
import threading
import time
import zlib

PART_SIZE = 100 * 1000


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
        if kind == 'missing':
            self.answer(b'430 no such article')
            return
        if kind == 'slow':
            time.sleep(1)
        self.answer(b'222 0 <' + message_id.encode() + b'>')
        self.wfile.write(article(name, int(part), int(parts)))


class NewsServer(socketserver.ThreadingTCPServer):
    allow_reuse_address = True
    daemon_threads = True

    def __init__(self):
        super().__init__(('127.0.0.1', 0), Connection)
        self.port = self.server_address[1]
        threading.Thread(target=self.serve_forever, daemon=True).start()
