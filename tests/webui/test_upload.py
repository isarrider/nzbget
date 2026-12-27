"""Dialog to add files and addresses."""

import pytest

from nzbget import make_nzb


@pytest.fixture
def add_dialog(nzbget, open_window, tmp_path):
    """The dialog with the names of files; the program does not take "bad", as if the disk was full. All alerts are in
    "page.alerts"."""
    def open_it(*names):
        page = open_window(nzbget)
        page.alerts = []
        page.on('dialog', lambda dialog: (page.alerts.append(dialog.message), dialog.accept()))
        files = []
        for name in names:
            files.append(tmp_path / f'{name}.nzb')
            files[-1].write_text(make_nzb([(f'{name}.mkv', 3, 'ok')]))
        page.route('**/jsonrpc', lambda route: route.fulfill(json={'result': 0, 'error': None})
                   if '"bad.nzb"' in (route.request.post_data or '') else route.continue_())
        page.evaluate('Upload.addClick()')
        page.locator('#AddDialog_Submit').wait_for()
        page.locator('#AddDialog_Paused').check()
        page.locator('#AddDialog_Input').set_input_files(files)
        return page
    return open_it


def submit(page):
    """Returns the visible symbols of the files."""
    number = len(page.alerts)
    page.locator('#AddDialog_Submit').click()
    for _ in range(50):
        page.wait_for_timeout(100)
        if len(page.alerts) > number or not page.locator('#AddDialog').is_visible():
            break
    page.wait_for_timeout(300)
    return page.evaluate('''[...document.querySelectorAll('#AddDialog_Files table')].map(row =>
        [...row.querySelectorAll('i')].filter(icon => !icon.classList.contains('hide')).map(icon => /--(\\w+)/.exec(icon.className)[1]).join())''')


def test_all_good(add_dialog, nzbget):
    page = add_dialog('First', 'Second')
    submit(page)
    assert not page.alerts and not page.locator('#AddDialog').is_visible()
    assert nzbget.names() == ['First', 'Second']


def test_again_after_a_bad_file(add_dialog, nzbget):
    """The second attempt stopped with an error, and the address was added twice."""
    page = add_dialog('First', 'bad', 'Second')
    page.locator('#AddDialog_URL').fill('http://127.0.0.1:1/address.nzb')
    for attempt in range(2):
        assert submit(page) == ['success', 'error', 'success']
        assert len(page.alerts) == attempt + 1
        assert page.locator('#AddDialog_URL').input_value() == ''
        assert sorted(nzbget.names()) == ['127.0.0.1/address.nzb', 'First', 'Second'], attempt
