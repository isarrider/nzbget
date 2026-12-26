"""Without a browser: the category from the NZB file."""

import base64
import json

import pytest

from nzbget import make_nzb

MANIFEST = {
    'main': 'main.py', 'homepage': '', 'version': '1.0', 'author': 'Test', 'license': 'GNU', 'about': 'Test', 'queueEvents': '',
    'taskTime': '', 'description': [], 'requirements': [], 'options': [], 'commands': [],
}
NZB = make_nzb([('category.bin', 1, 'ok')]).replace('<file ', '<head><meta type="category">Movies</meta></head><file ', 1)
CONTENT = base64.b64encode(NZB.encode()).decode()


@pytest.fixture
def scripts(tmp_path):
    """"Global" is on by default, but not for the category "Movies". "Other" is always off."""
    for name, kind, code in (('Global', 'POST-PROCESSING', ''), ('Other', 'POST-PROCESSING', ''),
                             ('Scan', 'SCAN', 'print("[NZB] CATEGORY=Series"); print("[NZB] NZBPR_Other:=yes")')):
        (tmp_path / name).mkdir()
        (tmp_path / name / 'manifest.json').write_text(json.dumps(MANIFEST | {'name': name, 'displayName': name, 'kind': kind}))
        (tmp_path / name / 'main.py').write_text(code)
    return str(tmp_path)


def add(nzbget, parameters=()):
    number = nzbget.call('append', 'Category.nzb', CONTENT, '', 0, False, True, '', 0, 'FORCE', True, [dict([one]) for one in parameters])
    group = next(group for group in nzbget.call('listgroups') if group['NZBID'] == number)
    return group['Category'], {one['Name']: one['Value'] for one in group['Parameters']}


def test_options_of_the_category(start_nzbget, scripts):
    """Unpack=no of the category had no effect, and the parameters of the call were lost."""
    nzbget = start_nzbget('auto', f'ScriptDir={scripts}', 'Extensions=Global', 'Category1.Unpack=no', 'Category1.Extensions=Other')
    assert add(nzbget) == ('Movies', {'*Unpack:': 'no', 'Other:': 'yes'})
    assert add(nzbget, [('Global:', 'yes'), ('Other:', 'no'), ('*Unpack:', 'yes')]) == (
        'Movies', {'*Unpack:': 'yes', 'Global:': 'yes', 'Other:': 'no'})


def test_category_of_a_script(start_nzbget, scripts):
    """The category in the file replaced it, and the parameters of the script were lost."""
    nzbget = start_nzbget('scan', f'ScriptDir={scripts}', 'Extensions=Scan')
    assert add(nzbget) == ('Series', {'*Unpack:': 'yes', 'Other:': 'yes'})
