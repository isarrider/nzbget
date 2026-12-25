/*!
 * This file is part of nzbget. See <https://nzbget.com>.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

/*
 * Is there something new? Two questions to the public API of GitHub, asked directly by the browser and without a login:
 *   - what was merged into the branch "develop" of this fork since the commit this program was built from,
 *   - which commits of the official NZBGet are not in this fork yet.
 *
 * Changes of the fork that are only documentation, tests or workflows do not count: the program would be the same.
 *
 * With the option "UpdateCheck" this happens by itself every few hours. A symbol in the top bar tells the result and the time
 * of the last check, no window opens. Each check is also written into the messages. The answer is kept in the browser,
 * because GitHub allows only 60 questions per hour.
 */

/*** UPDATES *********************************************************/

var Updates = (new function($)
{
	'use strict';

	var API = 'https://api.github.com/repos/';
	var FORK = 'isarrider/nzbget';
	var OFFICIAL = 'nzbgetcom/nzbget';
	var BRANCH = 'develop';
	var EXE = 'nzbget.exe';
	var MAX_AGE_MS = 3 * 60 * 60 * 1000;
	var TIMER_MS = 10 * 60 * 1000;
	var MAX_COMMITS = 100; // in one answer of GitHub
	var MAX_LOOKUPS = 20; // changes whose files are asked for in one check
	// Files that are not part of the program. Everything else counts, also what is not known here.
	var NOT_IN_PROGRAM = /^(docs|tests|docker|\.github)\/|^[^\/]+\.md$|^\.[^\/]+$/;

	var $Hint;
	var $HintTime;
	var $Dialog;
	var $Body;
	var $Again;
	var $Transmit;
	var busy = false;
	var failed = false;
	var triedAt = 0; // time of the last check that did not work
	var on = false; // by itself
	// What is new: {build, time, fork: {count, changes, others}, official: {count, changes}, exe}. "changes" are {name, text, time,
	// url, sha}, "others" are changes of the fork that are not in the program.
	var news = null;

	this.init = function()
	{
		$Hint = $('#UpdateHint');
		$HintTime = $('#UpdateHint_Time');
		$Dialog = $('#UpdateDialog');
		$Body = $('#UpdateDialog_Body');
		$Again = $('#UpdateDialog_Again');
		$Transmit = $('#UpdateDialog_Transmit');

		$Hint.click(this.show);
		$Again.click(function(e)
		{
			e.preventDefault();
			load();
		});
	}

	// Called once, when the options are known.
	this.start = function()
	{
		if (Options.option('UpdateCheck') === 'none')
		{
			return;
		}
		on = true;
		loadIfOld();
		setInterval(loadIfOld, TIMER_MS); // the page often stays open for days
	}

	this.show = function()
	{
		redraw();
		$Dialog.modal({backdrop: true});
		load();
	}

	// Another window of the same browser may have asked since then.
	function readNews()
	{
		try
		{
			var saved = JSON.parse(UISettings.read('Updates', 'null'));
			// Otherwise another program is running since then.
			if (saved && saved.build === Options.option('Build') && (!news || saved.time > news.time))
			{
				news = saved;
				failed = false;
			}
		}
		catch (e)
		{
			// nothing useful was saved
		}
	}

	function loadIfOld()
	{
		readNews();
		redrawHint();
		if (!news || Date.now() - news.time > MAX_AGE_MS)
		{
			load();
		}
	}

	function load()
	{
		if (busy)
		{
			return;
		}
		var failedBefore = failed;
		busy = true;
		failed = false;
		redraw();
		redrawHint();
		var build = Options.option('Build') || '';
		var commit = (/[0-9a-f]{7,}$/.exec(build) || [''])[0]; // "#118, 2026-12-25, 9452b2a4"
		Promise.all([loadFork(commit), loadOfficial(), loadExe(commit)])
			.then(function(answers)
			{
				news = {build: Options.option('Build'), time: Date.now(), fork: answers[0], official: answers[1],
					exe: usefulExe(answers[2], answers[0])};
				UISettings.write('Updates', JSON.stringify(news));
				log('INFO', 'this version: ' + logText(news.fork) + ', official NZBGet: ' + logText(news.official));
			})
			.catch(function()
			{
				failed = true;
				triedAt = Date.now();
				if (!failedBefore) // it is tried again every few minutes
				{
					log('WARNING', 'GitHub does not answer');
				}
			})
			.then(function()
			{
				busy = false;
				redrawHint();
				redraw();
			});
	}

	// Like all messages of the program these are always in English.
	function log(kind, text)
	{
		RPC.call('writelog', [kind, 'Update check: ' + text], function() {}, function() {});
	}

	function logText(part)
	{
		return !part ? 'unknown, it was not built on GitHub' : part.count === 0 ? 'nothing new' :
			part.count + (part.count === 1 ? ' change' : ' changes') + ' available';
	}

	function get(path)
	{
		return fetch(API + path).then(function(response)
		{
			if (!response.ok)
			{
				var error = new Error(response.status);
				error.status = response.status;
				throw error;
			}
			return response.json();
		});
	}

	// Number of commits that "to" has and "from" does not. The first page also has all changed files, which can be several
	// megabytes. The second one does not have them, but the same number.
	function count(from, to)
	{
		return get(FORK + '/compare/' + from + '...' + to + '?per_page=1&page=2').then(function(answer) { return answer.ahead_by; });
	}

	function loadCommits(repository, number)
	{
		return number === 0 ? Promise.resolve([]) :
			get(repository + '/commits?sha=' + BRANCH + '&per_page=' + Math.min(number, MAX_COMMITS));
	}

	function change(commit, name, text)
	{
		return {name: name, text: text, time: Date.parse(commit.commit.committer.date) / 1000, url: commit.html_url, sha: commit.sha};
	}

	// Sorts the changes into those of the program and the others. What a change contains never changes, so it is only asked for
	// once. A change counts as long as nothing is known about it.
	function sortChanges(changes)
	{
		var known = {};
		if (news && news.fork)
		{
			news.fork.changes.forEach(function(entry) { known[entry.sha] = entry.checked; });
			(news.fork.others || []).forEach(function(entry) { known[entry.sha] = 'other'; });
		}
		var lookups = 0;
		return Promise.all(changes.map(function(entry)
			{
				entry.checked = known[entry.sha];
				if (entry.checked || ++lookups > MAX_LOOKUPS)
				{
					return null;
				}
				return get(FORK + '/commits/' + entry.sha)
					.then(function(answer)
					{
						entry.checked = answer.files.every(function(file) { return NOT_IN_PROGRAM.test(file.filename); }) ? 'other' : 'program';
					})
					.catch(function() {}); // asked again next time
			}))
			.then(function()
			{
				var isOther = function(entry) { return entry.checked === 'other'; };
				return {
					changes: changes.filter(function(entry) { return !isOther(entry); }),
					others: changes.filter(isOther)
				};
			});
	}

	// A newer exe that only has changes outside of the program would be the same again.
	function usefulExe(exe, fork)
	{
		var all = exe && fork ? fork.changes.concat(fork.others) : [];
		var last = all.filter(function(entry) { return entry.sha === exe.sha; })[0];
		return !last || fork.changes.some(function(entry) { return entry.time <= last.time; }) ? exe : null;
	}

	// Each change of the fork is a pull request, its title is in the text of the merge.
	function loadFork(commit)
	{
		if (!commit)
		{
			return Promise.resolve(null); // built without git
		}
		return count(commit, BRANCH)
			.then(function(number)
			{
				return loadCommits(FORK, number).then(function(commits)
				{
					var changes = [];
					commits.forEach(function(entry)
					{
						var merge = /^Merge pull request (#\d+) from \S+\s+(.+)/.exec(entry.commit.message);
						if (merge)
						{
							changes.push(change(entry, merge[1], merge[2]));
						}
					});
					return sortChanges(changes).then(function(sorted)
					{
						return {count: changes.length > 0 ? sorted.changes.length : number, changes: sorted.changes, others: sorted.others};
					});
				});
			})
			.catch(function(error)
			{
				if (error.status === 404)
				{
					return null; // the commit is not on GitHub, somebody has built it on the own computer
				}
				throw error;
			});
	}

	function loadOfficial()
	{
		return count(BRANCH, OFFICIAL.split('/')[0] + ':' + BRANCH).then(function(number)
		{
			return loadCommits(OFFICIAL, number).then(function(commits)
			{
				return {count: number, changes: commits.map(function(entry)
				{
					var parts = /^(.*?)(?: \((#\d+)\))?$/.exec(entry.commit.message.split('\n')[0]);
					return change(entry, parts[2] || entry.sha.substring(0, 8), parts[1]);
				})};
			});
		});
	}

	// Does "to" have everything that "from" has, and more? A program that is only different can also be older: GitHub does
	// not build each change of the branch, and the running program can come from another branch.
	function isNewer(from, to)
	{
		return get(FORK + '/compare/' + from + '...' + to + '?per_page=1&page=2').then(function(answer)
		{
			return answer.ahead_by > 0 && answer.behind_by === 0;
		});
	}

	// The newest program for Windows that GitHub has built from the branch. "null": it is not newer than the running one.
	// "undefined": not known, because there was no answer.
	function loadExe(commit)
	{
		if (!commit)
		{
			return Promise.resolve(undefined); // built without git
		}
		return get(FORK + '/actions/workflows/windows.yml/runs?branch=' + BRANCH + '&status=success&per_page=1')
			.then(function(answer)
			{
				var run = answer.workflow_runs[0];
				if (!run)
				{
					return null;
				}
				return isNewer(commit, run.head_sha).then(function(newer)
				{
					return newer ? loadFile(run) : null;
				});
			})
			.catch(function()
			{
				return undefined; // only the button is missing then
			});
	}

	function loadFile(run)
	{
		return get(FORK + '/actions/runs/' + run.id + '/artifacts').then(function(files)
		{
			var file = files.artifacts.filter(function(entry) { return entry.name === EXE && !entry.expired; })[0];
			var merge = /^Merge pull request (#\d+) /.exec(run.head_commit.message);
			return file ? {
				name: merge ? merge[1] : run.head_sha.substring(0, 8),
				sha: run.head_sha,
				url: 'https://github.com/' + FORK + '/actions/runs/' + run.id + '/artifacts/' + file.id
			} : null;
		});
	}

	/*** DISPLAY *********************************************************/

	function hasNews(part)
	{
		return !!news && !!news[part] && news[part].count > 0;
	}

	// Green: nothing new, blue: a newer version of the fork, yellow: only the official one has something, grey: no answer.
	function redrawHint()
	{
		var kind = failed ? 'failed' : hasNews('fork') ? 'fork' : hasNews('official') ? 'official' : news ? 'none' : 'wait';
		var time = failed ? triedAt : news ? news.time : 0;
		var texts = [];
		if (failed)
		{
			texts.push(I18n.translate('updates_failed'));
		}
		if (hasNews('fork'))
		{
			texts.push(I18n.translate('updates_hint_fork', news.fork.count));
		}
		if (hasNews('official'))
		{
			texts.push(I18n.translate('updates_hint_official', news.official.count));
		}
		if (texts.length === 0)
		{
			texts.push(I18n.translate(!news ? 'updates_hint_wait' : news.fork ? 'updates_fork_none' : 'updates_fork_unknown'));
		}
		if (time)
		{
			texts.push(I18n.translate('updates_time', Util.formatDateTime(time / 1000)));
		}
		Util.setIcon($Hint, {failed: 'sync_disabled', none: 'check_circle'}[kind] || 'update');
		$HintTime.text(shortTime(time));
		$Hint.toggle(on || !!time)
			.attr({'class': 'update-hint--' + kind, title: texts.join('\n'), 'aria-label': texts.join(', ')});
	}

	// The time if it was today, otherwise the day.
	function shortTime(time)
	{
		if (!time)
		{
			return '';
		}
		var date = new Date(time);
		var options = I18n.getTimeFormatOptions();
		return new Intl.DateTimeFormat(I18n.getLocale(), Util.formatDay(date) === Util.formatDay(new Date()) ?
			{hour: options.hour, minute: options.minute, hour12: options.hour12} : {month: 'short', day: 'numeric'}).format(date);
	}

	function redraw()
	{
		$Again.toggleClass('disabled', busy);
		Util.show($Transmit, busy);
		$Body.empty().append($('<p>').text(I18n.translate('updates_installed',
			Options.option('Version') + (Options.option('Build') ? ' (' + Options.option('Build') + ')' : ''))));
		if (failed)
		{
			$Body.append($('<p class="failure-message">').text(I18n.translate('updates_failed')));
		}
		if (!news)
		{
			return;
		}
		$Body.append(
			$('<p class="update-time">').text(I18n.translate('updates_time', Util.formatDateTime(news.time / 1000))),
			section(FORK, news.fork, news.fork ? 'updates_fork_none' : 'updates_fork_unknown', 'updates_fork_count',
				'https://github.com/' + FORK + '/commits/' + BRANCH, news.exe),
			section(I18n.translate('updates_official', OFFICIAL), news.official, 'updates_official_none', 'updates_official_count',
				'https://github.com/' + FORK + '/compare/' + BRANCH + '...' + OFFICIAL.split('/')[0] + ':' + BRANCH));
	}

	// "exe" as in loadExe; the official one has none.
	function section(title, part, noneText, countText, url, exe)
	{
		var number = part ? part.count : 0;
		var $section = $('<div class="update-section">').append(
			$('<h4>').text(title),
			$('<p>').toggleClass('update-none', number === 0).text(I18n.translate(number ? countText : noneText, number)));
		if (number > 0)
		{
			var $list = $('<ul>');
			part.changes.forEach(function(entry)
			{
				$list.append($('<li>').append(
					link(entry.url, entry.name),
					$('<span>').text(entry.text),
					$('<time>').text(Util.formatDay(new Date(entry.time * 1000)))));
			});
			$section.append($list);
		}
		if (part && part.others && part.others.length > 0)
		{
			$section.append($('<p class="update-others">').text(I18n.translate('updates_others',
				part.others.map(function(entry) { return entry.name; }).join(', '))));
		}
		if (number > 0 && exe === null)
		{
			$section.append($('<p class="update-no-exe">').append(
				document.createTextNode(I18n.translate('updates_no_exe') + ' '),
				link('https://github.com/' + FORK + '/actions/workflows/windows.yml', I18n.translate('updates_build'))));
		}
		if (number > 0)
		{
			$section.append($('<div class="update-links">').append(
				exe ? link(exe.url, I18n.translate('updates_exe', exe.name)).addClass('btn btn-primary') : null,
				link(url, I18n.translate('updates_all'))));
		}
		return $section;
	}

	function link(url, text)
	{
		return $('<a target="_blank" rel="noopener">').attr('href', url).text(text);
	}
}(jQuery));
