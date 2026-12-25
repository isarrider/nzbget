"""Checks of the files, without a browser."""

import json
import os
import re
import xml.etree.ElementTree as ElementTree

import pytest

from nzbget import SOURCE_DIR

WEB_DIR = os.path.join(SOURCE_DIR, 'webui')


def read(name):
    with open(os.path.join(WEB_DIR, name), encoding='utf-8') as file:
        return file.read()


def files(ending):
    return sorted(name for name in os.listdir(WEB_DIR) if name.endswith(ending))


def test_all_used_texts_exist():
    texts = json.loads(read('locales.source.json'))
    used = set(re.findall(r'data-i18n(?:-html|-title|-placeholder|-value)?="([^"]+)"', read('index.html')))
    for name in files('.js'):
        # only names that are completely in the source, not those that are put together
        used |= set(re.findall(r"I18n\.translate\('([a-z0-9_]+)'\s*[,)]", read(name)))
    assert sorted(key for key in used if key not in texts) == []


@pytest.mark.parametrize('name', files('.css'))
def test_brackets_of_style_sheets(name):
    css = re.sub(r'/\*.*?\*/', '', read(name), flags=re.S)
    assert css.count('{') == css.count('}')


def color_table(selector):
    css = re.sub(r'/\*.*?\*/', '', read('colors.css'), flags=re.S)
    return set(re.findall(r'--([\w-]+):', re.search(r'(?m)^' + re.escape(selector) + r' \{([^}]*)\}', css)[1]))


def test_colors_of_the_themes():
    # What only the dark table has would be missing in the light theme, and is mostly a wrong name.
    for light, dark in ((':root', '.dark-theme'), ('.modern', '.modern.dark-theme')):
        assert sorted(color_table(dark) - color_table(light)) == []

    text = ''.join(read(name) for name in files('.css') + files('.js') + ['index.html'])
    known = set(re.findall(r'--([\w-]+)[\'"]?\s*[:,]', text))
    assert sorted(set(re.findall(r'var\(--([\w-]+)\)', text)) - known) == []
    assert sorted((color_table(':root') | color_table('.modern')) - set(re.findall(r'var\(--([\w-]+)', text))) == []


def test_used_images_exist():
    text = read('index.html') + ''.join(read(name) for name in files('.css') + files('.js'))
    images = set(re.findall(r'''["'(](?:\./)?(img/[\w./-]+\.(?:svg|png|ico))''', text))
    assert len(images) > 20
    assert sorted(image for image in images if not os.path.exists(os.path.join(WEB_DIR, image))) == []


def test_images_are_valid():
    for folder, _, names in os.walk(os.path.join(WEB_DIR, 'img')):
        for name in names:
            if name.endswith('.svg'):
                ElementTree.parse(os.path.join(folder, name))
