"""The network speed test pauses the downloads while it is running."""


def test_paused_downloads_stay_paused(nzbget):
    """The test cannot reach its servers here, but the state has to be the same as before in any case."""
    for paused in (True, False):
        nzbget.call('pausedownload' if paused else 'resumedownload')
        try:
            nzbget.call('testnetworkspeed')
        except KeyError:
            pass  # an error instead of a result
        assert nzbget.call('status')['DownloadPaused'] == paused
