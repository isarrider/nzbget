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
