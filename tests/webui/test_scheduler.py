"""Without a browser: tasks of the scheduler."""


def test_names_that_start_with_a_number(start_nzbget):
    """The server "2nd choice" was taken for the server with the ID 2, which was switched off instead."""
    options = [f'Server{server}.{option}' for server, name in ((2, 'other'), (3, '2nd choice'), (4, 'last'))
               for option in (f'Name={name}', 'Host=127.0.0.1', 'Port=1', 'Level=5', 'Connections=1', 'Active=yes')]
    nzbget = start_nzbget('scheduler', *options, 'Task1.Time=*', 'Task1.Command=DeactivateServer', 'Task1.Param=2nd choice, 4',
                          'Task2.Time=*', 'Task2.Command=DownloadRate', 'Task2.Param=500')
    active = lambda: {server['ID']: server['Active'] for server in nzbget.call('status')['NewsServers'] if server['ID'] > 1}
    nzbget.wait_for(lambda: not all(active().values()), 'No server is switched off')
    assert active() == {2: True, 3: False, 4: False}
    assert any('setting download rate to 500 KB/s' in message['Text'] for message in nzbget.call('log', 0, 1000))
