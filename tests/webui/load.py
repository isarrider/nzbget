"""Many things at the same time: downloads, questions of the API, changes and reloads.

For a program that was built with -DUSE_SANITIZERS=thread or address,undefined. These builds report mistakes that otherwise
only show now and then, but they have to happen first. The weekly checks run it, see docs/WEEKLY_CHECKS.md.

    python3 tests/webui/load.py build/nzbget 300
"""

import collections
import random
import re
import sys
import tempfile
import threading
import time

import par2
from newsserver import CONTENTS, NewsServer, content
from nzbget import NZBGet

class Load:
    def __init__(self, nzbget, seconds):
        self.nzbget = nzbget
        self.end = time.time() + seconds
        self.answers = 0
        self.failed = collections.Counter()

    def repeat(self, action):
        while time.time() < self.end:
            try:
                action()
            except Exception as error:  # expected during a reload
                self.failed[type(error).__name__] += 1
                time.sleep(0.1)

    def call(self, method, *parameters):
        result = self.nzbget.call(method, *parameters)
        self.answers += 1
        return result

    def add(self):
        number = random.randrange(10 ** 6)
        kinds = ['ok', 'ok', 'ok', 'slow', 'missing']
        files = [(f'a{number}x{index}.r0{index}', random.randint(1, 30), random.choice(kinds)) for index in range(4)]
        # With a par2-file the articles are compared while they are loading, and repair files are resumed.
        if number % 2:
            CONTENTS[f'a{number}.par2'] = par2.index_file({name: content(parts) for name, parts, _ in files}, 40000)
            files += [(f'a{number}.par2', 1, 'ok'), (f'a{number}.vol00+20.par2', 20, 'ok'), (f'a{number}.vol20+40.par2', 40, 'ok')]
        self.nzbget.add(f'N{number}', files)
        time.sleep(0.3)

    def read(self):
        groups = self.call('listgroups')
        for method in ('status', 'history', 'servervolumes', 'certificates', 'sysinfo', 'systemhealth', 'postqueue'):
            self.call(method)
        for group in groups[:3]:
            for method in ('fileparts', 'completedfiles', 'repairinfo'):
                self.call(method, group['NZBID'])
            self.call('listfiles', 0, 0, group['NZBID'])
        self.call('log', 0, 50)
        # Each question is a thread. After tens of thousands of them the checker loses track and reports things that are right.
        time.sleep(0.5)

    def change(self):
        if groups := self.call('listgroups'):
            command, value = random.choice([
                ('GroupPause', ''), ('GroupResume', ''), ('GroupMoveTop', ''), ('GroupMoveOffset', '-2'),
                ('GroupSetPriority', '100'), ('GroupSetPriority', '0'), ('GroupParkDelete', ''), ('GroupFinalDelete', ''),
                ('GroupPauseExtraPars', '')])
            self.call('editqueue', command, value, [random.choice(groups)['NZBID']])
        what = random.random()
        if what < 0.1:
            self.call('pausedownload')
            time.sleep(0.2)
            self.call('resumedownload')
        elif what < 0.2:
            self.call('rate', random.choice([0, 2000]))
        elif what < 0.3 and (history := self.call('history')):
            command = random.choice(['HistoryRedownload', 'HistoryDelete', 'HistoryReturn'])
            self.call('editqueue', command, '', [random.choice(history)['NZBID']])
        time.sleep(0.1)


def own_function(stack):
    """First function in a stack that is not from the standard library."""
    for name in re.findall(r'#\d+ (.*)', stack):
        if not re.match(r'(?:\w[\w<>, *:]* )?(?:std::|__gnu|<null>)', name):
            return re.sub(r'\(.*', '', name)
    return '?'


def reports(output):
    """All reports of the checkers: {title: whole text}. The same place often comes several times."""
    found = {}
    for text in re.findall(r'WARNING: ThreadSanitizer.*?SUMMARY[^\n]*', output, re.S):
        stacks = text.split('\n\n')
        # current and earlier access
        sides = [own_function(stack) for stack in stacks[:2]]
        found[' / '.join(sides)] = text
    for text in re.findall(r'ERROR: AddressSanitizer.*?SUMMARY[^\n]*|[^\n]*runtime error:[^\n]*', output, re.S):
        found[text.split('\n')[0]] = text
    return found


def main(program, seconds):
    folder = tempfile.mkdtemp(prefix='nzbget-load.')
    options = ['Server1.Connections=10', 'ParCheck=force', 'ArticleCache=50', 'DirectWrite=yes']
    nzbget = NZBGet(program, folder, NewsServer().port, options)
    load = Load(nzbget, seconds)
    threads = [threading.Thread(target=load.repeat, args=(action,)) for action in (load.add, load.read, load.read, load.change)]
    for thread in threads:
        thread.start()
    for _ in range(2):
        time.sleep(seconds / 3)
        nzbget.wait_for(lambda: nzbget.call('reload'), 'It does not reload', 120)
    for thread in threads:
        thread.join()
    # With the checkers everything is slow, also the end.
    nzbget.wait_for(lambda: nzbget.call('version'), 'It does not answer any more', 120)
    done = len(nzbget.call('history'))
    nzbget.call('shutdown')
    nzbget.process.wait(180)

    with open(f'{folder}/output.txt', encoding='utf-8', errors='replace') as file:
        found = reports(file.read())
    print(f'{load.answers} answers, {done} downloads in the history, failed during a reload: {dict(load.failed)}')
    for title, text in found.items():
        print(f'\n===== {title}\n{text}')
    print(f'\n{len(found)} reports, output: {folder}')
    assert load.answers > 100 and done, 'Almost nothing has happened, so this says nothing'
    return 1 if found else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1], float(sys.argv[2])))
