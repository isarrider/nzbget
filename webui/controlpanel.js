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
 * The button next to the big button in the top bar and the panel that it opens. The button shows the state in a few words:
 * speed and remaining time, or that NZBGet is paused and until when. In the panel all activities can be paused, also for
 * some time, or only one of them, and the speed can be limited.
 */

/*** CONTROL PANEL ******************************************************/

var ControlPanel = (new function($)
{
	'use strict';

	// Steps of the slider for the speed limit. Four of them are used, depending on how fast the connection is.
	var SPEEDS = [1, 2, 5, 10, 20, 50, 100, 200, 500, 1000, 2000, 5000];
	var STEP = 25;            // of 100, so there are the four speeds and "no limit"
	var NO_LIMIT_FROM = 88;
	var DEFAULT_FULL = 20;    // if nothing was downloaded yet

	// Controls
	var $Block;
	var $Button;
	var $Panel;
	var $Slider;

	// State
	var status = null;
	var speeds = [];          // of the slider, in the unit of the user
	var sliding = false;      // the user holds the slider
	var lastLook = '';

	this.init = function()
	{
		$Block = $('#InfoBlock');
		$Button = $('#ControlButton');
		$Panel = $('#ControlPanel');
		$Slider = $('#ControlPanel_Slider');

		$Panel.on('click', function(e) { e.stopPropagation(); }); // keeps the panel open
		$Button.on('click', function()
		{
			sliding = false;
			speeds = findSpeeds();
			drawPanel();
		});
		$('#ControlPanel_Main').on('click', function() { Status.playClick(); });
		$('.control-time', $Panel).on('click', function() { pauseFor($(this).attr('data-minutes') * 60); });
		$('.control-tile', $Panel).on('click', function() { Status.pauseClick($(this).attr('data-what')); });
		$('#ControlPanel_Until').on('click', function()
		{
			close();
			Status.scheduledPauseDialogClick();
		});
		$('#ControlPanel_Limit, #ControlPanel_Servers').on('click', function(e)
		{
			close();
			LimitDialog.clicked(e);
		});
		$('#ControlPanel_Help').on('click', function(e)
		{
			e.preventDefault();
			close();
			$('#PauseHelp').modal();
		});
		$Slider.on('input', function()
		{
			sliding = true;
			drawLimit(speedAt(+$Slider.val()));
		});
		$Slider.on('change', function()
		{
			var rate = Util.megaValueToRate(speedAt(+$Slider.val()));
			RPC.call('rate', [rate], function()
			{
				sliding = false;
				Refresher.update();
			});
		});
		I18n.subscribe(function() { speeds = findSpeeds(); ControlPanel.redraw(status); }); // also for another unit
	};

	// Called with each new status
	this.redraw = function(newStatus)
	{
		status = newStatus;
		if (status)
		{
			drawButton();
			drawPanel();
		}
	};

	function close()
	{
		$Block.removeClass('open');
	}

	/*** STATE **********************************************************/

	function stateOf()
	{
		return status.DownloadPaused ? 'paused' :
			status.QuotaReached ? 'quota' :
			!status.ServerStandBy ? 'running' :
			status.PostJobCount > 0 && !status.PostPaused ? 'busy' : 'idle';
	}

	function isWaiting()
	{
		return status.DownloadPaused && status.ResumeTime > 0;
	}

	// Time of day in some seconds, with the day if it is not today. The clock of the server can be another one, so only the
	// difference counts.
	function clock(seconds)
	{
		var time = new Date(Date.now() + seconds * 1000);
		var text = new Intl.DateTimeFormat(I18n.getLocale(), { hour: '2-digit', minute: '2-digit', hourCycle: 'h23' }).format(time);
		return time.toDateString() === new Date().toDateString() ? text : Util.formatDay(time) + ', ' + text;
	}

	function secondsLeft()
	{
		var size = status.DownloadPaused ? status.ForcedSizeMB : status.RemainingSizeMB;
		return status.DownloadRate > 0 ? size * 1024 * 1024 / status.DownloadRate : 0;
	}

	function currentSpeed()
	{
		return Util.formatSpeed(status.ServerStandBy ? 0 : status.DownloadRate);
	}

	// For some more time if it is paused for a time already, otherwise from now on
	function pauseFor(seconds)
	{
		var waiting = isWaiting() ? Math.max(status.ResumeTime - status.ServerTime, 0) : 0;
		if (status.DownloadPaused)
		{
			RPC.call('scheduleresume', [waiting + seconds], Refresher.update); // what else is paused stays as it is
		}
		else
		{
			Status.scheduledPauseClick(seconds);
		}
	}

	/*** BUTTON IN THE TOP BAR ******************************************/

	function drawButton()
	{
		var state = stateOf();
		var speed, time;
		switch (state)
		{
			case 'paused':
			case 'quota':
				// Downloads with the priority "force" are loaded also while it is paused
				speed = status.ServerStandBy ? I18n.translate(state === 'quota' ? 'control_quota' : 'control_paused') : currentSpeed();
				time = isWaiting() ? I18n.translate('control_until', clock(status.ResumeTime - status.ServerTime)) : '';
				break;
			case 'running':
				speed = currentSpeed();
				time = status.DownloadRate > 0 ? Util.formatTimeLeft(secondsLeft()) : '';
				break;
			default:
				speed = I18n.translate(state === 'busy' ? 'control_busy' : 'control_idle');
				time = '';
		}
		setText($('#StatusSpeed'), speed);
		setText($('#StatusTime'), time);
		$('#StatusTime').toggle(time !== '');
		$('#StatusLimit').toggle(status.DownloadLimit > 0 && state === 'running');
		var kind = 'dropdown-toggle control-button control--' + state;
		if ($Button.attr('class') !== kind)
		{
			$Button.attr('class', kind);
		}

		// The width has changed, so the links in the top bar have to be placed again.
		var look = state + $('#StatusTime').is(':visible') + (status.DownloadLimit > 0);
		if (look !== lastLook)
		{
			lastLook = look;
			$(window).trigger('resize');
		}
	}

	function setText($element, text)
	{
		if ($element.text() !== text)
		{
			$element.text(text);
		}
	}

	/*** PANEL **********************************************************/

	function drawPanel()
	{
		// It is opened after this function when the button was clicked, so it is not asked here if it is visible.
		if (!status || document.hidden)
		{
			return;
		}
		var state = stateOf();
		var paused = status.DownloadPaused;
		var waiting = isWaiting();

		setText($('#ControlPanel_Title'), $('#StatusSpeed').text());
		var wait = status.ResumeTime - status.ServerTime;
		var size = Util.formatSizeMB(status.RemainingSizeMB);
		setText($('#ControlPanel_Info'),
			waiting ? I18n.translate('control_continues', clock(wait), Util.formatTimeLeft(wait)) :
			paused ? I18n.translate('control_until_click') :
			state === 'running' && secondsLeft() > 0 ? I18n.translate('control_done_at', size, clock(secondsLeft())) :
			status.RemainingSizeMB > 0 ? I18n.translate('control_left', size) : I18n.translate('control_queue_empty'));

		$('#ControlPanel_Main').toggleClass('control-main--go', paused);
		$('#ControlPanel_Main span').text(I18n.translate(paused ? 'control_continue' : 'btn_pause'));
		Util.setIcon($('#ControlPanel_Main'), paused ? 'play_arrow' : 'pause');

		setText($('#ControlPanel_TimeTitle'), I18n.translate(waiting ? 'control_pause_longer' : paused ? 'control_continue_in' :
			'control_pause_for'));
		$('.control-time', $Panel).each(function()
		{
			var minutes = +$(this).attr('data-minutes');
			setText($(this), (waiting ? '+' : '') + (minutes < 60 ? minutes + ' ' + I18n.translate('control_min') :
				minutes / 60 + ' ' + I18n.translate('time_hours_short')));
		});

		var groups = Downloads.groups ? Downloads.groups.length : 0;
		tile('download', !paused, groups > 0 ? I18n.translate('control_in_queue', groups) : I18n.translate('control_nothing'));
		tile('post', !status.PostPaused, status.PostJobCount > 0 ? I18n.translate('control_in_queue', status.PostJobCount) :
			I18n.translate('control_nothing'));
		var interval = +Options.option('NzbDirInterval');
		tile('scan', !status.ScanPaused && interval > 0, interval > 0 ? I18n.translate('control_every', interval) :
			I18n.translate('control_scan_off'), interval > 0);

		if (!sliding)
		{
			var limit = status.DownloadLimit > 0 ? Util.speedToMegaValue(status.DownloadLimit) : 0;
			$Slider.val(positionOf(limit));
			drawLimit(limit);
		}
		$('.control-ticks span', $Panel).each(function(index) { setText($(this), index < speeds.length ? '' + speeds[index] : '∞'); });

		var off = (status.NewsServers || []).filter(function(server) { return !server.Active; }).length;
		$('#ControlPanel_Servers').toggle(off > 0).text(I18n.translate('control_servers_off', off));
	}

	function tile(what, running, text, possible)
	{
		var $tile = $('.control-tile[data-what="' + what + '"]', $Panel);
		$tile.toggleClass('control-tile--on', running).attr('aria-pressed', running).prop('disabled', possible === false);
		setText($tile.children('small'), running || possible === false ? text : I18n.translate('control_stopped'));
	}

	/*** SPEED LIMIT ****************************************************/

	// The highest one is below the speed of the connection, otherwise the limit would have no effect.
	function findSpeeds()
	{
		var full = VolumeStrip.highestSpeed();
		full = full > 0 ? Util.speedToMegaValue(full) : DEFAULT_FULL;
		var last = 4;
		for (var i = last; i < SPEEDS.length && SPEEDS[i] <= full; i++)
		{
			last = i;
		}
		return [SPEEDS[last - 4], SPEEDS[last - 2], SPEEDS[last - 1], SPEEDS[last]];
	}

	// 0 means no limit
	function speedAt(position)
	{
		if (position >= NO_LIMIT_FROM)
		{
			return 0;
		}
		var index = Math.min(Math.floor(position / STEP), speeds.length - 1);
		var next = index + 1 < speeds.length ? speeds[index + 1] : speeds[index];
		var speed = speeds[index] + (next - speeds[index]) * (position - index * STEP) / STEP;
		return speed < 10 ? Math.round(speed * 2) / 2 : Math.round(speed);
	}

	function positionOf(speed)
	{
		if (!(speed > 0))
		{
			return 100;
		}
		for (var i = speeds.length - 1; i >= 0; i--)
		{
			if (speed >= speeds[i])
			{
				return i * STEP + (i + 1 < speeds.length ? (speed - speeds[i]) / (speeds[i + 1] - speeds[i]) * STEP : 0);
			}
		}
		return 0;
	}

	function drawLimit(speed)
	{
		$('#ControlPanel_Limit').text(speed > 0 ? speed + ' ' + I18n.translate(Util.useBits() ? 'unit_mbit_s' : 'unit_mb_s') :
			I18n.translate('control_no_limit'));
		$Slider[0].style.setProperty('--fill', $Slider.val() + '%');
	}
}(jQuery));
