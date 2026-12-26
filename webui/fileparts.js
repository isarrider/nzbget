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
 * The parts (articles) of each file in the file list of a download: a colored bar below the name, and a map with one
 * square for each part that opens with a click on the bar. Both are canvas elements, because a file can have many
 * thousands of parts.
 *
 * The states come from the API method "fileparts" and are run-length encoded: "130d70m16r64w". They are loaded again
 * every REFRESH_MS as long as the list is visible.
 */

/*** FILE PARTS *******************************************************/

var FileParts = (new function($)
{
	'use strict';

	var REFRESH_MS = 1000;
	var BAR_HEIGHT = 6;
	var MAX_ROWS = 24;            // of the map; with more parts a square stands for several of them
	var SQUARES = { large: [15, 2], normal: [11, 2], small: [5, 1] }; // size and gap in pixels
	var MB = 1024 * 1024;

	// In the order of the legend. If a square stands for several parts, the state with the highest rank is shown.
	var STATES = [
		{ key: 'd', color: '#3f9d4b', text: 'parts_disk', rank: 1 },
		{ key: 'm', color: '#4aa8ff', text: 'parts_memory', rank: 2 },
		{ key: 'r', color: '#f0920f', text: 'parts_running', rank: 4 },
		{ key: 'w', color: null, text: 'parts_waiting', rank: 3 }, // depends on the theme: CSS variable --parts-waiting
		{ key: 'f', color: '#d9403a', text: 'parts_failed', rank: 6, optional: true },
		{ key: 'n', color: '#8c4a9e', text: 'parts_missing', rank: 5, optional: true }
	];
	// The same for the blocks of the par-check (repairview.js)
	var BLOCKS = [
		{ key: 'g', color: '#3f9d4b', text: 'blocks_good', rank: 1 },
		{ key: 'm', color: '#d9403a', text: 'blocks_missing', rank: 3, optional: true },
		{ key: 'p', color: '#4aa8ff', text: 'blocks_repaired', rank: 2, optional: true },
		{ key: 'u', color: null, text: 'blocks_unknown', rank: 0, optional: true }
	];
	var SETS = { parts: byKey(STATES), blocks: byKey(BLOCKS) };

	function byKey(states)
	{
		var set = { list: states };
		states.forEach(function(state) { set[state.key] = state; });
		return set;
	}

	// Controls
	var $Table;
	var $Tip;

	// State
	var nzbId = 0;                // 0: the list is not visible, nothing is loaded
	var session = 0;              // answers for a list that was closed meanwhile are ignored
	var timer = 0;
	var files = {};               // by ID of the file: runs [state, count], number of parts, size in bytes
	var openFile = 0;             // the file with the map
	var square = SQUARES.normal;

	// Also used by the files in the list of downloads (fileslist.js)
	this.parse = parse;
	this.drawBar = drawBar;
	this.drawMap = drawMap;
	this.tipHtml = tipHtml;
	this.countsOf = countsOf;
	this.legendHtml = legendHtml;
	this.prepare = prepare; // and by the time lines of the connections (connections.js)

	this.setSquares = function(size)
	{
		square = SQUARES[size];
		this.redraw();
	};

	this.init = function($table)
	{
		$Table = $table;
		$Tip = $('<div class="parts-tip"></div>').appendTo('#DownloadsEditDialog').hide();

		// The clicks must not reach the row, which would be selected.
		$Table.on('click', '.parts-bar', function(e)
		{
			e.stopPropagation();
			var id = fileOf(this);
			openFile = openFile === id ? 0 : id;
			$Tip.hide();
			draw();
		});
		$Table.on('click', '.parts-map', function(e) { e.stopPropagation(); showTip(e); });
		$Table.on('mousemove', '.parts-map canvas', showTip);
		$Table.on('mouseleave', '.parts-map canvas', function() { $Tip.hide(); });
		$(window).on('resize', function() { if (nzbId) draw(); });
	};

	// The place for the bar and the map, to be used in the cell with the name.
	this.cell = function(file)
	{
		return '<div class="parts" data-file="' + file.ID + '" data-size="' + (file.FileSizeHi * 4294967296 + file.FileSizeLo) +
			'"><div class="parts-bar" title="' + Util.textToAttr(I18n.translate('parts_bar_title')) + '"></div></div>';
	};

	this.show = function(id)
	{
		this.hide();
		nzbId = id;
		load();
	};

	this.hide = function()
	{
		clearTimeout(timer);
		session++;
		nzbId = 0;
		openFile = 0;
		files = {};
		$Tip.hide();
	};

	// The table has replaced its rows.
	this.redraw = function()
	{
		if (nzbId)
		{
			draw();
		}
	};

	function load()
	{
		var current = session;
		var next = function() { timer = setTimeout(load, REFRESH_MS); };
		RPC.call('fileparts', [nzbId], function(list)
		{
			if (current !== session)
			{
				return;
			}
			loaded(list);
			next();
		}, function() { if (current === session) next(); });
	}

	function loaded(list)
	{
		var seen = {};
		list.forEach(function(entry)
		{
			seen[entry.ID] = true;
			files[entry.ID] = parse(entry.Parts);
		});
		for (var id in files)
		{
			if (!seen[id])
			{
				complete(files[id]);
			}
		}
		draw();
	}

	// "set" is "parts" or "blocks"
	function parse(text, set)
	{
		var file = { runs: [], count: 0, text: text, set: SETS[set || 'parts'] };
		text.replace(/(\d+)([a-z])/g, function(all, count, state)
		{
			file.runs.push([state, +count]);
			file.count += +count;
		});
		return file;
	}

	// A file that is not in the queue any more is finished: what was still missing in the last answer has arrived.
	function complete(file)
	{
		file.runs.forEach(function(run) { if ('mrw'.indexOf(run[0]) > -1) run[0] = 'd'; });
	}

	function fileOf(element)
	{
		return +$(element).closest('.parts').attr('data-file');
	}

	function draw()
	{
		$('.parts', $Table).each(function()
		{
			var id = fileOf(this);
			var file = files[id];
			if (!file || !this.offsetWidth)
			{
				return;
			}
			drawBar($('.parts-bar', this), file);
			var $map = $('.parts-map', this);
			if (id === openFile)
			{
				if (!$map.length)
				{
					$map = $('<div class="parts-map"><canvas></canvas><div class="parts-legend"></div></div>').appendTo(this);
				}
				drawMap($map, file, +$(this).attr('data-size'));
			}
			else
			{
				$map.remove();
			}
		});
	}

	// A canvas with the resolution of the screen
	function prepare(canvas, width, height)
	{
		var ratio = window.devicePixelRatio || 1;
		canvas.width = Math.round(width * ratio);
		canvas.height = Math.round(height * ratio);
		canvas.style.width = width + 'px';
		canvas.style.height = height + 'px';
		var context = canvas.getContext('2d');
		context.scale(ratio, ratio);
		return context;
	}

	function color(state)
	{
		return state.color || getComputedStyle(document.documentElement).getPropertyValue('--parts-waiting') || '#ccc';
	}

	function drawBar($bar, file)
	{
		var canvas = $('canvas', $bar)[0] || $('<canvas></canvas>').appendTo($bar)[0];
		var width = $bar.width();
		var context = prepare(canvas, width, BAR_HEIGHT);
		var paint = function(onlyFailed)
		{
			var start = 0;
			file.runs.forEach(function(run)
			{
				var failed = !!file.set[run[0]].optional && run[0] !== 'u';
				if (failed === onlyFailed)
				{
					context.fillStyle = color(file.set[run[0]]);
					var x = start / file.count * width;
					context.fillRect(x, 0, Math.max(run[1] / file.count * width, failed ? 2 : 0), BAR_HEIGHT);
				}
				start += run[1];
			});
		};
		// Failed parts last and at least 2 pixels wide, so a single one can be seen in a large file.
		paint(false);
		paint(true);
	}

	function drawMap($map, file, size)
	{
		var width = $map.width();
		// Always the size chosen in the menu, also if that means several parts in one square.
		var layout = { square: square[0], step: square[0] + square[1] };
		var columns = layout.columns = Math.max(Math.floor((width + square[1]) / layout.step), 1);
		layout.perSquare = Math.max(Math.ceil(file.count / (columns * MAX_ROWS)), 1);

		var shown = [];
		var part = 0;
		file.runs.forEach(function(run)
		{
			var last = Math.floor((part + run[1] - 1) / layout.perSquare);
			for (var n = Math.floor(part / layout.perSquare); n <= last; n++)
			{
				if (!shown[n] || file.set[run[0]].rank > file.set[shown[n]].rank)
				{
					shown[n] = run[0];
				}
			}
			part += run[1];
		});

		var rows = Math.ceil(shown.length / columns);
		var canvas = $('canvas', $map)[0];
		var context = prepare(canvas, width, rows * layout.step);
		var colors = {};
		file.set.list.forEach(function(state) { colors[state.key] = color(state); });
		shown.forEach(function(state, n)
		{
			context.fillStyle = colors[state];
			context.fillRect(n % columns * layout.step, Math.floor(n / columns) * layout.step, layout.square, layout.square);
		});
		$(canvas).data('layout', layout).data('shown', shown).data('size', size);

		var note = layout.perSquare === 1 ? '' : '<span class="parts-scale">' +
			I18n.translate(file.set === SETS.blocks ? 'blocks_scale' : 'parts_scale', layout.perSquare) + '</span>';
		$('.parts-legend', $map).html(legendHtml(file.set, countsOf(file), size / MB / file.count) + note);
	}

	// How many parts of a file are in which state
	function countsOf(file)
	{
		var counts = {};
		file.runs.forEach(function(run) { counts[run[0]] = (counts[run[0]] || 0) + run[1]; });
		return counts;
	}

	// Whole numbers, but "100 %" only if nothing is missing and "0 %" only if there is nothing.
	function percentOf(count, all)
	{
		var percent = Math.floor(count / all * 100);
		return (percent === 0 && count > 0 ? '< 1' : percent) + ' %';
	}

	// Each state with the number of its parts, their size and the percentage: "On disk 150 (150 MB, 22 %)".
	// "partSize" in MB, or 0 to show no sizes. With "total" the waiting parts are shown as "471 / 666", and at the end is
	// the size of a part.
	function legendHtml(set, counts, partSize, total)
	{
		var all = 0;
		for (var key in counts)
		{
			all += counts[key];
		}
		return (set || SETS.parts).list.map(function(state)
		{
			// Failures only if there are any
			var count = counts[state.key] || 0;
			if (!count && state.optional)
			{
				return '';
			}
			return '<span><i style="background:' + color(state) + '"></i>' + I18n.translate(state.text) + ' <b>' + count +
				(total && state.key === 'w' ? ' / ' + total : '') + '</b>' +
				(count && partSize ? ' <small>(' + Util.formatSizeMB(partSize * count) + ', ' + percentOf(count, all) + ')</small>' : '') +
				'</span>';
		}).join('') + (total && partSize ? '<small>' + I18n.translate('parts_size', Util.formatSizeMB(partSize)) + '</small>' : '');
	}

	// Text for the square under the mouse, empty if there is none
	function tipHtml(e, canvas, file)
	{
		var layout = $(canvas).data('layout');
		var box = canvas.getBoundingClientRect();
		var column = Math.floor((e.clientX - box.left) / layout.step);
		var n = Math.floor((e.clientY - box.top) / layout.step) * layout.columns + column;
		var state = $(canvas).data('shown')[n];
		if (!state || !file || column < 0 || column >= layout.columns || e.clientY < box.top)
		{
			return '';
		}
		// All parts but the last one have the same size, so the average is close enough.
		var first = n * layout.perSquare + 1;
		var last = Math.min(first + layout.perSquare - 1, file.count);
		var name = file.set === SETS.blocks ? 'blocks' : 'parts';
		var title = first === last ? I18n.translate(name + '_part', first, file.count) :
			I18n.translate(name + '_range', first, last, file.count);
		return '<b>' + title + '</b><br>' + I18n.translate(file.set[state].text) + ', ' +
			Util.formatSizeMB($(canvas).data('size') / MB * (last - first + 1) / file.count);
	}

	function showTip(e)
	{
		var canvas = $(e.target).closest('.parts-map').find('canvas')[0];
		var file = files[fileOf(canvas)];
		var html = file ? tipHtml(e, canvas, file) : '';
		$Tip.html(html).toggle(!!html);

		// The dialog can be moved by a CSS transformation, so the position is relative to it.
		var dialog = $Tip.parent()[0].getBoundingClientRect();
		var left = Math.min(e.clientX - dialog.left + 14, dialog.width - $Tip.outerWidth() - 8);
		$Tip.css({ left: Math.max(left, 8), top: e.clientY - dialog.top + 18 });
	}
}(jQuery));
