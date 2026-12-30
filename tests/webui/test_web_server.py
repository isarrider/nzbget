"""Without a browser: requests that are sent byte by byte, because a normal client does not send them like this."""

import base64
import socket

import pytest

LOGIN = 'Authorization: Basic ' + base64.b64encode(b'me:secret').decode()


@pytest.fixture(scope='module')
def secured(start_nzbget):
    return start_nzbget('web-server', 'ControlUsername=me', 'ControlPassword=secret')


def ask(nzbget, first_line, *headers, body=''):
    """The answer of the server. An error if there is none after five seconds."""
    with socket.create_connection(('127.0.0.1', nzbget.port), timeout=5) as connection:
        connection.sendall('\r\n'.join((first_line, 'Host: test', *headers, '', body)).encode())
        answer = b''
        while b'\r\n\r\n' not in answer:
            data = connection.recv(65536)
            if not data:
                break
            answer += data
        return answer.decode()


def test_login_with_many_cookies(secured):
    """Browsers send the cookies of all services on the same address, also of those with another port."""
    answer = ask(secured, 'GET /jsonrpc/version HTTP/1.1', LOGIN)
    token = answer.split('Auth-Token=')[1].split(';')[0]
    assert len(token) > 20
    assert ask(secured, 'GET /jsonrpc/version HTTP/1.1', 'Cookie: Auth-Token=wrong').startswith('HTTP/1.1 401')
    # Each length, so that the end of the internal buffer is at each place of the line once
    for size in (0, 500, *range(900, 1100), 5000, 7900):
        for cookies in (f'other={"x" * size}; Auth-Token={token}', f'other={"x" * size}; Auth-Token={token}; last=1'):
            assert ask(secured, 'GET /jsonrpc/version HTTP/1.1', f'Cookie: {cookies}').startswith('HTTP/1.1 200'), size
    assert ask(secured, 'GET /jsonrpc/version HTTP/1.1', f'Cookie: other={"x" * 9000}').startswith('HTTP/1.1 431')


def test_rest_of_a_long_header(secured):
    """The rest of a line that is too long is not a header of its own."""
    fill = 'x' * (8191 - len('X-Test: '))
    assert ask(secured, 'GET /jsonrpc/version HTTP/1.1', f'X-Test: {fill}{LOGIN}').startswith('HTTP/1.1 401')
    assert ask(secured, 'GET /jsonrpc/version HTTP/1.1', f'X-Test: {fill}xyz', LOGIN).startswith('HTTP/1.1 200')


@pytest.mark.parametrize('header, body', [('Content-Length: 0', ''), ('Transfer-Encoding: chunked', '2\r\n{}\r\n0\r\n\r\n')])
def test_post_without_content(secured, header, body):
    """The client gets an answer and does not wait until its time limit."""
    answer = ask(secured, 'POST /jsonrpc HTTP/1.1', LOGIN, 'Connection: keep-alive', header, body=body)
    assert answer.startswith('HTTP/1.1 400') and 'Connection: close' in answer


@pytest.mark.parametrize('size', [8200, 100000])
def test_long_address(secured, size):
    """The connection was closed without an answer, so the client only saw a lost connection."""
    answer = ask(secured, f'GET /jsonrpc/version?{"x" * size} HTTP/1.1', LOGIN)
    assert answer.startswith('HTTP/1.1 414') and 'Connection: close' in answer
    assert ask(secured, f'GET /jsonrpc/version?{"x" * 7900} HTTP/1.1', LOGIN).startswith('HTTP/1.1 200')


def test_large_nzb_file(nzbget):
    """The list of files of a download of about 100 GB. It is sent as base64, so it gets a third longer."""
    segments = ''.join(f'<segment bytes="739000" number="{n}">part{n}of140000.AbCdEfGhIjKlMnOpQrStUvWx@powerpost2000AA.local</segment>\n'
                       for n in range(1, 140001))
    nzb = ('<?xml version="1.0" encoding="UTF-8"?>\n<nzb xmlns="http://www.newzbin.com/DTD/2003/nzb"><file poster="a" date="1700000000" '
           f'subject="&quot;large.mkv&quot; yEnc (1/140000)"><groups><group>a.b</group></groups><segments>{segments}</segments></file></nzb>')
    content = base64.b64encode(nzb.encode()).decode()
    assert len(content) > 16 * 1024 * 1024
    assert nzbget.call('append', 'large.nzb', content, '', 0, False, True, '', 0, 'SCORE', []) > 0
    nzbget.call('editqueue', 'GroupFinalDelete', '', [group['NZBID'] for group in nzbget.call('listgroups') if group['NZBName'] == 'large'])
