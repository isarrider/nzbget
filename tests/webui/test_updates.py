"""The question to GitHub, if there is something new. The answers of GitHub are made here."""

import json

import pytest

COMMIT = 'https://github.com/x/commit/'
EXE = 'f' * 40


def commit(sha, message):
    return {'sha': sha * 5, 'html_url': COMMIT + sha, 'commit': {'message': message, 'committer': {'date': '2026-12-25T08:00:00Z'}}}


class GitHub:
    """Answers instead of api.github.com and counts the questions."""

    def __init__(self, page, fork=(), official=(), exe=(1, 0), broken=False):
        self.fork, self.official, self.broken = list(fork), list(official), broken
        self.exe = exe  # commits that the newest exe has more and less than the running program
        self.questions = []
        page.route('https://api.github.com/**', self.answer)

    def answer(self, route):
        url = route.request.url
        self.questions.append(url)
        if self.broken:
            route.fulfill(status=503, headers={'Access-Control-Allow-Origin': '*'})
            return
        if '/compare/' in url and EXE in url:
            answer = {'ahead_by': self.exe[0], 'behind_by': self.exe[1]}
        elif '/compare/' in url:
            answer = {'ahead_by': len(self.official if 'nzbgetcom:' in url else self.fork)}
        elif '/commits?' in url:
            answer = self.official if '/nzbgetcom/' in url else self.fork
        elif url.endswith('/artifacts'):
            answer = {'artifacts': [{'id': 7, 'name': 'nzbget.exe', 'expired': False}]}
        else:
            answer = {'workflow_runs': [{'id': 5, 'head_sha': EXE,
                                         'head_commit': {'message': 'Merge pull request #131 from isarrider/x\n\nTitle'}}]}
        route.fulfill(status=200, content_type='application/json', headers={'Access-Control-Allow-Origin': '*'},
                      body=json.dumps(answer))


FORK = [commit('aaaaaaaa', 'Merge pull request #131 from isarrider/feature/x\n\nA <b>new</b> thing'),
        commit('bbbbbbbb', 'feat: a commit of it'),
        commit('cccccccc', 'Merge pull request #130 from isarrider/feature/y\n\nAnother one')]
OFFICIAL = [commit('dddddddd', 'fix(queue): something (#1200)\n\nmore')]


@pytest.fixture
def open_dialog(nzbget, open_window):
    def open_it(**answers):
        page = open_window(nzbget)
        # The program of the tests was perhaps built without git, or from another branch.
        page.evaluate("""() => { const option = Options.option.bind(Options);
            Options.option = name => name === 'Build' ? '#118, 2026-12-25, 9452b2a4' : option(name); }""")
        github = GitHub(page, **answers)
        page.evaluate('Updates.show()')
        page.locator('#UpdateDialog_Transmit').wait_for(state='hidden')
        return page, github
    return open_it


def test_something_new(open_dialog, screenshot):
    page, _ = open_dialog(fork=FORK, official=OFFICIAL)
    fork, official = page.locator('.update-section').all()
    assert fork.locator('li').count() == 2  # the pull requests, not their commits
    assert 'A <b>new</b> thing' in fork.inner_text()
    assert official.locator('li a').inner_text() == '#1200'
    assert fork.locator('.btn').get_attribute('href') == 'https://github.com/isarrider/nzbget/actions/runs/5/artifacts/7'
    assert page.locator('#UpdateHint.update-hint--fork').is_visible()
    screenshot(page, 'updates')


@pytest.mark.parametrize('exe', [(0, 19), (0, 0), (2, 1)], ids=['older', 'same', 'other branch'])
def test_exe_that_is_not_newer(open_dialog, screenshot, exe):
    """An older exe was offered, because it was only compared if it is another one."""
    page, _ = open_dialog(fork=FORK, exe=exe)
    fork = page.locator('.update-section').first
    assert fork.locator('li').count() == 2
    assert fork.locator('.btn').count() == 0
    assert fork.locator('.update-no-exe a').get_attribute('href').endswith('/actions/workflows/windows.yml')
    screenshot(page, 'updates-no-exe')


def test_only_the_official_one_is_new(open_dialog):
    page, _ = open_dialog(official=OFFICIAL)
    assert page.locator('#UpdateHint.update-hint--official').is_visible()


def messages(nzbget):
    return [message['Text'] for message in nzbget.call('log', 0, 1000) if message['Text'].startswith('Update check: ')]


def test_nothing_new(nzbget, open_dialog, screenshot):
    """The symbol also tells that there is nothing new, and when that was."""
    before = len(messages(nzbget))
    page, _ = open_dialog()
    assert page.locator('.update-none').count() == 2
    hint = page.locator('#UpdateHint.update-hint--none')
    assert hint.is_visible()
    assert ':' in page.locator('#UpdateHint_Time').inner_text()
    assert 'You have the newest version.' in hint.get_attribute('title')
    assert 'Checked: ' in hint.get_attribute('title')
    nzbget.wait_for(lambda: len(messages(nzbget)) > before, 'It is not in the messages')
    assert messages(nzbget)[before:] == ['Update check: this version: nothing new, official NZBGet: nothing new']
    page.evaluate("$('#UpdateDialog').modal('hide')")
    page.locator('.modal-backdrop').wait_for(state='detached')
    screenshot(page, 'updates-hint')


def test_no_answer(nzbget, open_dialog):
    before = len(messages(nzbget))
    page, github = open_dialog(broken=True)
    assert page.locator('#UpdateDialog .failure-message').is_visible()
    assert page.locator('#UpdateHint.update-hint--failed').is_visible()
    nzbget.wait_for(lambda: len(messages(nzbget)) > before, 'It is not in the messages')
    assert messages(nzbget)[before:] == ['Update check: GitHub does not answer']
    page.evaluate('Updates.show()')  # the second time in a row is not written
    page.locator('#UpdateDialog_Transmit').wait_for(state='hidden')
    assert len(messages(nzbget)) == before + 1
    github.broken = False
    page.locator('#UpdateDialog_Again').click()
    page.locator('.update-section').first.wait_for()
    assert page.locator('#UpdateDialog .failure-message').count() == 0


def test_by_itself_but_not_each_time(start_nzbget, open_window):
    page = open_window(start_nzbget('updates', 'UpdateCheck=stable'), wait=False)
    github = GitHub(page, fork=FORK, official=OFFICIAL)
    page.reload()
    page.locator('#UpdateHint').wait_for()
    number = len(github.questions)
    page.reload()
    page.locator('#UpdateHint').wait_for()
    assert len(github.questions) == number  # the answer is still in the browser


def test_switched_off(nzbget, open_window):
    page = open_window(nzbget, wait=False)
    github = GitHub(page)
    page.reload()
    page.wait_for_function("$('#DownloadsTab').is(':visible')")
    assert not github.questions
    assert not page.locator('#UpdateHint').is_visible()
