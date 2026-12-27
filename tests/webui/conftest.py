"""Tests of the web-interface: a real NZBGet with a small news server, used through a real browser. See docs/WEBUI_TESTING.md"""

import json
import os
import re
import shutil

import pytest
from playwright.sync_api import sync_playwright

from newsserver import NewsServer
from nzbget import NZBGet, SOURCE_DIR

DESKTOP = (1300, 850)
PHONE = (400, 850)


def pytest_addoption(parser):
    parser.addoption('--nzbget', default=os.path.join(SOURCE_DIR, 'build', 'nzbget'), help='program to test')
    parser.addoption('--web-dir', help='folder "webui", for a program that was built with EMBED_WEBUI=OFF')
    parser.addoption('--browser', default='chromium', choices=['chromium', 'firefox', 'webkit'])
    parser.addoption('--browser-path', help='browser to use instead of the one from "playwright install"')
    parser.addoption('--output', default=os.path.join(SOURCE_DIR, 'build', 'webui-test'), help='folder for screenshots, configuration and output of NZBGet')


@pytest.fixture(scope='session')
def output(request):
    # With several tests at the same time (option -n) each process has its own folder.
    folder = os.path.join(os.path.abspath(request.config.getoption('--output')), os.environ.get('PYTEST_XDIST_WORKER', ''))
    shutil.rmtree(folder, ignore_errors=True)
    os.makedirs(os.path.join(folder, 'screenshots'))
    return folder


@pytest.fixture(scope='session')
def news():
    return NewsServer()


@pytest.fixture(scope='session')
def start_nzbget(request, output, news):
    """Function that starts a further NZBGet with other options."""
    started = []

    def start(name, *options):
        folder = os.path.join(output, name)
        os.makedirs(folder)
        started.append(NZBGet(request.config.getoption('--nzbget'), folder, news.port, options, request.config.getoption('--web-dir')))
        return started[-1]

    yield start
    for nzbget in started:
        nzbget.stop()


@pytest.fixture(scope='session')
def shared_nzbget(start_nzbget):
    return start_nzbget('main')


@pytest.fixture
def nzbget(shared_nzbget):
    """The NZBGet for all tests, with an empty list and history."""
    shared_nzbget.clear()
    return shared_nzbget


@pytest.fixture(scope='session')
def browser(request):
    with sync_playwright() as playwright:
        kind = getattr(playwright, request.config.getoption('--browser'))
        browser = kind.launch(executable_path=request.config.getoption('--browser-path'))
        yield browser
        browser.close()


class Window:
    """A page of the web-interface that notices errors by itself."""

    def __init__(self, browser, url, size, settings):
        self.context = browser.new_context(viewport={'width': size[0], 'height': size[1]}, locale='en-US',
                                           reduced_motion='reduce', has_touch=size == PHONE)
        # Settings of the menu at the top right. Without a saved value the page uses its own default.
        self.context.add_init_script(f'''
            if (!sessionStorage.getItem('TestSettings')) {{
                sessionStorage.setItem('TestSettings', '1');
                for (const [name, value] of Object.entries({json.dumps(settings)})) localStorage.setItem(name, value);
            }}''')
        # Never ask the real GitHub, its answer changes with each merge. A test can give own answers with page.route().
        self.context.route('https://api.github.com/**', lambda route: route.fulfill(
            status=503, headers={'Access-Control-Allow-Origin': '*'}))
        self.page = self.context.new_page()
        self.errors = []
        self.page.on('pageerror', self.check_script)
        self.page.on('response', self.check_response)
        self.page.on('requestfailed', self.check_request)
        self.page.goto(url)

    def check_script(self, error):
        # WebKit reports requests that were running when the page was closed or loaded again like this.
        if 'due to access control checks' not in str(error):
            self.errors.append(f'Error in the script: {error}')

    def check_response(self, response):
        # 401: before the login. Errors of GitHub are part of a test.
        if response.status >= 400 and response.status != 401 and not response.url.startswith('https://api.github.com/'):
            self.errors.append(f'{response.status} for {response.url}')

    def check_request(self, request):
        # Requests that were running when the page was closed or loaded again are no error.
        # Nor are the ones without an answer while a test starts NZBGet again: it sets "page.restarting".
        if not re.search('abort|cancel', request.failure or '', re.I) and not getattr(self.page, 'restarting', False):
            self.errors.append(f'{request.failure} for {request.url}')

    def ready(self):
        self.page.wait_for_function("window.$ && $('#DownloadsTab').is(':visible') && !$('#FirstUpdateInfo').is(':visible')")
        return self


@pytest.fixture
def open_window(browser, request, output):
    """Function that opens the web-interface in a new window. All windows are checked for errors after the test."""
    windows = []

    def open_it(nzbget, size=DESKTOP, wait=True, **settings):
        window = Window(browser, nzbget.url, size, {'RefreshInterval': '1', **settings})
        windows.append(window)
        if wait:
            window.ready()
        return window.page

    yield open_it

    errors = [error for window in windows for error in window.errors]
    failed = getattr(request.node, 'failed', False) or errors
    for index, window in enumerate(windows):
        if failed:
            name = re.sub(r'\W+', '-', request.node.name)
            window.page.screenshot(path=os.path.join(output, 'screenshots', f'FAILED-{name}-{index}.png'))
        window.context.close()
    assert not errors, '\n'.join(errors)


@pytest.fixture
def screenshot(output, request):
    """Function that saves a picture of the page, to look at it after the tests."""
    def save(page, name):
        page.screenshot(path=os.path.join(output, 'screenshots', f'{name}.png'))
    return save


@pytest.hookimpl(hookwrapper=True)
def pytest_runtest_makereport(item, call):
    outcome = yield
    if call.when == 'call' and outcome.get_result().failed:
        item.failed = True
