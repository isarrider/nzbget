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
 * The files of a download in the list of downloads. The arrow left of the name opens a panel over the full width of the
 * table: the files that are being loaded and the next ones, with their parts; everything else in one line each that can
 * be opened. During post-processing the same panel shows the steps and the result of the par-check.
 *
 * Each open panel is an element that stays in the page while the list around it is refreshed ("detailsCallback" in
 * fasttable.js). Its lines have a key and are changed only where something is new, so that a click never hits an element
 * that was just replaced. Only open panels on the visible page load data.
 */

/*** FILES IN THE LIST ****************************************************/

var FilesList = (new function($)
{
	'use strict';

	var REFRESH_MS = 1000;
	var REFRESH_WAITING_MS = 5000; // for downloads without a connection, there is hardly anything new
	var KEEP_MS = 4000;        // between two files a download can be without a connection for a moment
	var AUTO_MAPS = 2;         // files with an open map at the same time, unless opened by hand or with "All"
	var AUTO_BLOCK_MAPS = 3;   // the same for damaged files
	var MAX_DAMAGED = 12;      // damaged files that are listed
	var MB = 1024 * 1024;

	// Menu "Appearance". The values are set by applyAppearance() in index.js.
	var options = { FilesOpen: 'running', FilesRepair: 'damage', FilesMap: 'loading', FilesSquares: 'normal',
		FilesReady: 'line', FilesWaiting: '3', FilesPars: 'needed', FilesButtons: 'mouse' };

	var $Table;
	var $Tip;
	var panels = {};           // by NZBID, also of closed downloads until they leave the list
	var byHand = {};           // NZBID: true or false if the panel was opened or closed by hand
	var lastActive = {};       // NZBID: time of the last connection
	var timer = 0;

	this.init = function()
	{
		$Table = $('#DownloadsTable');
		$Tip = $('<div class="parts-tip files-tip"></div>').appendTo('body').hide();
		try
		{
			byHand = JSON.parse(Util.getFromLocalStorage('FilesByHand')) || {};
		}
		catch (e)
		{
			byHand = {};
		}

		// None of the clicks may reach the row, which would be selected.
		// "button", because the lines in the panel have an arrow too, there the whole line is the link.
		$Table.on('click', 'button.files-arrow, .repair-steps--link', function(e)
		{
			e.stopPropagation();
			var group = groupOf(+$(this).attr('data-nzbid'));
			if (group)
			{
				byHand[group.NZBID] = !FilesList.isOpen(group);
				Util.saveToLocalStorage('FilesByHand', JSON.stringify(byHand));
				Downloads.redraw(true);
			}
		});
		$Table.on('click', '.files-panel', function(e) { e.stopPropagation(); });
		$Table.on('click', '.files-line--link', function() { toggle(this, 'open', $(this).attr('data-line')); });
		$Table.on('click', '.files-file > .files-row', function() { toggle(this, 'maps', $(this).parent().attr('data-key')); });
		$Table.on('click', '.files-buttons button', buttonClick);
		$Table.on('mousemove click', '.files-panel .parts-map canvas', showTip);
		$Table.on('mouseleave', '.files-panel .parts-map canvas', function() { $Tip.hide(); });
		$(window).on('resize', redrawAll);
		$(document).on('visibilitychange', start);
		$('#DownloadsTabLink').on('shown', function() { redrawAll(); start(); });
		I18n.subscribe(function() { panels = {}; });
	};

	// "changed": by the user just now, not while the page is loading
	this.setOption = function(name, value, changed)
	{
		options[name] = value;
		if (name === 'FilesSquares')
		{
			FileParts.setSquares(value);
		}
		if (!changed)
		{
			return;
		}
		if (name === 'FilesOpen' || name === 'FilesRepair')
		{
			byHand = {}; // otherwise nothing would happen for downloads that were opened or closed by hand
			Util.saveToLocalStorage('FilesByHand', '{}');
		}
		$.each(panels, function(id, panel)
		{
			if (name === 'FilesReady' || name === 'FilesWaiting' || name === 'FilesPars')
			{
				panel.open = {};
			}
			if (name === 'FilesMap')
			{
				panel.maps = {};
			}
		});
		Downloads.redraw(true);
		redrawAll();
	};

	/*** OPEN OR CLOSED *****************************************************/

	function hasFiles(group)
	{
		return group.Kind !== 'URL' && (group.FileCount > 0 || RepairView.isActive(group));
	}

	this.isOpen = function(group)
	{
		if (!hasFiles(group))
		{
			return false;
		}
		if (byHand[group.NZBID] !== undefined)
		{
			return byHand[group.NZBID];
		}
		if (options.FilesOpen === 'all')
		{
			return true;
		}
		if (RepairView.isActive(group))
		{
			return options.FilesRepair === 'always' || (options.FilesRepair === 'damage' && RepairView.isDamaged(group));
		}
		if (group.ActiveDownloads > 0)
		{
			lastActive[group.NZBID] = Date.now();
		}
		return options.FilesOpen === 'running' && !group.postprocess && Date.now() - (lastActive[group.NZBID] || 0) < KEEP_MS;
	};

	// The arrow for the cell with the name
	this.arrow = function(group)
	{
		if (!hasFiles(group))
		{
			return '';
		}
		var open = this.isOpen(group);
		return '<button type="button" class="files-arrow' + (open ? ' files-arrow--open' : '') + '" data-nzbid="' + group.NZBID +
			'" aria-expanded="' + open + '" title="' + Util.textToAttr(I18n.translate(open ? 'files_hide' : 'files_show')) + '"></button>';
	};

	// Called by the table for each visible row: the panel below it, or null
	this.details = function(group)
	{
		if (!FilesList.isOpen(group))
		{
			return null;
		}
		var panel = panels[group.NZBID];
		if (!panel)
		{
			panel = panels[group.NZBID] = { id: group.NZBID, open: {}, maps: {}, items: {}, active: {}, files: null, parts: {},
				finished: [], repair: null, live: null, loading: false, loaded: 0,
				$el: $('<div class="files-panel"><div class="files-head"></div><div class="files-list"></div></div>') };
			panel.$el.attr('data-nzbid', group.NZBID);
		}
		panel.group = group;
		var repair = RepairView.isActive(group);
		if (panel.isRepair !== repair)
		{
			// The panel needs other data now and does not wait for the next round.
			panel.isRepair = repair;
			load(panel);
			draw(panel);
		}
		else if (UISettings.refreshInterval === 0)
		{
			load(panel);
		}
		else if (repair)
		{
			draw(panel); // the steps come from the list itself
		}
		start();
		return panel.$el[0];
	};

	// Forgets downloads that are not in the list any more
	this.cleanup = function(groups)
	{
		var present = {};
		groups.forEach(function(group) { present[group.NZBID] = true; });
		var forgotten = false;
		[panels, byHand, lastActive].forEach(function(all)
		{
			Object.keys(all).forEach(function(id)
			{
				if (!present[id])
				{
					delete all[id];
					forgotten = forgotten || all === byHand;
				}
			});
		});
		if (forgotten)
		{
			Util.saveToLocalStorage('FilesByHand', JSON.stringify(byHand));
		}
	};

	function groupOf(id)
	{
		return Downloads.groups.filter(function(group) { return group.NZBID === id; })[0];
	}

	function panelOf(element)
	{
		return panels[$(element).closest('.files-panel').attr('data-nzbid')];
	}

	function isVisible(panel)
	{
		return !document.hidden && panel.$el[0].offsetWidth > 0;
	}

	/*** LOADING ************************************************************/

	function start()
	{
		if (!timer)
		{
			timer = setTimeout(tick, 0);
		}
	}

	function tick()
	{
		timer = 0;
		var visible = 0;
		$.each(panels, function(id, panel)
		{
			if (isVisible(panel))
			{
				visible++;
				if (panel.isRepair || panel.group.ActiveDownloads > 0 || Date.now() - panel.loaded > REFRESH_WAITING_MS)
				{
					load(panel);
				}
			}
		});
		// Without automatic refresh of the page the files are only loaded together with the list, see "details".
		if (visible > 0 && UISettings.refreshInterval > 0)
		{
			timer = setTimeout(tick, REFRESH_MS);
		}
	}

	function load(panel)
	{
		if (panel.loading)
		{
			return;
		}
		panel.loading = true;
		var calls = [];
		if (RepairView.isActive(panel.group))
		{
			calls.push(['repairinfo', [panel.id], function(info)
			{
				panel.usage = RepairView.usage(panel.group, info, panel.repair);
				panel.repair = info;
			}]);
		}
		else
		{
			calls.push(['listfiles', [0, 0, panel.id], function(files) { panel.files = files; }]);
			calls.push(['fileparts', [panel.id], function(list)
			{
				var parts = {};
				list.forEach(function(entry)
				{
					var old = panel.parts[entry.ID];
					parts[entry.ID] = old && old.text === entry.Parts ? old : FileParts.parse(entry.Parts);
				});
				panel.parts = parts;
			}]);
			calls.push(['repairinfo', [panel.id], function(info) { panel.live = info; }]);
			var ready = panel.group.FileCount - panel.group.RemainingFileCount;
			if (ready !== panel.finishedCount)
			{
				calls.push(['completedfiles', [panel.id], function(files)
				{
					panel.finished = files;
					panel.finishedCount = ready;
				}]);
			}
		}

		var next = function()
		{
			var call = calls.shift();
			if (!call)
			{
				panel.loading = false;
				panel.loaded = Date.now();
				draw(panel);
				return;
			}
			RPC.call(call[0], call[1], function(answer) { call[2](answer); next(); }, function() { panel.loading = false; });
		};
		next();
	}

	/*** DRAWING ************************************************************/

	function redrawAll()
	{
		$.each(panels, function(id, panel) { draw(panel); });
	}

	function draw(panel)
	{
		// Read once before anything is changed: the browser would calculate the layout again for each line otherwise.
		panel.look = panel.$el[0].offsetWidth + document.documentElement.className + document.body.className + options.FilesSquares;
		if (RepairView.isActive(panel.group))
		{
			drawRepair(panel);
		}
		else
		{
			drawFiles(panel);
		}
		panel.$el.attr('data-buttons', options.FilesButtons);
	}

	// Changes the lines of a panel to the given ones: [key, create function, update function]
	function sync(panel, lines)
	{
		var list = panel.$el.children('.files-list')[0];
		var items = {};
		lines.forEach(function(line, index)
		{
			var $item = panel.items[line[0]] || line[1]().attr('data-key', line[0]);
			items[line[0]] = $item;
			if (list.children[index] !== $item[0])
			{
				list.insertBefore($item[0], list.children[index] || null);
			}
			line[2]($item);
		});
		while (list.children.length > lines.length)
		{
			list.removeChild(list.lastChild);
		}
		panel.items = items;
	}

	function setHtml($element, html)
	{
		if ($element.data('html') !== html)
		{
			$element.data('html', html).html(html);
		}
	}

	// A line for several files. With "name" a click opens and closes it.
	function line(panel, key, html, name)
	{
		return [key, function() { return $('<div class="files-line"></div>'); }, function($line)
		{
			$line.toggleClass('files-line--link', !!name).attr('data-line', name || null);
			setHtml($line, (name ? '<i class="files-arrow' + (isLineOpen(panel, name) ? ' files-arrow--open' : '') + '"></i>' : '') + html);
		}];
	}

	function isLineOpen(panel, name)
	{
		return panel.open[name] !== undefined ? panel.open[name] : name === 'ready' ? options.FilesReady === 'each' :
			name === 'pars' ? options.FilesPars === 'each' : name === 'live' ? false : options.FilesWaiting === 'all';
	}

	function toggle(element, what, name)
	{
		var panel = panelOf(element);
		panel[what][name] = what === 'open' ? !isLineOpen(panel, name) : !$(element).closest('.files-file').find('.parts-map').length;
		$Tip.hide();
		draw(panel);
	}

	// A line for one file: name, bar with its parts, percentage, size and a note. "file.parts" is for fileparts.js.
	function row(panel, key, file)
	{
		return [key, function()
		{
			return $('<div class="files-file"><div class="files-row"><span class="files-name"></span><div class="parts-bar"></div>' +
				'<b class="files-percent"></b><span class="files-size"></span><span class="files-end"><span class="files-note"></span>' +
				'<span class="files-buttons"></span></span></div></div>');
		}, function($file)
		{
			// Most of the files do not change between two refreshes.
			var state = [file.name, file.percent, file.size, file.note, file.noteClass, file.buttons, file.map,
				file.parts ? file.parts.text : '', panel.look].join('|');
			if ($file.data('state') === state)
			{
				return;
			}
			$file.data('state', panel.look.charAt(0) !== '0' ? state : null);

			var $row = $file.children('.files-row');
			$row.children('.files-name').attr('title', file.name).text(file.name);
			$row.children('.files-percent').text(file.percent);
			$row.children('.files-size').text(file.size > 0 ? Util.formatSizeMB(file.size / MB) : '');
			$('.files-note', $row).attr('class', 'files-note ' + (file.noteClass || '')).text(file.note);
			setHtml($('.files-buttons', $row), file.buttons || '');
			$file.attr('data-file', file.id || null).toggleClass('files-file--buttons', !!file.buttons);
			$row.toggleClass('files-row--link', !!file.parts);

			// The text is made from the parts, so it needs no place in "state".
			var $numbers = $file.children('.files-numbers');
			if (!file.numbers)
			{
				$numbers.remove();
			}
			else
			{
				$numbers = $numbers.length ? $numbers : $('<div class="files-numbers parts-legend"></div>').insertAfter($row);
				setHtml($numbers, file.numbers);
			}

			var $map = $file.children('.parts-map');
			if (!file.parts || !file.map)
			{
				$map.remove();
			}
			else if (!$map.length)
			{
				$map = $('<div class="parts-map"><canvas></canvas><div class="parts-legend"></div></div>').appendTo($file);
			}
			if (!file.parts)
			{
				$row.children('.parts-bar').empty();
			}
			else if (panel.look.charAt(0) !== '0')
			{
				$file.data('parts', file.parts);
				FileParts.drawBar($row.children('.parts-bar'), file.parts);
				if (file.map)
				{
					FileParts.drawMap($map, file.parts, file.size);
				}
			}
		}];
	}

	/*** WHILE DOWNLOADING **************************************************/

	function drawFiles(panel)
	{
		if (!panel.files)
		{
			sync(panel, [line(panel, 'loading', I18n.translate('files_loading'))]);
			return;
		}

		var now = Date.now();
		var loading = [];
		var waiting = [];
		var pars = [];
		panel.files.forEach(function(file)
		{
			// "ActiveDownloads" also counts parts that are only planned, so the parts themselves decide.
			var counts = panel.parts[file.ID] ? FileParts.countsOf(panel.parts[file.ID]) : {};
			if (counts.r > 0 || counts.m > 0)
			{
				panel.active[file.ID] = now;
			}
			var active = now - (panel.active[file.ID] || 0) < KEEP_MS;
			var started = file.RemainingSizeLo !== file.FileSizeLo || file.RemainingSizeHi !== file.FileSizeHi;
			(active || (started && !file.Paused) ? loading : /\.par2$/i.test(file.Filename) ? pars : waiting).push(file);
		});

		var lines = [];
		// The list of the finished files can be newer than the numbers of the download.
		var ready = Math.max(panel.group.FileCount - panel.group.RemainingFileCount, panel.finished.length);
		if (ready > 0)
		{
			var incomplete = panel.finished.filter(function(file) { return file.Status === 'PARTIAL' || file.Status === 'FAILURE'; }).length;
			lines.push(line(panel, 'ready', '<b>✓ ' + I18n.translate(ready === 1 ? 'files_ready_one' : 'files_ready', ready) + '</b>' +
				(incomplete > 0 ? ' <span class="files-failed">' + I18n.translate('files_incomplete', incomplete) + '</span>' : ''), 'ready'));
			if (isLineOpen(panel, 'ready'))
			{
				panel.finished.forEach(function(file)
				{
					var note = { SUCCESS: '✓', PARTIAL: I18n.translate('files_partial'), FAILURE: I18n.translate('files_failure') }[file.Status];
					lines.push(row(panel, 'c' + file.ID, { name: file.Filename, percent: '', size: 0, note: note || '',
						noteClass: file.Status === 'SUCCESS' ? 'files-good' : 'files-failed' }));
				});
			}
		}

		var maps = 0;
		loading.forEach(function(file)
		{
			var automatic = options.FilesMap === 'all' || (options.FilesMap === 'loading' && maps < AUTO_MAPS);
			maps += automatic ? 1 : 0;
			lines.push(fileRow(panel, file, automatic, true));
		});

		// A line for a single file more would take as much space as the file itself.
		var limit = +options.FilesWaiting || 3;
		var shown = isLineOpen(panel, 'waiting') || waiting.length <= limit + 1 ? waiting.length : limit;
		waiting.slice(0, shown).forEach(function(file) { lines.push(fileRow(panel, file, options.FilesMap === 'all', false)); });
		if (waiting.length > limit + 1)
		{
			var rest = waiting.slice(shown);
			lines.push(line(panel, 'waiting', rest.length > 0 ?
				I18n.translate('files_more_waiting', rest.length, Util.formatSizeMB(sizeOf(rest))) : I18n.translate('files_fewer'), 'waiting'));
		}

		var live = RepairView.live(panel.live);
		if (live)
		{
			var damaged = panel.live.DamagedFiles.length > 0;
			lines.push(line(panel, 'live', live, damaged ? 'live' : ''));
			if (damaged && isLineOpen(panel, 'live'))
			{
				addDamaged(panel, panel.live, lines, false);
			}
		}

		// NZBGet pauses the repair files and only resumes as many as the repair needs. The small one without blocks is always
		// loaded, so it does not count as needed.
		var needed = pars.filter(function(file) { return !file.Paused && /\.vol[^.]*\.par2$/i.test(file.Filename); });
		var data = panel.group.FileSizeMB - sizeOf(pars);
		// With "If needed" these are listed, the others stay in one line.
		if (options.FilesPars === 'needed' && !isLineOpen(panel, 'pars'))
		{
			needed.forEach(function(file) { lines.push(fileRow(panel, file, options.FilesMap === 'all', false)); });
			pars = pars.filter(function(file) { return needed.indexOf(file) < 0; });
			needed = [];
		}
		if (pars.length > 0)
		{
			lines.push(line(panel, 'pars', parsText(pars, needed.length, data, panel.live), 'pars'));
			if (isLineOpen(panel, 'pars'))
			{
				pars.forEach(function(file) { lines.push(fileRow(panel, file, options.FilesMap === 'all', false)); });
			}
		}

		drawLegend(panel);
		sync(panel, lines);
	}

	function sizeOf(files)
	{
		return files.reduce(function(sum, file) { return sum + Util.joinInt64(file.RemainingSizeHi, file.RemainingSizeLo) / MB; }, 0);
	}

	// "8 repair files · 2.87 GB · 255 blocks of about 11.5 MB · enough for about 12 % damage · only loaded if needed"
	// "data" is the size of the other files in MB.
	function parsText(pars, needed, data, live)
	{
		var size = sizeOf(pars);
		var texts = [Util.formatSizeMB(size)];
		// The number of blocks is in the name: "movie.vol015+16.par2" has 16. Their exact size is in the par2-files and known
		// as soon as the first one is loaded. Until then it comes from the file with the most blocks, there the headers matter
		// the least. With random names it is the other way round: the number comes from the size.
		var blocks = 0;
		var most = 0;
		var blockSize = live && live.Live ? Util.joinInt64(live.BlockSizeHi, live.BlockSizeLo) / MB : 0;
		var known = blockSize > 0;
		var estimated = false;
		pars.forEach(function(file)
		{
			var fileSize = Util.joinInt64(file.FileSizeHi, file.FileSizeLo) / MB;
			var count = +(/\.vol\d+\+(\d+)\.par2$/i.exec(file.Filename) || [0, 0])[1];
			if (count === 0 && known)
			{
				// Encoded for the Usenet a file is about 3 % larger. Without a whole block it only describes the files.
				count = Math.floor(fileSize / 1.03 / blockSize + 0.1);
				estimated = estimated || count > 0;
			}
			blocks += count;
			if (count > most)
			{
				most = count;
				blockSize = known ? blockSize : fileSize / count;
			}
		});
		if (blocks > 0)
		{
			texts.push(I18n.translate(blocks === 1 ? 'files_pars_block' : estimated ? 'files_pars_blocks_about' : 'files_pars_blocks',
				Util.formatSizeMB(blockSize), blocks));
		}
		else if (!known)
		{
			texts.push(I18n.translate('files_pars_unknown'));
		}
		// Compared with everything else in the download. Only about, because the blocks also contain some headers.
		if (data > 0 && size / data >= 0.01)
		{
			texts.push(I18n.translate('files_pars_enough', Math.floor(size / data * 100)));
		}
		if (needed > 0)
		{
			texts.push(I18n.translate('files_pars_now', needed));
		}
		else if (pars.some(function(file) { return file.Paused; }))
		{
			texts.push(I18n.translate('files_pars_if_needed'));
		}
		return '<b>' + I18n.translate(pars.length === 1 ? 'files_pars_one' : 'files_pars', pars.length) + '</b> · ' + texts.join(' · ');
	}

	function fileRow(panel, file, automaticMap, active)
	{
		var size = Util.joinInt64(file.FileSizeHi, file.FileSizeLo);
		var left = Util.joinInt64(file.RemainingSizeHi, file.RemainingSizeLo);
		var parts = panel.parts[file.ID];
		var counts = parts ? FileParts.countsOf(parts) : {};
		var bad = (counts.f || 0) + (counts.n || 0);
		var key = 'f' + file.ID;
		return row(panel, key, {
			id: file.ID,
			name: file.Filename,
			size: size,
			percent: Math.floor(size > 0 ? (size - left) / size * 100 : 0) + ' %',
			note: bad > 0 ? I18n.translate(bad === 1 ? 'files_part_missing' : 'files_parts_missing', bad) :
				file.Paused ? I18n.translate('files_paused') : active ? I18n.translate('files_left', Util.formatSizeMB(left / MB)) :
				I18n.translate('files_waiting'),
			noteClass: counts.f > 0 ? 'files-failed' : bad > 0 ? 'files-bad' : '', // like the color of the parts
			parts: parts,
			// With a single file this is the same as the line at the top.
			numbers: parts && parts.count > 0 && panel.group.FileCount > 1 ?
				FileParts.legendHtml(null, counts, size / MB / parts.count, parts.count) : '',
			map: panel.maps[key] !== undefined ? panel.maps[key] : automaticMap,
			buttons: options.FilesButtons === 'never' ? '' : buttonsHtml(file)
		});
	}

	// Parts of the whole download. Those of finished files are what is missing in the list of the others.
	function drawLegend(panel)
	{
		var counts = {};
		var listed = 0;
		$.each(panel.parts, function(id, file)
		{
			listed += file.count;
			$.each(FileParts.countsOf(file), function(state, count) { counts[state] = (counts[state] || 0) + count; });
		});
		var finished = Math.max(panel.group.TotalArticles - listed, 0);
		var failed = Math.min(Math.max(panel.group.FailedArticles - (counts.f || 0), 0), finished);
		counts.f = (counts.f || 0) + failed;
		counts.d = (counts.d || 0) + finished - failed;
		panel.$el.children('.files-head').attr('class', 'files-head parts-legend');
		// All parts of a file have the same size, except for the last one. The largest file gives the best value.
		var partSize = 0;
		var largest = 0;
		(panel.files || []).forEach(function(file)
		{
			var size = Util.joinInt64(file.FileSizeHi, file.FileSizeLo);
			if (size > largest && panel.parts[file.ID] && panel.parts[file.ID].count > 0)
			{
				largest = size;
				partSize = size / MB / panel.parts[file.ID].count;
			}
		});
		setHtml(panel.$el.children('.files-head'), FileParts.legendHtml(null, counts, partSize, partSize > 0 ? panel.group.TotalArticles : 0));
	}

	/*** POST-PROCESSING ****************************************************/

	// The damaged files with their blocks. "withMaps": the first ones are open.
	function addDamaged(panel, info, lines, withMaps)
	{
		var damaged = info.DamagedFiles.slice();
		if (info.Checked)
		{
			// The worst first. While the check is running the order does not change.
			damaged.sort(function(a, b) { return b.MissingBlocks - a.MissingBlocks; });
		}
		var blockSize = Util.joinInt64(info.BlockSizeHi, info.BlockSizeLo);
		damaged.slice(0, MAX_DAMAGED).forEach(function(file, index)
		{
			var key = 'd' + file.Filename;
			var repaired = info.Repaired;
			lines.push(row(panel, key, {
				name: file.Filename,
				percent: '',
				size: file.Blocks * blockSize,
				note: I18n.translate(repaired ? 'repair_file_repaired' : 'repair_file_missing', file.MissingBlocks, file.Blocks),
				noteClass: repaired ? 'files-good' : 'files-failed',
				parts: RepairView.blocksOf(file, repaired),
				map: panel.maps[key] !== undefined ? panel.maps[key] :
					withMaps && (options.FilesMap === 'all' || index < AUTO_BLOCK_MAPS) && !!file.States
			}));
		});
		if (damaged.length > MAX_DAMAGED)
		{
			lines.push(line(panel, 'moredamaged', I18n.translate('repair_more_files', damaged.length - MAX_DAMAGED)));
		}
	}

	function drawRepair(panel)
	{
		var info = panel.repair;
		var $head = panel.$el.children('.files-head').attr('class', 'files-head repair-steps');
		setHtml($head, RepairView.steps(panel.group, info && info.Repaired));

		var lines = [line(panel, 'summary', RepairView.summary(info))];
		if (panel.usage)
		{
			lines.push(line(panel, 'usage', panel.usage));
		}
		if (info && info.TotalFiles > 0)
		{
			addDamaged(panel, info, lines, options.FilesMap !== 'click');
			if (info.GoodFiles > 0 && (info.MissingBlocks > 0 || !info.Checked))
			{
				lines.push(line(panel, 'good', '✓ ' + I18n.translate('repair_good_files', info.GoodFiles)));
			}
		}
		sync(panel, lines);
	}

	/*** BUTTONS ************************************************************/

	function buttonsHtml(file)
	{
		return [['FileMoveTop', 'vertical_align_top', 'files_first'],
			file.Paused ? ['FileResume', 'play_arrow', 'files_resume'] : ['FilePause', 'pause', 'files_pause'],
			['FileDelete', 'delete', 'files_delete']].map(function(button)
		{
			return '<button type="button" data-command="' + button[0] + '" title="' + Util.textToAttr(I18n.translate(button[2])) +
				'"><svg aria-hidden="true"><use href="' + Util.iconUrl(button[1]) + '"></use></svg></button>';
		}).join('');
	}

	function buttonClick(e)
	{
		e.stopPropagation(); // not the map
		var $button = $(this);
		var command = $button.attr('data-command');
		if (command === 'FileDelete' && !$button.hasClass('files-sure'))
		{
			// Deleting needs a second click, there is no way back.
			$button.addClass('files-sure').attr('title', I18n.translate('files_delete_sure'));
			setTimeout(function()
			{
				$button.removeClass('files-sure').attr('title', I18n.translate('files_delete'));
			}, 3000);
			return;
		}
		var panel = panelOf(this);
		var id = +$button.closest('.files-file').attr('data-file');
		RPC.call('editqueue', [command, '', [id]], function() { load(panel); Refresher.update(); });
	}

	function showTip(e)
	{
		e.stopPropagation();
		var html = FileParts.tipHtml(e, this, $(this).closest('.files-file').data('parts'));
		$Tip.html(html).toggle(!!html);
		$Tip.css({ left: Math.max(Math.min(e.clientX + 14, window.innerWidth - $Tip.outerWidth() - 8), 8), top: e.clientY + 18 });
	}
}(jQuery));
