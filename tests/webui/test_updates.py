"""The question to GitHub, if there is something new. The answers of GitHub are made here."""

import json

import pytest

COMMIT = 'https://github.com/x/commit/'
EXE = 'f' * 40


def commit(sha, message):
    return {'sha': sha * 5, 'html_url': COMMIT + sha, 'commit': {'message': message, 'committer': {'date': '2026-12-25T08:00:00Z'}}}


class GitHub:
    """Answers instead of api.github.com and counts the questions."""

    def __init__(self, page, fork=(), official=(), exe=(1, 0), exe_sha=EXE, broken=False):
        self.fork, self.official, self.broken = list(fork), list(official), broken
        self.exe = exe  # commits that the newest exe has more and less than the running program
        self.exe_sha = exe_sha
        self.questions = []
        self.page = page
        page.route('https://api.github.com/**', self.answer)

    def all_questions(self):
        """Number of questions when no more come."""
        number = -1
        while number != len(self.questions):
            number = len(self.questions)
            self.page.wait_for_timeout(1000)
        return number

    def answer(self, route):
        url = route.request.url
        self.questions.append(url)
        if self.broken:
            route.fulfill(status=503, headers={'Access-Control-Allow-Origin': '*'})
            return
        if '/compare/' in url and self.exe_sha + '?' in url:
            answer = {'ahead_by': self.exe[0], 'behind_by': self.exe[1]}
        elif '/compare/' in url:
            answer = {'ahead_by': len(self.official if 'nzbgetcom:' in url else self.fork)}
        elif '/commits/' in url:
            answer = {'files': [{'filename': name} for name in FILES.get(url.rsplit('/', 1)[1], ['daemon/main/nzbget.cpp', 'docs/API.md'])]}
        elif '/commits?' in url:
            answer = self.official if '/nzbgetcom/' in url else self.fork
        elif url.endswith('/artifacts'):
            answer = {'artifacts': [{'id': 7, 'name': 'nzbget.exe', 'expired': False}]}
        else:
            answer = {'workflow_runs': [{'id': 5, 'head_sha': self.exe_sha,
                                         'head_commit': {'message': 'Merge pull request #131 from isarrider/x\n\nTitle'}}]}
        route.fulfill(status=200, content_type='application/json', headers={'Access-Control-Allow-Origin': '*'},
                      body=json.dumps(answer))


FORK = [commit('aaaaaaaa', 'Merge pull request #131 from isarrider/feature/x\n\nA <b>new</b> thing'),
        commit('bbbbbbbb', 'feat: a commit of it'),
        commit('cccccccc', 'Merge pull request #130 from isarrider/feature/y\n\nAnother one')]
DOCS = [commit('eeeeeeee', 'Merge pull request #133 from isarrider/docs/z\n\nMore text'),
        commit('99999999', 'Merge pull request #132 from isarrider/feature/ci\n\nNew workflow')]
FILES = {'eeeeeeee' * 5: ['FORK.md', 'docs/API.md'], '99999999' * 5: ['.github/workflows/tests.yml', 'tests/queue/queue.cmake', '.gitignore']}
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


def test_long_list(open_dialog, screenshot):
    """The list had its own scroll bar inside of the one of the window, and both were small."""
    many = [commit(f'{n:08x}', f'Merge pull request #{n} from isarrider/x\n\nfix: change number {n} with a title that is rather long') for n in range(60, 0, -1)]
    page, _ = open_dialog(fork=many, official=OFFICIAL)
    page.set_viewport_size({'width': 1280, 'height': 900})
    fits = 'e => e.scrollHeight <= e.clientHeight + 1'
    assert page.locator('.update-section ul').first.evaluate(fits)
    assert not page.locator('#UpdateDialog_Body').evaluate(fits)
    box = page.locator('#UpdateDialog').bounding_box()
    assert box['width'] >= 900 and box['height'] >= 750
    assert box['y'] >= 0 and box['y'] + box['height'] <= 900  # the button at the bottom can be reached
    screenshot(page, 'updates-long')


@pytest.mark.parametrize('exe', [(0, 19), (0, 0), (2, 1)], ids=['older', 'same', 'other branch'])
def test_exe_that_is_not_newer(open_dialog, screenshot, exe):
    """An older exe was offered, because it was only compared if it is another one."""
    page, _ = open_dialog(fork=FORK, exe=exe)
    fork = page.locator('.update-section').first
    assert fork.locator('li').count() == 2
    assert fork.locator('.btn').count() == 0
    assert fork.locator('.update-no-exe a').get_attribute('href').endswith('/actions/workflows/windows.yml')
    screenshot(page, 'updates-no-exe')


def test_only_documentation_and_tests(nzbget, open_dialog, screenshot):
    """The program would be the same, so it is not outdated."""
    before = len(messages(nzbget))
    page, github = open_dialog(fork=DOCS)
    fork = page.locator('.update-section').first
    assert page.locator('#UpdateHint.update-hint--none').is_visible()
    assert fork.locator('.update-none').inner_text() == 'You have the newest version.'
    assert '#133, #132' in fork.locator('.update-others').inner_text()
    assert fork.locator('li').count() == fork.locator('a').count() == 0
    nzbget.wait_for(lambda: len(messages(nzbget)) > before, 'It is not in the messages')
    assert 'this version: nothing new' in messages(nzbget)[-1]
    screenshot(page, 'updates-only-docs')
    # The content of a change stays the same: not asked for again.
    asked = [url for url in github.questions if '/commits/' in url]
    page.locator('#UpdateDialog_Again').click()
    page.locator('#UpdateDialog_Transmit').wait_for(state='visible')
    page.locator('#UpdateDialog_Transmit').wait_for(state='hidden')
    assert [url for url in github.questions if '/commits/' in url] == asked and len(asked) == 2


@pytest.mark.parametrize('exe_sha, offered', [(DOCS[0]['sha'], False), (FORK[0]['sha'], True)], ids=['only documentation', 'program'])
def test_exe_without_changes_of_the_program(open_dialog, exe_sha, offered):
    """The newest exe is newer, but perhaps it was built before the first change of the program."""
    changes = [*FORK, *DOCS]
    for age, entry in enumerate(changes):  # the newest first
        entry['commit']['committer']['date'] = f'2026-12-25T{20 - age:02}:00:00Z'
    page, _ = open_dialog(fork=changes, exe_sha=exe_sha)
    fork = page.locator('.update-section').first
    assert fork.locator('li').count() == 2
    assert (fork.locator('.btn').count() == 1) == offered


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
    number = github.all_questions()
    page.reload()
    page.locator('#UpdateHint').wait_for()
    assert github.all_questions() == number  # the answer is still in the browser


def test_switched_off(nzbget, open_window):
    page = open_window(nzbget, wait=False)
    github = GitHub(page)
    page.reload()
    page.wait_for_function("$('#DownloadsTab').is(':visible')")
    assert not github.questions
    assert not page.locator('#UpdateHint').is_visible()
