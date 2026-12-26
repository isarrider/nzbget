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
 * Speed and downloaded volumes: a strip below the top bar of all pages with a few numbers and a small graph, and a panel
 * with more numbers and a larger graph that opens with a click. The graph in the strip shows the speed of each second or
 * the volume of each day. On phones there is only a button next to "RSS Feeds". What is shown can be chosen in the menu
 * "Appearance" ("Strip").
 *
 * The numbers are the same as on the page "Status and Statistics", which are loaded with each refresh anyway.
 */

/*** VOLUME STRIP *******************************************************/

var VolumeStrip = (new function($)
{
	'use strict';

	// One second or day in the strip: width of the bar and of the gap in pixels
	var BARS = { thin: [1, 0], medium: [2, 1], wide: [4, 1] };
	var MAX_DAYS = 370;       // more is not shown, also on very wide pages
	var MAX_SECONDS = 3600;
	var AVERAGE_SECONDS = 30; // for the speed, the same as in the program (StatMeter) and in the Windows tray
	var GOOD_WIDTH = 225;     // of the graph; with less space there are fewer numbers
	var QUOTA_WARNING = 0.9;  // the volume is orange if more than this part of the quota is used
	// "Auto": the same colors as the speed in the Windows tray
	var COLORS = [[240, 68, 56], [255, 154, 31], [245, 200, 30], [61, 196, 90]];
	var LIVE_SECONDS = 120;   // in the panel
	var STRIP_HEIGHT = 18;
	var PANEL_HEIGHT = 170;
	var MONTHS_FROM = 62;     // "All" shows months if there are more days than this
	var MS_PER_DAY = 1000 * 60 * 60 * 24;

	// Controls
	var $Block;
	var $Strip;
	var $StripText;
	var $StripTime;
	var $StripGraph;
	var $Panel;
	var $PanelGraph;

	// State
	var mode = 'speed';       // speed or days (what the strip shows), button or off
	var range = 'MONTH';
	var volume = null;        // sum of all servers
	var hovered = -1;
	var speeds = {};          // bytes of each second, the key is the time of the server in seconds
	var lastSecond = 0;       // the newest second that is over
	var sums = [];            // for averageSpeed
	var counts = [];
	var options = { StripBars: 'wide', StripNumbers: 'all', StripColor: 'speed' };

	this.init = function()
	{
		$Block = $('#VolumeBlock');
		$Strip = $('#VolumeStrip');
		$StripText = $('#VolumeStrip_Text');
		$StripTime = $('#VolumeStrip_Time');
		$StripGraph = $('#VolumeStrip_Graph');
		$Panel = $('#VolumePanel');
		$PanelGraph = $('#VolumePanel_Graph');

		var saved = Util.getFromLocalStorage('VolumeRange');
		if ($('#VolumePanel_Ranges button[data-range="' + saved + '"]').length > 0)
		{
			range = saved;
		}

		$Panel.on('click', function(e) { e.stopPropagation(); }); // keeps the panel open
		$('#VolumePanel_Ranges button').on('click', function()
		{
			range = $(this).attr('data-range');
			Util.saveToLocalStorage('VolumeRange', range);
			hovered = -1;
			drawPanel();
		});
		$('#VolumePanel_More').on('click', function(e)
		{
			e.preventDefault();
			$Block.removeClass('open');
			Statistics.showVolumes();
		});
		$('#VolumeBlock > button').on('click', function()
		{
			hovered = -1;
			setTimeout(function() // after the panel was opened, before that it has no width
			{
				drawPanel();
				Connections.check();
			}, 0);
		});
		$PanelGraph.on('mousemove', function(e) { hover($(e.target).attr('data-index')); });
		$PanelGraph.on('mouseleave', function() { hover(undefined); });

		// The server only knows the last minute, so the speeds are kept when the page is loaded again.
		speeds = loadSpeeds();
		$(window).on('pagehide', saveSpeeds);

		$(window).on('resize', redraw);
		$('#DownloadsTabLink').on('shown', redraw); // without a visible page there is no width
		I18n.subscribe(redraw);
	};

	// Called with the new statistics; the first entry is the sum of all servers.
	this.update = function(volumes)
	{
		volume = volumes && volumes[0] && volumes[0].BytesPerDays && volumes[0].DaySlot >= 0 ? volumes[0] : null;
		if (volume)
		{
			addSpeeds();
		}
		if (!document.hidden)
		{
			redraw();
		}
	};

	this.setMode = function(value)
	{
		mode = value;
		redraw();
	};

	// StripBars, StripNumbers or StripColor
	this.setOption = function(name, value)
	{
		options[name] = value;
		redraw();
	};

	function redraw()
	{
		if (!$Block)
		{
			return; // the setting is applied before "init"
		}
		$Block.toggleClass('strip-color-green', options.StripColor === 'green');
		if (!volume || mode === 'off')
		{
			$Block.hide().removeClass('open');
			place(false);
			return;
		}
		$Block.css('display', '');
		drawStrip();
		drawPanel();
	}

	/*** NUMBERS ********************************************************/

	function loadSpeeds()
	{
		try
		{
			return JSON.parse(sessionStorage.getItem('StripSpeeds')) || {};
		}
		catch (e)
		{
			return {}; // no access or damaged, then the graph starts with the last minute
		}
	}

	function saveSpeeds()
	{
		try
		{
			sessionStorage.setItem('StripSpeeds', JSON.stringify(speeds));
		}
		catch (e)
		{
		}
	}

	// The server has the last 60 seconds. They are collected here, so that the graph can show a longer time. This also
	// fills the gaps if the page is refreshed less often than once per second.
	function addSpeeds()
	{
		var time = volume.DataTime;
		var seconds = volume.BytesPerSeconds || [];
		var status = Status.getStatus();
		// Without downloads the statistics are not updated, then the time comes from the status.
		var now = Math.max(time, status ? status.ServerTime : 0);
		if (now < lastSecond - 60)
		{
			speeds = {}; // the clock was set back
		}
		lastSecond = now - 1;
		for (var i = 0; i < seconds.length; i++)
		{
			if (time - i <= lastSecond) // the current second is not over yet
			{
				speeds[time - i] = seconds[(volume.SecSlot - i + seconds.length) % seconds.length].SizeLo;
			}
		}
		for (var second = time + 1; second <= lastSecond; second++)
		{
			speeds[second] = 0;
		}
		for (var key in speeds)
		{
			if (key < lastSecond - MAX_SECONDS)
			{
				delete speeds[key];
			}
		}
		addUp();
	}

	// The page only knows the seconds since it was opened and those of the minute before. For older ones the program has the
	// volumes of the last 60 minutes, so the graph is full from the start. "undefined" if nothing is known.
	function bytesOf(second)
	{
		if (speeds[second] !== undefined)
		{
			return speeds[second];
		}
		var minutes = volume.BytesPerMinutes || [];
		var ago = Math.floor(volume.DataTime / 60) - Math.floor(second / 60);
		if (ago <= 0 || ago >= minutes.length)
		{
			return undefined;
		}
		var minute = minutes[(volume.MinSlot - ago + minutes.length) % minutes.length];
		return Util.joinInt64(minute.SizeHi, minute.SizeLo) / 60;
	}

	// Sum and number of all seconds before each one. With them the average of any range is a single subtraction; the graph
	// needs thousands of averages every second.
	function addUp()
	{
		sums = [0];
		counts = [0];
		for (var i = 0; i <= MAX_SECONDS; i++)
		{
			var size = bytesOf(lastSecond - MAX_SECONDS + i);
			sums.push(sums[i] + (size || 0));
			counts.push(counts[i] + (size === undefined ? 0 : 1));
		}
	}

	// "null" for seconds about which nothing is known
	function secondBars(count)
	{
		var bars = [];
		var full = fullSpeed();
		for (var second = lastSecond - count + 1; second <= lastSecond; second++)
		{
			var size = averageSpeed(second);
			bars.push({ size: size, live: true, top: full, level: full > 0 && size > 0 ? Math.min(size / full, 1) : null });
		}
		return bars;
	}

	// The data arrives in bursts, so one second can have several times the speed of the connection and the next one almost
	// nothing. So the graph shows the average of the last seconds, like the number next to it and the icon in the Windows
	// tray.
	function averageSpeed(second)
	{
		var to = second - (lastSecond - MAX_SECONDS) + 1;
		var from = Math.max(to - AVERAGE_SECONDS, 0);
		var count = counts[to] - counts[from];
		return count > 0 ? (sums[to] - sums[from]) / count : null;
	}

	// What counts as full speed, like in the tray: the speed limit, or the highest speed so far. The program knows the
	// last hour by minutes, so a page that was just opened does not take a slow download for a fast one.
	function fullSpeed()
	{
		var status = Status.getStatus();
		if (status && status.DownloadLimit > 0)
		{
			return status.DownloadLimit;
		}
		var full = 0;
		for (var second = lastSecond - MAX_SECONDS; second <= lastSecond; second++)
		{
			full = Math.max(full, averageSpeed(second));
		}
		return full;
	}

	// In bytes per second, for the steps of the speed limit (controlpanel.js). It is kept in the browser, because nobody can
	// tell how fast the connection is while there is a limit.
	this.highestSpeed = function()
	{
		var highest = +Util.getFromLocalStorage('HighestSpeed') || 0;
		var status = Status.getStatus();
		if (volume && !(status && status.DownloadLimit > 0) && fullSpeed() > highest)
		{
			highest = Math.round(fullSpeed());
			Util.saveToLocalStorage('HighestSpeed', highest);
		}
		return highest;
	};

	// Size of a day in MB. "SizeLo" is exact but only for small sizes, see "size64" in statistics.js.
	function sizeOf(day)
	{
		return !day ? 0 : day.SizeMB < 2000 ? day.SizeLo / 1024 / 1024 : day.SizeMB;
	}

	// All days are counted from 1 January 1970, like in the statistics.
	function lastDay()
	{
		return volume.FirstDay + volume.DaySlot;
	}

	function sizeOfDay(day)
	{
		return day < volume.FirstDay || day > lastDay() ? 0 : sizeOf(volume.BytesPerDays[day - volume.FirstDay]);
	}

	function sumFrom(firstDay)
	{
		var sum = 0;
		for (var day = Math.max(firstDay, volume.FirstDay); day <= lastDay(); day++)
		{
			sum += sizeOfDay(day);
		}
		return sum;
	}

	// First days of the current week, month and year. The week begins on Sunday, like on
	// the page "Status and Statistics" (datetime.js).
	function periods()
	{
		var today = new Date(lastDay() * MS_PER_DAY);
		var year = today.getUTCFullYear();
		return {
			today: lastDay(),
			week: lastDay() - today.getUTCDay(),
			month: Date.UTC(year, today.getUTCMonth(), 1) / MS_PER_DAY,
			year: Date.UTC(year, 0, 1) / MS_PER_DAY
		};
	}

	function dayText(day)
	{
		return Util.formatDay(new Date(day * MS_PER_DAY), true);
	}

	function days(firstDay)
	{
		var bars = [];
		for (var day = firstDay; day <= lastDay(); day++)
		{
			bars.push({ size: sizeOfDay(day), day: day });
		}
		return bars;
	}

	function months(firstDay)
	{
		var bars = [];
		var month = -1;
		for (var day = firstDay; day <= lastDay(); day++)
		{
			var date = new Date(day * MS_PER_DAY);
			if (date.getUTCMonth() !== month)
			{
				month = date.getUTCMonth();
				bars.push({ size: 0, day: day, month: true });
			}
			bars[bars.length - 1].size += sizeOfDay(day);
		}
		return bars;
	}

	function panelBars()
	{
		switch (range)
		{
			case 'LIVE':
				return secondBars(LIVE_SECONDS);
			case 'WEEK':
				return days(lastDay() - 6);
			case 'YEAR':
				var today = new Date(lastDay() * MS_PER_DAY);
				return months(Date.UTC(today.getUTCFullYear(), today.getUTCMonth() - 11, 1) / MS_PER_DAY);
			case 'ALL':
				return volume.DaySlot < MONTHS_FROM ? days(volume.FirstDay) : months(volume.FirstDay);
			default:
				return days(lastDay() - 29);
		}
	}

	function barText(bar)
	{
		return bar.month ?
			new Intl.DateTimeFormat(I18n.getLocale(), { year: 'numeric', month: 'short', timeZone: 'UTC' })
				.format(new Date(bar.day * MS_PER_DAY)) :
			dayText(bar.day);
	}

	/*** DRAWING ********************************************************/

	function highestOf(bars)
	{
		var highest = 0;
		bars.forEach(function(bar) { highest = Math.max(highest, bar.size); });
		return highest > 0 && bars[0].top > 0 ? bars[0].top : highest; // a speed is a part of the full speed, like in the tray
	}

	// Also a second or day without downloads has a thin line, so that the bars can be counted.
	function heightOf(bar, highest, height)
	{
		return bar.size === null ? 0 : highest > 0 ? Math.max(Math.min(bar.size / highest, 1) * height, 1) : 1;
	}

	// With the color "Auto", otherwise nothing: then the color comes from the theme.
	function barColor(bar, highest)
	{
		return options.StripColor !== 'speed' || !(highest > 0) ? '' :
			bar.size > 0 ? colorOf(bar.live ? bar.level : bar.size / highest) : '#999';
	}

	// The current day has its own color, because it is not over yet.
	function isNow(bar, index, bars)
	{
		return index === bars.length - 1 && !bar.live;
	}

	// Bars as SVG. Only numbers go into it, no texts. With "areas" the whole column of a bar reacts to the mouse.
	function barsSvg(bars, width, height, gap, areas)
	{
		var highest = highestOf(bars);
		var step = (width + gap) / bars.length;
		var svg = '<svg width="' + width + '" height="' + height + '" aria-hidden="true">';
		bars.forEach(function(bar, index)
		{
			var barHeight = heightOf(bar, highest, height);
			var x = (index * step).toFixed(2);
			var color = barColor(bar, highest);
			svg += '<rect class="volume-bar' + (isNow(bar, index, bars) ? ' volume-bar--now' : '') + '"' +
				(color ? ' style="fill:' + color + '"' : '') + ' x="' + x + '" y="' +
				(height - barHeight).toFixed(2) + '" width="' + Math.max(step - gap, 1).toFixed(2) + '" height="' +
				barHeight.toFixed(2) + '"></rect>';
			if (areas)
			{
				svg += '<rect class="volume-bar-area" data-index="' + index + '" x="' + x + '" y="0" width="' +
					step.toFixed(2) + '" height="' + height + '"></rect>';
			}
		});
		return svg + '</svg>';
	}

	// From red (0) through orange and yellow to green (1)
	function colorOf(part)
	{
		var position = part * (COLORS.length - 1);
		var step = Math.min(Math.floor(position), COLORS.length - 2);
		return 'rgb(' + COLORS[step].map(function(value, i)
		{
			return Math.round(value + (COLORS[step + 1][i] - value) * (position - step));
		}).join(',') + ')';
	}

	function currentSpeed()
	{
		var status = Status.getStatus();
		return Util.formatSpeed(!status || status.ServerStandBy ? 0 : status.DownloadRate);
	}

	// The strip is below the top bar on all pages, the button is next to the button "RSS Feeds".
	function place(asStrip)
	{
		if (asStrip !== $Block.parent().is('#StripRow'))
		{
			asStrip ? $Block.appendTo('#StripRow') : $Block.insertBefore('#DownloadsRecordsPerPageBlockPhone');
		}
		$('#StripRow').toggle(asStrip);
		$('html').toggleClass('has-strip', asStrip); // the pages are lower then
	}

	function drawStrip()
	{
		var live = mode === 'speed';
		var asStrip = (live || mode === 'days') && !UISettings.miniTheme;
		place(asStrip);
		if (!asStrip || !$Block.is(':visible'))
		{
			return;
		}

		var first = periods();
		$StripText.empty();
		if (live)
		{
			// a fixed width, otherwise the strip would move with each change of the speed
			addText('volume_speed', currentSpeed()).addClass('volume-strip__speed');
		}
		addVolume('stat_today', sumFrom(first.today), 'DailyQuota');
		if (!live)
		{
			addText('stat_this_week', Util.formatSizeMB(sumFrom(first.week)));
		}
		addVolume('stat_this_month', sumFrom(first.month), 'MonthlyQuota');
		if (options.StripNumbers !== 'all')
		{
			$StripText.children().slice(options.StripNumbers === 'one' ? 1 : 0).remove();
		}
		$StripText.toggle(options.StripNumbers !== 'none');

		$StripGraph.empty();
		var bar = BARS[options.StripBars];
		var max = live ? MAX_SECONDS : MAX_DAYS;
		var fitting = function(width) { return Math.min(Math.floor(width / (bar[0] + bar[1])), max); };
		showTime(live, fitting($StripGraph.width())); // it needs space too, so it has to be there before the width is asked
		var width = $StripGraph.width();
		for (var i = $StripText.children().length - 1; i > 0 && width < GOOD_WIDTH; i--)
		{
			$StripText.children().eq(live ? i : 1).remove(); // fewer numbers make place for more bars
			width = $StripGraph.width();
		}
		var count = fitting(width);
		showTime(live, count);
		if (count > 0)
		{
			// on very wide pages the bars are wider, there is nothing more to show
			var barWidth = count === max ? width / count - bar[1] : bar[0];
			$StripGraph.append(barsCanvas(live ? secondBars(count) : days(lastDay() - count + 1), barWidth, bar[1], STRIP_HEIGHT));
		}
	}

	// How much time the graph shows
	function showTime(live, count)
	{
		var text = I18n.translate(live ? 'strip_last_minutes' : 'strip_last_days', live ? Math.max(Math.round(count / 60), 1) : count);
		if ($StripTime.text() !== text)
		{
			$StripTime.text(text);
		}
	}

	// The strip can have thousands of bars and is drawn every second. On a canvas this takes much less time than as SVG.
	function barsCanvas(bars, barWidth, gap, height)
	{
		var scale = window.devicePixelRatio || 1;
		var width = bars.length * (barWidth + gap) - gap;
		var canvas = $('<canvas aria-hidden="true">').attr({ width: Math.round(width * scale), height: Math.round(height * scale) })
			.css({ width: width, height: height })[0];
		var context = canvas.getContext('2d');
		var style = window.getComputedStyle($Block[0]);
		var highest = highestOf(bars);
		bars.forEach(function(bar, index)
		{
			// whole pixels of the screen, so that the bars are sharp
			var x = Math.round(index * (barWidth + gap) * scale);
			var right = Math.round((index * (barWidth + gap) + barWidth) * scale);
			var barHeight = Math.round(heightOf(bar, highest, height) * scale);
			context.fillStyle = barColor(bar, highest) ||
				style.getPropertyValue(isNow(bar, index, bars) ? '--volume-bar-now' : '--volume-bar');
			context.fillRect(x, canvas.height - barHeight, Math.max(right - x, 1), barHeight);
		});
		return canvas;
	}

	function addText(name, value)
	{
		return $('<span>').text(I18n.translate(name) + ' ').append($('<b>').text(value)).appendTo($StripText);
	}

	// With a quota (option "DailyQuota" or "MonthlyQuota") also the quota, and as tooltip what is left of it
	function addVolume(name, volume, option)
	{
		var quota = parseInt(Options.option(option)) || 0;
		var status = Status.getStatus();
		if (quota <= 0 || !status)
		{
			addText(name, Util.formatSizeMB(volume));
			return;
		}

		// The number the program compares with the quota. The month can start at another day (option "QuotaStartDay").
		var daily = option === 'DailyQuota';
		var used = daily ? status.DaySizeMB : status.MonthSizeMB;
		var otherMonth = !daily && Options.option('QuotaStartDay') !== '1';
		addText(otherMonth ? 'stat_dialog_billing_month' : name, I18n.translate('strip_of_quota', Util.formatSizeMB(used), Util.formatSizeMB(quota)))
			.attr('title', used >= quota ? I18n.translate('stat_quota_used_up') : I18n.translate('strip_quota_left', Util.formatSizeMB(quota - used)))
			.toggleClass('txt-important', used >= quota)
			.toggleClass('txt-warning', used < quota && used >= quota * QUOTA_WARNING);
	}

	function drawPanel()
	{
		if (!volume || !$Block.hasClass('open'))
		{
			return;
		}

		var first = periods();
		$('#VolumePanel_Today').text(Util.formatSizeMB(sumFrom(first.today)));
		$('#VolumePanel_Week').text(Util.formatSizeMB(sumFrom(first.week)));
		$('#VolumePanel_Month').text(Util.formatSizeMB(sumFrom(first.month)));
		$('#VolumePanel_Year').text(Util.formatSizeMB(sumFrom(first.year)));
		$('#VolumePanel_Ranges button').each(function()
		{
			$(this).toggleClass('btn-active', $(this).attr('data-range') === range);
		});

		var bars = panelBars();
		var width = Math.floor($PanelGraph.width());
		$PanelGraph.html(barsSvg(bars, width, PANEL_HEIGHT, bars.length > 60 ? 1 : 3, true));
		showTexts(bars);
	}

	// Below the graph: first and last day and between them the best one, or the one under the mouse
	function showTexts(bars)
	{
		var best = bars[0];
		bars.forEach(function(bar)
		{
			if (bar.size > best.size)
			{
				best = bar;
			}
		});

		$('.volume-bar', $PanelGraph).removeClass('volume-bar--hover').eq(hovered).toggleClass('volume-bar--hover', hovered >= 0);
		var bar = hovered >= 0 ? bars[hovered] : null;
		if (best.live)
		{
			$('#VolumePanel_First').text(I18n.translate('volume_2_minutes_ago'));
			$('#VolumePanel_Last').text(I18n.translate('volume_now'));
			$('#VolumePanel_Info').text(bar && bar.size !== null ? Util.formatSpeed(bar.size) :
				I18n.translate('volume_highest', Util.formatSpeed(best.size || 0)));
			return;
		}
		$('#VolumePanel_First').text(barText(bars[0]));
		$('#VolumePanel_Last').text(I18n.translate(best.month ? 'stat_this_month' : 'stat_today'));
		$('#VolumePanel_Info').text(bar ? barText(bar) + ': ' + Util.formatSizeMB(bar.size) :
			best.size > 0 ? I18n.translate(best.month ? 'stat_best_month' : 'stat_best_day') + ': ' +
				Util.formatSizeMB(best.size) + ' (' + barText(best) + ')' : '');
	}

	function hover(index)
	{
		index = index === undefined ? -1 : parseInt(index);
		if (index !== hovered && volume)
		{
			hovered = index;
			showTexts(panelBars());
		}
	}
}(jQuery));
