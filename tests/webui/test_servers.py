"""Changes of the news servers while something is loading."""


def test_server_switched_on_while_loading(start_nzbget, news):
    """The articles that are loading at that moment are finished and must not be loaded a second time."""
    nzbget = start_nzbget('switched-on', 'Server2.Host=127.0.0.1', f'Server2.Port={news.port}', 'Server2.Connections=4', 'Server2.Active=no',
                          'Server2.Encryption=no')
    nzbget.add('Loading', [('switched.mkv', 60, 'drip')])
    nzbget.wait_for(lambda: nzbget.call('status')['DownloadedSizeLo'] > 1000000, 'It is not loading')
    nzbget.call('editserver', 2, True)
    nzbget.wait_for(lambda: nzbget.call('history'), 'Not finished', seconds=60)
    entry, = nzbget.call('history')
    assert (entry['Status'], entry['SuccessArticles'], entry['FailedArticles']) == ('SUCCESS/HEALTH', 60, 0)
    assert {server['ServerID'] for server in entry['ServerStats']} == {1, 2}
    requests = [count for message_id, count in news.requests.items() if 'switched.mkv' in message_id]
    assert requests == [1] * 60


def test_retention(start_nzbget, news):
    """Articles that are older than the server keeps them are not asked for there. The ones of the tests are three days old."""
    nzbget = start_nzbget('retention', 'Server1.Retention=2', 'Server2.Host=127.0.0.1', f'Server2.Port={news.port}', 'Server2.Connections=4',
                          'Server2.Level=1', 'Server2.Encryption=no', 'Server2.Retention=4')
    nzbget.add('Old', [('old.mkv', 10, 'ok')])
    nzbget.wait_for(lambda: nzbget.call('history'), 'Not finished')
    entry, = nzbget.call('history')
    assert [(server['ServerID'], server['SuccessArticles'], server['FailedArticles']) for server in entry['ServerStats']] == [(2, 10, 0)]
    assert entry['Status'] == 'SUCCESS/HEALTH'


def test_older_than_all_servers(start_nzbget, news):
    """Nobody has the articles anymore, so they fail at once."""
    nzbget = start_nzbget('too-old', 'Server1.Retention=2')
    nzbget.add('Too old', [('tooold.mkv', 10, 'ok')])
    nzbget.wait_for(lambda: nzbget.call('history'), 'Not finished')
    entry, = nzbget.call('history')
    assert (entry['SuccessArticles'], entry['FailedArticles']) == (0, 10)
    assert not any('tooold.mkv' in message_id for message_id in news.requests)
