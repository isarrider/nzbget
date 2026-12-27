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
 * In this module:
 *   What each connection to the news servers does and which part of which file it downloads: as small squares, one for
 *   each connection, in the panel of the strip (volumestrip.js) and on the page "Connections". The page also has a row
 *   for each connection with a time line of the last minutes.
 *
 * The API method "connections" gives what has happened since the last answer. It is only asked while the panel or the page
 * is visible. The first answer has everything for the chosen time line; for a longer one all is loaded again.
 */

/*** CONNECTIONS ******************************************************/

var Connections = (new function($)
{
	'use strict';

	var REFRESH_MS = 1000;
	var RANGES = { 60: 4, 120: 4, 300: 5, 600: 5, 1800: 6 }; // the time lines in seconds, with the number of steps on the axis
	var PANEL_SECONDS = 5;        // the panel only shows the present
	var COMPLETE_MS = 300000;     // older states are thinned out to one per second, as in ConnectionLog.cpp
	var RESOLUTION_MS = 1000;
	var THIN_OUT_ANSWERS = 60;    // how often this is done
	var SPEED_ANSWERS = 4;        // the speed is the average of the last seconds
	var ROW_HEIGHT = 20;
	var CORNER = 3;
	var MIN_WIDTH = 3;            // of a missing part, which takes no time
	var MIN_BLOCK = 1.5;          // more than that is not drawn in the long time lines: the longest state of this width wins
	var MIN_ROUND = 6;            // smaller blocks have no round corners, there can be thousands of them

	// In the order of the legend. "short": over at once, so these are counted for the whole time line. "word": in the table
	var STATES = [
		{ key: 'l', color: '#3f9d4b', text: 'conn_loading' },
		{ key: 'w', color: '#f0920f', text: 'conn_waiting', word: 'conn_waits' },
		{ key: 'o', color: '#4aa8ff', text: 'conn_connecting', optional: true },
		{ key: 'm', color: '#d9403a', text: 'conn_missing', optional: true, short: true },
		{ key: 'f', color: '#8c4a9e', text: 'conn_failed', optional: true, short: true },
		{ key: 'i', color: null, text: 'conn_idle', optional: true }, // CSS variable --parts-waiting
		{ key: 'c', color: 'transparent', text: 'conn_closed', optional: true }
	];
	var STATE = {};
	STATES.forEach(function(state) { STATE[state.key] = state; });

	// Controls
	var updateTabInfo;            // of index.js
	var $Tab;
	var $Rows;
	var $Tip;

	// State
	var running = false;          // the page or the panel is visible
	var last = 0;                 // of the last answer
	var known = 0;                // how many seconds the events reach back
	var answers = 0;              // since the events were thinned out
	var time = 0;                 // of the last answer, the right end of the time lines
	var places = {};              // by server and number: { server, number, state, file, part, size, loaded, events, received }
	var files = {};               // by ID
	var seconds = 60;             // of the time lines
	var marked = '';              // the connection under the mouse, as square and as row

	this.init = function(options)
	{
		updateTabInfo = options.updateTabInfo;
		$Tab = $('#ConnectionsTab');
		$Rows = $('#Connections_Rows');
		$Tip = $('<div class="parts-tip"></div>').appendTo('body').hide();

		setSeconds(Util.getFromLocalStorage('ConnectionSeconds'));
		$('#Connections_Seconds button').on('click', function()
		{
			setSeconds($(this).attr('data-seconds'));
			Util.saveToLocalStorage('ConnectionSeconds', seconds);
			draw();
		});
		$('#VolumePanel_Connections, #VolumePanel_MoreConnections').on('click', function(e)
		{
			e.preventDefault();
			$('#VolumeBlock').removeClass('open');
			$('#ConnectionsTabLink').click();
		});
		$Tab.on('mouseover', '.conn-tile, .conn-row[data-key]', function() { mark($(this).attr('data-key')); });
		$('#Connections_Servers, #Connections_Rows').on('mouseleave', function() { mark(''); });
		$('#Connections_Servers').on('click', '.conn-tile', function()
		{
			var row = rowOf($(this).attr('data-key'))[0];
			row && row.scrollIntoView({ block: 'center', behavior: 'smooth' });
		});
		$('#ConnectionsTable_filter').val('').on('input', filterRows);
		$('#ConnectionsTable_clearfilter').on('click', function()
		{
			$('#ConnectionsTable_filter').val('');
			filterRows();
		});
		$Rows.on('mousemove', 'canvas', showTip);
		$Rows.on('mouseleave', 'canvas', function() { $Tip.hide(); });
		$(window).on('resize', function() { if (running) draw(); });
		$(document).on('visibilitychange', this.check);
		Status.subscribe({ update: drawBadge });
	};

	// Called when the page or the panel was opened. Closing them needs no call.
	this.check = function()
	{
		if (!running && isVisible())
		{
			running = true;
			last = 0;
			known = 0;
			places = {};
			files = {};
			load();
		}
	};

	this.processShortcut = function(key)
	{
		switch (key)
		{
			case 'Shift+F': $('#ConnectionsTable_filter').focus(); return true;
			case 'Shift+C': $('#ConnectionsTable_clearfilter').click(); return true;
		}
	};

	function isVisible()
	{
		return !document.hidden && ($Tab.hasClass('active') || isPanelOpen());
	}

	function isPanelOpen()
	{
		return $('#VolumeBlock').hasClass('open');
	}

	function setSeconds(value)
	{
		seconds = RANGES[value] ? +value : 60;
		$('#Connections_Seconds button').each(function()
		{
			$(this).toggleClass('btn-active', +$(this).attr('data-seconds') === seconds);
		});
	}

	/*** DATA ***********************************************************/

	function load()
	{
		var wanted = $Tab.hasClass('active') ? seconds : PANEL_SECONDS;
		var all = wanted > known;
		RPC.call('connections', [all ? 0 : last, Math.max(wanted, known)], function(answer)
		{
			if (all)
			{
				known = wanted;
				Object.keys(places).forEach(function(key) { places[key].events = []; });
			}
			loaded(answer);
			next();
		}, next);
	}

	function next()
	{
		setTimeout(function()
		{
			running = isVisible();
			running ? load() : $Tip.hide();
		}, REFRESH_MS);
	}

	function loaded(answer)
	{
		time = Date.now();
		if (answer.Last < last) // the program was started again: all that has happened comes with the next answer
		{
			places = {};
			last = 0;
			known = 0;
			return;
		}
		last = answer.Last;
		answers = (answers + 1) % THIN_OUT_ANSWERS;
		answer.Files.forEach(function(file)
		{
			// The number of parts is 0 when the file is finished.
			file.Parts = file.Parts || (files[file.ID] || {}).Parts || 0;
			files[file.ID] = file;
		});
		answer.Connections.forEach(function(connection)
		{
			var key = connection.ServerID + '-' + connection.Number;
			var place = places[key] = places[key] || { server: connection.ServerID, number: connection.Number, events: [], received: [] };
			place.state = connection.State;
			place.file = connection.FileID;
			place.part = connection.Part;
			place.size = connection.Size;
			place.loaded = connection.Loaded;
			place.received.push([time, connection.ReceivedHi * 4294967296 + connection.ReceivedLo]);
			place.received.splice(0, place.received.length - SPEED_ANSWERS);
			connection.Events && connection.Events.split(';').forEach(function(text)
			{
				var event = text.split(',');
				place.events.push({ time: time - event[0], state: event[1], file: +event[2], part: +event[3] });
			});
			if (answers === 0)
			{
				place.events = thinOut(place.events, COMPLETE_MS, RESOLUTION_MS);
			}
			// The first one can be older than the time line, because it reaches into it.
			var old = 0;
			while (old + 1 < place.events.length && place.events[old + 1].time < time - known * 1000)
			{
				old++;
			}
			place.events.splice(0, old);
		});
		draw();
	}

	// Of the states that begin within the time "resolution" only the longest one stays, in the place of all of them. A
	// missing or damaged part always stays. Only states that are older than "age" are changed.
	function thinOut(events, age, resolution)
	{
		var result = [];
		events.forEach(function(event, i)
		{
			var previous = result[result.length - 1];
			var end = i + 1 < events.length ? events[i + 1].time : time;
			if (previous && end < time - age && !STATE[event.state].short && !STATE[previous.state].short &&
				event.time - previous.time < resolution)
			{
				if (end - event.time > event.time - previous.time)
				{
					result[result.length - 1] = { time: previous.time, state: event.state, file: event.file, part: event.part };
				}
				return;
			}
			result.push(event);
		});
		return result;
	}

	function speedOf(place)
	{
		var first = place.received[0];
		var newest = place.received[place.received.length - 1];
		return newest[0] > first[0] ? (newest[1] - first[1]) / (newest[0] - first[0]) * 1000 : 0;
	}

	function configured(server)
	{
		return server.Active ? parseInt(Options.option('Server' + server.ID + '.Connections')) || 0 : 0;
	}

	// The number in the menu: how many connections are downloading. It is blue if these are all.
	function drawBadge(status)
	{
		var count = status.ConnectionCount;
		var all = status.NewsServers.reduce(function(sum, server) { return sum + configured(server); }, 0);
		$('#ConnectionsTabBadge').toggle(count > 0);
		$('#ConnectionsTabBadgeEmpty').toggle(count === 0);
		updateTabInfo($('#ConnectionsTabBadge'), { available: count, total: Math.max(all, count) });
	}

	// The servers in use with all their connections; the ones that were never opened are closed.
	function servers()
	{
		var list = [];
		var status = Status.getStatus();
		(status ? status.NewsServers : []).forEach(function(server)
		{
			var tiles = [];
			var count = configured(server);
			for (var number = 1; number <= count || places[server.ID + '-' + number]; number++)
			{
				var place = places[server.ID + '-' + number];
				if (number <= count || place.state !== 'c')
				{
					tiles.push(place || { server: server.ID, number: number, state: 'c', events: [], received: [[0, 0]] });
				}
			}
			if (tiles.length > 0)
			{
				list.push({ id: server.ID, name: nameOf(server.ID), tiles: tiles });
			}
		});
		return list;
	}

	function nameOf(id)
	{
		return Options.option('Server' + id + '.Name') || Options.option('Server' + id + '.Host') || I18n.translate('conn_server', id);
	}

	/*** DRAWING ********************************************************/

	function colorOf(key)
	{
		return STATE[key].color || getComputedStyle(document.documentElement).getPropertyValue('--parts-waiting') || '#ccc';
	}

	function keyOf(place)
	{
		return place.server + '-' + place.number;
	}

	function rowOf(key)
	{
		return $Rows.children().filter(function() { return $(this).attr('data-key') === key; });
	}

	function partText(event)
	{
		var file = files[event.file];
		return !event.part ? '' : file && file.Parts ? I18n.translate('parts_part', event.part, file.Parts) :
			I18n.translate('conn_part', event.part);
	}

	function fileText(event)
	{
		var file = files[event.file];
		return file ? file.Filename : '';
	}

	function wordOf(place)
	{
		var state = STATE[place.state];
		return I18n.translate(state.word || state.text);
	}

	function percentOf(place)
	{
		return place.state === 'l' && place.size > 0 ? Math.min(Math.floor(place.loaded / place.size * 100), 100) : 0;
	}

	// "30 s" or "5 min"
	function timeText(value)
	{
		return value % 60 === 0 && value > 0 ? I18n.translate('conn_minutes', value / 60) : I18n.translate('conn_seconds', value);
	}

	function mark(key)
	{
		marked = key;
		$('.conn-tile, .conn-row', $Tab).removeClass('conn-marked').filter(function() { return key && $(this).attr('data-key') === key; })
			.addClass('conn-marked');
	}

	function draw()
	{
		var list = servers();
		if (isPanelOpen())
		{
			$('#VolumePanel_Connections').html(legendHtml(list)).append(list.map(tiles));
		}
		if ($Tab.hasClass('active'))
		{
			$('#Connections_Legend').html(legendHtml(list));
			$('#Connections_Servers').empty().append(list.map(function(server)
			{
				var loading = server.tiles.filter(function(place) { return place.state === 'l' || place.state === 'w'; }).length;
				var speed = server.tiles.reduce(function(sum, place) { return sum + speedOf(place); }, 0);
				return $('<div class="conn-server"></div>').append($('<b></b>').text(server.name),
					$('<small></small>').text(I18n.translate('conn_busy', loading, server.tiles.length) + ' · ' + Util.formatSpeed(speed)), tiles(server));
			}));
			setWidths(list, list.length > 1);
			drawAxis();
			drawRows(list, list.length > 1);
			mark(marked);
		}
	}

	// Each state with the number of connections. It explains the colors too. No names in it, so HTML is safe.
	function legendHtml(list)
	{
		var counts = {};
		list.forEach(function(server)
		{
			server.tiles.forEach(function(place)
			{
				counts[place.state] = (counts[place.state] || 0) + (STATE[place.state].short ? 0 : 1);
				place.events.forEach(function(event)
				{
					if (STATE[event.state].short && event.time >= time - seconds * 1000)
					{
						counts[event.state] = (counts[event.state] || 0) + 1;
					}
				});
			});
		});
		return '<div class="parts-legend">' + STATES.map(function(state)
		{
			return !counts[state.key] && state.optional ? '' : '<span><i class="conn-color-' + state.key + '" style="background:' +
				colorOf(state.key) + '"></i>' + I18n.translate(state.text) + ' <b>' + (counts[state.key] || 0) + '</b></span>';
		}).join('') + '</div>';
	}

	// A loading part fills its square from below. A missing or damaged part is over at once, so it is shown until the next
	// answer.
	function tiles(server)
	{
		return $('<div class="conn-tiles"></div>').append(server.tiles.map(function(place)
		{
			var problem = place.events.filter(function(event) { return STATE[event.state].short && event.time > time - REFRESH_MS; }).pop();
			var state = problem ? problem.state : place.state;
			var details = [server.name + ' #' + place.number, I18n.translate(STATE[state].text), partText(problem || place), fileText(problem || place)];
			return $('<i class="conn-tile"><i></i></i>').attr({ 'data-key': keyOf(place), 'data-state': state, title: details.filter(Boolean).join('\n') })
				.children().css({ background: colorOf(state), height: (state === 'l' ? percentOf(place) : 100) + '%' }).end();
		}));
	}

	function drawAxis()
	{
		var $axis = $('#Connections_Axis').empty();
		var steps = RANGES[seconds];
		$Rows.css('--conn-steps', steps);
		$('#Connections_Last').text(I18n.translate('conn_last', seconds / 60));
		for (var i = steps; i >= 0; i--)
		{
			$axis.append($('<span></span>').text(i === 0 ? I18n.translate('volume_now') : timeText(seconds * i / steps)));
		}
	}

	// Each row is a grid of its own, so the columns get their width here. The names of the files stay on one line: the
	// column is as wide as the longest one, but the time line keeps most of the space (see style.css).
	function setWidths(list, withServer)
	{
		var longest = Math.max.apply(null, list.map(function(server) { return withServer ? server.name.length + 1 : 0; }).concat(0));
		$Tab.css('--conn-number', Math.min(longest + 4, 18) + 'ch');

		var names = {};
		list.forEach(function(server) { server.tiles.forEach(function(place) { names[fileText(place)] = true; }); });
		var context = document.createElement('canvas').getContext('2d');
		context.font = getComputedStyle($Tab[0]).font;
		var widths = Object.keys(names).map(function(name) { return context.measureText(name).width; });
		$Tab.css('--conn-file', Math.ceil(Math.max.apply(null, widths.concat(0))) + 2 + 'px');
	}

	// The rows stay when they are drawn again, so that the tip and the scroll position are kept.
	function drawRows(list, withServer)
	{
		var previous = null;
		var used = {};
		var lines = [];
		list.forEach(function(server)
		{
			server.tiles.forEach(function(place)
			{
				// a connection that was closed some time ago has no row any more
				if (place.events.length === 0 || (place.state === 'c' && place.events[place.events.length - 1].time < time - seconds * 1000))
				{
					return;
				}
				var key = keyOf(place);
				var $row = rowOf(key);
				if (!$row.length)
				{
					$row = $('<div class="conn-row"><span class="conn-number"></span><span class="conn-state"><i></i><span></span></span>' +
						'<span class="conn-speed"></span><span class="conn-file"></span><span class="conn-part"><span></span><span class="conn-bar"><i></i></span></span>' +
						'<canvas></canvas></div>').attr('data-key', key);
					previous ? $row.insertAfter(previous) : $row.prependTo($Rows);
				}
				previous = $row;
				used[key] = true;

				$('.conn-number', $row).text((withServer ? server.name + ' ' : '') + place.number);
				$('.conn-state > i', $row).css('background', colorOf(place.state));
				$('.conn-state > span', $row).text(wordOf(place));
				$('.conn-speed', $row).text(speedOf(place) > 0 ? Util.formatSpeed(speedOf(place)) : '');
				$('.conn-file', $row).text(fileText(place)).attr('title', fileText(place));
				$('.conn-part', $row).css('visibility', place.part ? '' : 'hidden').attr('title', place.part ? partText(place) + ', ' + percentOf(place) + ' %' : '');
				$('.conn-part > span:first-child', $row).text(place.part + (files[place.file] && files[place.file].Parts ? ' / ' + files[place.file].Parts : ''));
				$('.conn-bar > i', $row).css({ width: percentOf(place) + '%', background: colorOf('l') });
				lines.push([$('canvas', $row)[0], place]);
			});
		});
		$Rows.children().filter(function() { return !used[$(this).attr('data-key')]; }).remove();
		filterRows();
		$('#Connections_None').toggle(!previous);
		$('#Connections_Head').toggle(!!previous);
		lines.forEach(function(line) { drawTimeLine(line[0], line[1]); }); // before that they have no width
	}

	// Only rows with all words: name of the server or file, number of the connection or part
	function filterRows()
	{
		var words = $('#ConnectionsTable_filter').val().toLowerCase().split(/\s+/);
		$Rows.children().each(function()
		{
			var text = $(this).text().toLowerCase();
			$(this).toggle(words.every(function(word) { return text.indexOf(word) > -1; }));
		});
	}

	function drawTimeLine(canvas, place)
	{
		var width = $('#Connections_Axis').width();
		var context = FileParts.prepare(canvas, width, ROW_HEIGHT);
		var scale = width / (seconds * 1000);
		var start = time - seconds * 1000;
		var bars = [];
		var events = thinOut(place.events, 0, MIN_BLOCK / scale);
		events.forEach(function(event, i)
		{
			var end = i + 1 < events.length ? events[i + 1].time : time;
			var left = Math.max((event.time - start) * scale, 0);
			var right = (end - start) * scale;
			if (STATE[event.state].short)
			{
				right = Math.max(right, left + MIN_WIDTH);
			}
			if (right > 0 && event.state !== 'c')
			{
				bars.push({ left: left, right: right, event: event, time: end - event.time });
			}
		});

		context.font = '11px ' + getComputedStyle(canvas).fontFamily;
		context.textAlign = 'center';
		context.textBaseline = 'middle';
		// the short ones last, so that nothing covers them
		[false, true].forEach(function(short)
		{
			bars.forEach(function(bar)
			{
				if (!!STATE[bar.event.state].short !== short)
				{
					return;
				}
				context.fillStyle = colorOf(bar.event.state);
				// a gap between two parts, if there is space for it
				var width = bar.right - bar.left;
				width = Math.max(width - (width > 10 ? 2 : width > 2.5 ? 1 : 0), 0.5);
				if (width < MIN_ROUND || !context.roundRect) // the second one for older browsers
				{
					context.fillRect(bar.left, 0, width, ROW_HEIGHT);
					return;
				}
				context.beginPath();
				context.roundRect(bar.left, 0, width, ROW_HEIGHT, CORNER);
				context.fill();
				if (bar.event.state === 'l' && bar.right - bar.left > context.measureText(bar.event.part).width + 6)
				{
					context.fillStyle = '#fff';
					context.fillText(bar.event.part, (bar.left + bar.right) / 2, ROW_HEIGHT / 2 + 1);
				}
			});
		});
		$(canvas).data('bars', bars);
	}

	function showTip(e)
	{
		var x = e.clientX - this.getBoundingClientRect().left;
		var bar = ($(this).data('bars') || []).filter(function(bar) { return x >= bar.left && x < bar.right; }).pop();
		if (!bar)
		{
			$Tip.hide();
			return;
		}
		var lines = [partText(bar.event) || I18n.translate(STATE[bar.event.state].text), fileText(bar.event),
			bar.event.part ? I18n.translate(STATE[bar.event.state].text) + (STATE[bar.event.state].short ? '' : ', ' +
				I18n.translate('conn_seconds', Util.round1(bar.time / 1000))) : ''];
		$Tip.empty().append(lines.filter(Boolean).map(function(line, i) { return $(i ? '<div></div>' : '<b></b>').text(line); })).show()
			.css({ position: 'fixed', top: e.clientY + 18, left: Math.max(Math.min(e.clientX + 14, window.innerWidth - $Tip.outerWidth() - 8), 8) });
	}
}(jQuery));
