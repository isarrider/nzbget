"""Windows, menus, tabs and parts that fold in (widgets.js)."""


def opened(page):
    return page.evaluate("$('.modal:visible').map(function() { return this.id }).get()")


def test_escape_closes_the_window_on_top(nzbget, open_window):
    page = open_window(nzbget)
    page.evaluate("""() => {
        window.seen = [];
        $('.modal').on('show shown hide hidden', function(e) { seen.push(e.type + ' ' + e.target.id) });
    }""")
    page.locator('#DownloadsTab').get_by_text('Add', exact=True).first.click()
    page.locator('#AddDialog').wait_for()
    page.locator('#AddDialog a[data-toggle=modal]').click()
    page.locator('#AddDialogHelp').wait_for()
    assert opened(page) == ['AddDialog', 'AddDialogHelp'] or opened(page) == ['AddDialogHelp', 'AddDialog']
    assert page.locator('.modal-backdrop').count() == 2

    page.keyboard.press('Escape')
    assert opened(page) == ['AddDialog']
    assert page.locator('body.modal-open').count() == 1
    page.keyboard.press('Escape')
    assert opened(page) == []
    assert page.locator('.modal-backdrop').count() == 0
    assert page.locator('body.modal-open').count() == 0
    assert page.evaluate('seen') == [
        'show AddDialog', 'shown AddDialog', 'show AddDialogHelp', 'shown AddDialogHelp',
        'hide AddDialogHelp', 'hidden AddDialogHelp', 'hide AddDialog', 'hidden AddDialog']
    page.keyboard.press('Escape')  # nothing is open


def test_click_beside_the_window(nzbget, open_window):
    page = open_window(nzbget)
    # A window to enter something stays open, so nothing is lost by a click beside it. A help is closed by it.
    for window, options, stays in (('AddDialog', "{backdrop: 'static'}", True), ('AddDialogHelp', '', False)):
        page.evaluate(f"$('#{window}').modal({options})")
        page.mouse.click(5, 400)
        assert opened(page) == ([window] if stays else [])
        page.evaluate(f"$('#{window}').modal('hide')")
        page.evaluate(f"$('#{window}').modal('hide')")  # twice does nothing
        assert opened(page) == []


def test_menus(nzbget, open_window):
    page = open_window(nzbget)
    menu, control = page.locator('#HeaderSettingsMenu'), page.locator('#ControlPanel')
    page.locator('#HeaderSettingsButton').click()
    menu.wait_for()
    page.locator('#PlayCaretButton').click()  # another menu closes the first one
    control.wait_for()
    assert not menu.is_visible()
    control.click(position={'x': 8, 'y': 8})  # a click into the panel keeps it open
    assert control.is_visible()
    page.locator('#PlayCaretButton').click()  # the button closes it as well
    assert not control.is_visible()
    page.locator('#HeaderSettingsButton').click()
    menu.wait_for()
    page.mouse.click(600, 650)
    assert not menu.is_visible()
    page.evaluate("$('#HeaderSettingsButton').prop('disabled', true).trigger('click')")
    assert not menu.is_visible()


def test_pages_are_changed_at_once(nzbget, open_window):
    page = open_window(nzbget)
    # Fast clicks in a row: only the last page may stay, and it has to be visible completely.
    page.evaluate("for (const name of ['History', 'Messages', 'Statistics', 'Downloads', 'History']) $('#' + name + 'TabLink').click()")
    assert page.evaluate("$('.tab-pane.active').filter('#DownloadsTab, #HistoryTab, #MessagesTab, #StatisticsTab, #ConfigTab').map(function() { return this.id }).get()") == ['HistoryTab']
    assert page.locator('#Navbar li.active').count() == 1
    page.wait_for_function("getComputedStyle($('#HistoryTab')[0]).opacity === '1'")


def test_folded_parts(nzbget, open_window):
    page = open_window(nzbget)
    page.evaluate("""$('#DownloadsTab').prepend('<div id="group">' + ['one', 'two'].map(id =>
        '<div><span data-toggle="collapse" data-parent="#group" href="#' + id + '">open ' + id + '</span><div id="' + id +
        '" class="collapse"><div style="height: 80px">text</div></div></div>').join('') + '</div>')""")
    height = "([id, height]) => document.getElementById(id).offsetHeight === height && !document.getElementById(id).style.height"
    page.get_by_text('open one').click()
    page.wait_for_function(height, arg=['one', 80])
    page.get_by_text('open two').click()  # folds in the other one
    page.wait_for_function(height, arg=['two', 80])
    page.wait_for_function(height, arg=['one', 0])
    page.get_by_text('open two').click()
    page.wait_for_function(height, arg=['two', 0])
