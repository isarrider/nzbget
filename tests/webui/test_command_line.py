"""Without a browser: commands for a running NZBGet and the text interface."""

import os
import subprocess
import time

import pytest


@pytest.mark.parametrize('length', [31, 32])
def test_long_password(start_nzbget, length):
    """The requests have space for 31 characters. The message did not say what is wrong."""
    nzbget = start_nzbget(f'password-{length}', 'ControlUsername=me', 'ControlPassword=' + 'x' * length)
    answer = subprocess.run([nzbget.process.args[0], '-c', nzbget.config, '-L'], capture_output=True, text=True, timeout=20).stdout
    assert ('has more than 31 characters' in answer) == (length > 31)
    assert ('server returned' in answer or 'Queue List' in answer or 'No files' in answer or 'Download' in answer) == (length <= 31), answer


@pytest.mark.parametrize('columns', [80, 8, 1, 600])
def test_text_interface(nzbget, columns):
    """The whole program ended if the window had 8 columns, or more than 512."""
    pty = pytest.importorskip('pty')
    import fcntl
    import struct
    import termios

    screen, terminal = pty.openpty()
    fcntl.ioctl(terminal, termios.TIOCSWINSZ, struct.pack('HHHH', 24, columns, 0, 0))
    # In the remote mode it is the same interface, but without an own queue.
    program = subprocess.Popen([nzbget.process.args[0], '-c', nzbget.config, '-C', '-o', 'OutputMode=curses'],
                               stdin=terminal, stdout=terminal, stderr=terminal, env={**os.environ, 'TERM': 'xterm'})
    os.close(terminal)
    os.set_blocking(screen, False)
    output = b''
    end = time.time() + 3
    while time.time() < end and program.poll() is None:
        try:
            output += os.read(screen, 65536)
        except BlockingIOError:
            time.sleep(0.05)
    stopped = program.poll()
    program.kill()
    program.wait()
    os.close(screen)
    assert stopped is None and output
