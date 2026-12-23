/*
 * This file is part of nzbget. See <https://nzbget.com>.
 *
 * Copyright (C) 2012-2019 Andrey Prygunkov <hugbug@users.sourceforge.net>
 * Copyright (C) 2024-2026 Denis <denis@nzbget.com>
 * 
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

/*
 * In this module:
 *   1) Status Infos on main page (speed, time, paused state etc.);
 *   2) Statistics and Status dialog;
 *   3) Limit dialog (speed and active news servers);
 *   4) Filter menu.
 */

/*** STATUS INFOS ON MAIN PAGE AND STATISTICS DIALOG ****************************************/

var Status = (new function($)
{
	'use strict';

	// Properties (public)
	this.status;

	// speeds of the last refreshes of the page, for the small graph in the top bar
	var SPEED_HISTORY_LENGTH = 60;
	var speedHistory = [];

	// Controls
	var $CHPauseDownload;
	var $CHPausePostProcess;
	var $CHPauseScan;
	var $StatusSpeed;
	var $StatusSpeedIcon;
	var $StatusTimeIcon;
	var $StatusTime;
	var $CertSeal;
	var $PlayBlock;
	var $PlayButton;
	var $PauseButton;
	var $PlayAnimation;
	var $ScheduledPauseDialog;
	var $PauseForInput;
	var $PauseForPreview;
	var $ConfigTitle;
	var $ConfigTitleStatus;

	// State
	var status;
	var lastPlayState = 0;
	var lastAnimState = 0;
	var playInitialized = false;
	var modalShown = false;
	var titleGen = [];
	var subscribers = [];

	var validTimePatterns = [
		/^=\d{1,2}(:[0-5][0-9])?$/, // 24h exact
		/^=\d{1,2}(:[0-5][0-9])?(AM|PM)$/i, // 12h exact
		/^\d+(:[0-5][0-9])?$/, // 24h relative
		/^\d+(h|m)?$/i, // relative minutes or hours
	];

	this.getStatus = function()
	{
		return status;
	}

	this.init = function()
	{
		$CHPauseDownload = $('#CHPauseDownload');
		$CHPausePostProcess = $('#CHPausePostProcess');
		$CHPauseScan = $('#CHPauseScan');
		$PlayBlock = $('#PlayBlock');
		$PlayButton = $('#PlayButton');
		$PauseButton = $('#PauseButton');
		$PlayAnimation = $('#PlayAnimation');
		$StatusSpeed = $('#StatusSpeed');
		$StatusSpeedIcon = $('#StatusSpeedIcon');
		$StatusTimeIcon = $('#StatusTimeIcon');
		$StatusTime = $('#StatusTime');
		$CertSeal = $('#CertSeal');
		$ScheduledPauseDialog = $('#ScheduledPauseDialog');
		$PauseForInput = $('#PauseForInput');
		$PauseForPreview = $('#PauseForPreview');
		$ConfigTitle = $('#ConfigTitle');
		$ConfigTitleStatus = $('#ConfigTitleStatus');

		if (UISettings.setFocus)
		{
			$ScheduledPauseDialog.on('shown', function()
			{
				$('#PauseForInput').focus();
			});
		}

		$PlayAnimation.hover(function() { $PlayBlock.addClass('hover'); }, function() { $PlayBlock.removeClass('hover'); });
		$PauseForInput.keyup(function(e)
		{
			if (e.which == 13) return;

			calculateSeconds($(this).val());
		});

		// temporary pause the play animation if any modal is shown (to avoid artifacts in safari)
		$('body >.modal').on('show', modalShow);
		$('body > .modal').on('hide', modalHide);

		StatDialog.init();
		FilterMenu.init();
		initTitle();
		I18n.subscribe(Status.redraw);
	}

	this.update = function()
	{
		var _this = this;
		RPC.call('status', [],
			function(curStatus)
			{
				status = curStatus;
				status.DownloadRate = Util.joinInt64(status.DownloadRateHi, status.DownloadRateLo);
				status.AverageDownloadRate = Util.joinInt64(status.AverageDownloadRateHi, status.AverageDownloadRateLo);
				_this.status = status;
				speedHistory.push(status.ServerStandBy ? 0 : status.DownloadRate);
				if (speedHistory.length > SPEED_HISTORY_LENGTH)
				{
					speedHistory.shift();
				}
				notifyStatusSubs(status);
				RPC.next();
			});
	}

	this.redraw = function()
	{
		if (!status)
		{
			return;
		}
		redrawInfo();
		StatDialog.redraw();
	}

	this.subscribe = function(sub)
	{
		subscribers.push(sub);
	}

	function notifyStatusSubs(status)
	{
		subscribers.forEach(function(sub) { sub.update(status); });
	}

	function redrawInfo()
	{
		$CHPauseDownload.find('use').attr('href', Util.iconUrl(status.DownloadPaused ? 'check_box' : 'check_box_outline_blank')).show();
		$CHPausePostProcess.find('use').attr('href', Util.iconUrl(status.PostPaused ? 'check_box' : 'check_box_outline_blank')).show();
		$CHPauseScan.find('use').attr('href', Util.iconUrl(status.ScanPaused ? 'check_box' : 'check_box_outline_blank')).show();

		updatePlayAnim();
		updatePlayButton();

		var useBits = (I18n.getSpeedUnit() === 'Mb/s');
		var unitEmpty = '--- ' + I18n.translate(useBits ? 'unit_mbit_s' : 'unit_mb_s');
		var h = I18n.translate('time_hours_short');
		var m = I18n.translate('time_minutes_short');
		var timeEmpty = '--' + h + ' --' + m;
		var timeZero = '0' + h + ' 0' + m;

		if (status.ServerStandBy)
		{
			$StatusSpeed.html(unitEmpty);
			if (status.ResumeTime > 0)
			{
				$StatusTime.html(Util.formatTimeLeft(status.ResumeTime - status.ServerTime));
			}
			else if (status.RemainingSizeMB > 0 || status.RemainingSizeLo > 0)
			{
				if (status.AverageDownloadRate > 0)
				{
					$StatusTime.html(Util.formatTimeLeft(status.RemainingSizeMB*1024/(status.AverageDownloadRate/1024)));
				}
				else
				{
					$StatusTime.html(timeEmpty);
				}
			}
			else
			{
				$StatusTime.html(timeZero);
			}
		}
		else
		{
			$StatusSpeed.html(Util.formatSpeed(status.DownloadRate));
			if (status.DownloadRate > 0)
			{
				$StatusTime.html(Util.formatTimeLeft(
					(status.DownloadPaused ? status.ForcedSizeMB : status.RemainingSizeMB) *1024/(status.DownloadRate/1024)));
			}
			else
			{
				$StatusTime.html(timeEmpty);
			}
		}

		var limit = status.DownloadLimit > 0;
		if (!limit && status.NewsServers)
		{
			for (var i=0; i < status.NewsServers.length; i++)
			{
				limit = !status.NewsServers[i].Active;
				if (limit)
				{
					break;
				}
			}
		}

		$StatusSpeedIcon.toggleClass('icon-plane', !limit);
		$StatusSpeedIcon.toggleClass('icon-truck', limit);

		var statWarning = (status.ServerStandBy && status.ResumeTime > 0) || status.QuotaReached;
		$StatusTime.toggleClass('orange', statWarning);
		$StatusTimeIcon.toggleClass('icon-time', !statWarning);
		$StatusTimeIcon.toggleClass('icon-time-orange', statWarning);

		var $SpeedGraph = $('#SpeedGraph');
		if ($SpeedGraph.is(':visible')) // selected in the menu "Appearance"
		{
			LineChart.drawSmall($SpeedGraph, speedHistory, SPEED_HISTORY_LENGTH);
		}

		redrawCertSeal();
		updateTitle();
	}

	// The seal tells where the root certificates come from. It is about their age, not about the security of each
	// connection. Nothing is shown if they are read from the file as usual.
	function redrawCertSeal()
	{
		var seals = {
			Downloaded: ['ok', 'cert_seal_downloaded'],
			BuiltIn: ['warning', 'cert_seal_builtin'],
			Missing: ['error', 'cert_seal_missing'],
			Off: ['error', 'cert_seal_off']
		};
		var seal = seals[status.RootCertificates];
		$CertSeal.toggle(!!seal);
		if (seal)
		{
			var text = I18n.translate(seal[1], Util.formatDateTime(status.RootCertificatesTime));
			$CertSeal.find('use').attr('href', Util.iconUrl(seal[0] === 'error' ? 'error' : 'verified'));
			$CertSeal.attr({ 'class': 'cert-seal--' + seal[0], 'title': text, 'aria-label': text });
		}
	}

	function updatePlayButton()
	{
		var Play = !status.DownloadPaused;
		if (Play === lastPlayState)
		{
			return;
		}

		lastPlayState = Play;

		var hideBtn = Play ? $PlayButton : $PauseButton;
		var showBtn = !Play ? $PlayButton : $PauseButton;

		if (playInitialized)
		{
			hideBtn.fadeOut(500);
			showBtn.fadeIn(500);
			if (!Play && !status.ServerStandBy)
			{
				PopupNotification.show('#Notif_Downloads_Pausing');
			}
		}
		else
		{
			hideBtn.hide();
			showBtn.show();
		}

		if (Play)
		{
			$PlayAnimation.removeClass('pause').addClass('play');
		}
		else
		{
			$PlayAnimation.removeClass('play').addClass('pause');
		}

		playInitialized = true;
	}

	function updatePlayAnim()
	{
		// Animate if either any downloads or post-processing is in progress
		var Anim = (!status.ServerStandBy || status.FeedActive || status.QueueScriptCount > 0 ||
			(status.PostJobCount > 0 && !status.PostPaused) ||
			(status.UrlCount > 0 && (!status.DownloadPaused || Options.option('UrlForce') === 'yes'))) &&
			(UISettings.refreshInterval !== 0) && !UISettings.connectionError && UISettings.activityAnimation;
		if (Anim === lastAnimState)
		{
			return;
		}

		lastAnimState = Anim;

		if (!modalShown)
		{
			if (Anim)
			{
				$PlayAnimation.fadeIn(1000);
			}
			else
			{
				$PlayAnimation.fadeOut(1000);
			}
		}
	}

	this.playClick = function()
	{
		//PopupNotification.show('#Notif_Play');

		if (lastPlayState)
		{
			// pause all activities
			RPC.call('pausedownload', [],
				function(){RPC.call('pausepost', [],
				function(){RPC.call('pausescan', [], Refresher.update)})});
		}
		else
		{
			// resume all activities
			RPC.call('resumedownload', [],
				function(){RPC.call('resumepost', [],
				function(){RPC.call('resumescan', [], Refresher.update)})});
		}
	}

	this.pauseClick = function(data)
	{
		switch (data)
		{
			case 'download':
				var method = status.DownloadPaused ? 'resumedownload' : 'pausedownload';
				break;
			case 'post':
				var method = status.PostPaused ? 'resumepost' : 'pausepost';
				break;
			case 'scan':
				var method = status.ScanPaused ? 'resumescan' : 'pausescan';
				break;
		}
		RPC.call(method, [], Refresher.update);
	}

	this.statDialogClick = function()
	{
		StatDialog.showModal();
	}

	this.scheduledPauseClick = function(seconds)
	{
		RPC.call('pausedownload', [],
			function(){RPC.call('pausepost', [],
			function(){RPC.call('pausescan', [],
			function(){RPC.call('scheduleresume', [seconds], Refresher.update)})})});
	}

	this.scheduledPauseDialogClick = function()
	{
		$PauseForInput.val('');
		$PauseForPreview.addClass('invisible');
		$ScheduledPauseDialog.modal();
	}

	this.pauseForClick = function()
	{
		var val = $PauseForInput.val();
		var seconds = calculateSeconds(val);

		if (isNaN(seconds) || seconds <= 0)
		{
			return;
		}

		$ScheduledPauseDialog.modal('hide');
		this.scheduledPauseClick(seconds);
	}

	function isTimeInputValid(str)
	{
		for (var i = 0; i < validTimePatterns.length; i++)
		{
			if (validTimePatterns[i].test(str)) return true;
		}
	}

	function calculateSeconds(parsable) {
		parsable = parsable.toLowerCase();

		if (!isTimeInputValid(parsable))
		{
			$PauseForPreview.addClass('invisible');
			return;
		}

		var now = new Date(), future = new Date();
		var hours = 0, minutes = 0;

		var mode = /^=/.test(parsable) ? 'exact' : 'relative';
		var indicator = (parsable.match(/h|m|am|pm$/i) || [])[0];
		var parsedTime = parsable.match(/(\d+):?(\d+)?/) || [];
		var primaryValue = parsedTime[1];
		var secondaryValue = parsedTime[2];
		var is12H = (indicator === 'am' || indicator === 'pm');

		if (indicator === undefined && secondaryValue === undefined)
		{
			if (mode === 'exact') hours = parseInt(primaryValue);
			else minutes = parseInt(primaryValue);
		}
		else if (indicator === 'm')
		{
			minutes = parseInt(primaryValue);
		}
		else
		{
			hours = parseInt(primaryValue);
			if (secondaryValue) minutes = parseInt(secondaryValue);
			if (indicator === 'pm' && hours < 12) hours += 12;
		}

		if ((mode !== 'exact' && (is12H || (hours > 0 && minutes > 59))) ||
			(mode === 'exact' && (hours < 0 || hours > 23 || minutes < 0 || minutes > 59)))
		{
			$PauseForPreview.addClass('invisible');
			return;
		}

		if (mode === 'exact')
		{
			future.setHours(hours, minutes, 0, 0);

			if (future < now) future.setDate(now.getDate() + 1);
		}
		else
		{
			future.setHours(now.getHours() + hours, now.getMinutes() + minutes);
		}

		$PauseForPreview.find('strong')
			.text((future.getDay() !== now.getDay()) ? future.toLocaleString() : future.toLocaleTimeString())
			.end()
			.removeClass('invisible');

		return (future - now)/1000;
	}

	function modalShow()
	{
		modalShown = true;
		if (lastAnimState)
		{
			$PlayAnimation.hide();
		}
	}

	function modalHide()
	{
		if (lastAnimState)
		{
			$PlayAnimation.show();
		}
		modalShown = false;
	}

	this.serverName = function(server)
	{
		var name = Options.option('Server' + server.ID + '.Name');
		if (name === null || name === '')
		{
			var host = Options.option('Server' + server.ID + '.Host');
			var port = Options.option('Server' + server.ID + '.Port');
			name = (host === null ? '' : host) + ':' + (port === null ? '119' : port);
		}
		return name;
	}

	function initTitle()
	{
		function format(pattern, paramFunc)
		{
			if (UISettings.connectionError)
			{
				var value = '?';
				var isEmpty = false;
			}
			else
			{
				var param = paramFunc();
				var value = param[0];
				var isEmpty = param[1];
			}

			if (isEmpty && pattern != '%VAR%')
			{
				return '';
			}

			switch (pattern)
			{
				case '%VAR%': return value;
				case '%VAR-%': return '' + value + ' - ';
				case '%(VAR)%': return '(' + value + ')';
				case '%(VAR-)%': return '(' + value + ') - ';
				case '%[VAR]%': return '[' + value + ']';
				case '%[VAR-]%': return '[' + value + '] - ';
			}

			var groupsCount = Downloads.groups ? Downloads.groups.length : 0;
			return groupsCount > 0 ? '' + groupsCount + ' - ' : '';
		};

		function fill(varname, paramFunc)
		{
			titleGen['%' + varname + '%'] = function() { return format('%VAR%', paramFunc); };
			titleGen['%' + varname + '-%'] = function() { return format('%VAR-%', paramFunc); };
			titleGen['%(' + varname + ')%'] = function() { return format('%(VAR)%', paramFunc); };
			titleGen['%(' + varname + '-)%'] = function() { return format('%(VAR-)%', paramFunc); };
			titleGen['%[' + varname + ']%'] = function() { return format('%[VAR]%', paramFunc); };
			titleGen['%[' + varname + '-]%'] = function() { return format('%[VAR-]%', paramFunc); };
		}

		fill('COUNT', function() {
			var groupsCount = Downloads.groups ? Downloads.groups.length : 0;
			return [groupsCount, groupsCount == 0];
		});
		fill('SPEED', function() { return [$StatusSpeed.text(), status.ServerStandBy]; });
		fill('TIME', function() { return [$StatusTime.text(), status.ServerStandBy]; });
		fill('PAUSE', function() { return ['||', !status.DownloadPaused]; });
	}

	function updateTitle()
	{
		var title = UISettings.windowTitle;

		for (var name in titleGen)
		{
			if (title.indexOf(name) > -1)
			{
				var value = titleGen[name]();
				title = title.replace(name, value);
			}
		}

		title = title.trim();

		window.document.title = title;
	}
	this.updateTitle = updateTitle;
}(jQuery));


/*** STATISTICS DIALOG *******************************************************/

var StatDialog = (new function($)
{
	'use strict';

	// Controls
	var $StatDialog;
	var $StatDialog_DataVersion;
	var $StatDialog_DataUptime;
	var $StatDialog_DataDownloadTime;
	var $StatDialog_DataTotalDownloaded;
	var $StatDialog_DataRemaining;
	var $StatDialog_DataFree;
	var $StatDialog_DataAverageSpeed;
	var $StatDialog_DataCurrentSpeed;
	var $StatDialog_DataSpeedLimit;
	var $StatDialog_DataThreads;
	var $StatDialog_ArticleCache;
	var $StatDialog_QueueScripts;

	// State
	var visible = false;

	this.init = function()
	{
		$StatDialog = $('#StatDialog');
		$StatDialog_DataVersion = $('#StatDialog_DataVersion');
		$StatDialog_DataUptime = $('#StatDialog_DataUptime');
		$StatDialog_DataDownloadTime = $('#StatDialog_DataDownloadTime');
		$StatDialog_DataTotalDownloaded = $('#StatDialog_DataTotalDownloaded');
		$StatDialog_DataRemaining = $('#StatDialog_DataRemaining');
		$StatDialog_DataFree = $('#StatDialog_DataFree');
		$StatDialog_DataAverageSpeed = $('#StatDialog_DataAverageSpeed');
		$StatDialog_DataCurrentSpeed = $('#StatDialog_DataCurrentSpeed');
		$StatDialog_DataSpeedLimit = $('#StatDialog_DataSpeedLimit');
		$StatDialog_DataThreads = $('#StatDialog_DataThreads');
		$StatDialog_ArticleCache = $('#StatDialog_ArticleCache');
		$StatDialog_QueueScripts = $('#StatDialog_QueueScripts');

		$StatDialog.on('hidden', function()
		{
			visible = false;
		});
	}

	this.showModal = function()
	{
		Util.show('#StatDialog_ArticleCache_Row', Options.option('ArticleCache') !== '0');
		Util.show('#StatDialog_QueueScripts_Row', Status.status && Status.status.QueueScriptCount > 0);
		visible = true;
		redrawStatistics();
		$StatDialog.modal();
	}

	this.redraw = function()
	{
		if (visible)
		{
			redrawStatistics();
		}
	}

	function redrawStatistics()
	{
		var status = Status.status;

		if (!status)
		{
			return;
		}

		$StatDialog_DataVersion.text(Options.option('Version'));
		$StatDialog_DataUptime.text(Util.formatTimeHMS(status.UpTimeSec));
		$StatDialog_DataDownloadTime.text(Util.formatTimeHMS(status.DownloadTimeSec));
		$StatDialog_DataTotalDownloaded.html(Util.formatSizeMB(status.DownloadedSizeMB));
		$('#StatDialog_BillingMonth').html(Util.formatSizeMB(status.MonthSizeMB, status.MonthSizeLo));
		$StatDialog_DataRemaining.html(Util.formatSizeMB(status.RemainingSizeMB));
		$StatDialog_DataFree.html(Util.formatSizeMB(status.FreeDiskSpaceMB));
		$StatDialog_DataAverageSpeed.html(Util.formatSpeed(status.AverageDownloadRate));
		$StatDialog_DataCurrentSpeed.html(Util.formatSpeed(status.DownloadRate));
		$StatDialog_DataSpeedLimit.html(Util.formatSpeed(status.DownloadLimit));
		$StatDialog_DataThreads.html(status.ThreadCount);
		$StatDialog_ArticleCache.html(Util.formatSizeMB(status.ArticleCacheMB, status.ArticleCacheLo));
		$StatDialog_QueueScripts.html(status.QueueScriptCount);

		Util.show('#StatDialog_ArticleCache_Row', status.ArticleCacheMB > 0 || status.ArticleCacheLo > 0);
		Util.show('#StatDialog_QueueScripts_Row', status.QueueScriptCount > 0);
		// from the option "QuotaStartDay", without it this is the calendar month of the page "Statistics"
		Util.show('#StatDialog_BillingMonth_Row', Options.option('QuotaStartDay') != '1');

		var content = '';
		var label = function(key, type) {
			return '<span class="label label-status ' + (type ? 'label-' + type : '') + ' text-uppercase" data-i18n="' + key + '">' + I18n.translate(key) + '</span>';
		};

		content += '<tr><td data-i18n="stat_download"></td><td class="text-right">' +
			(status.DownloadPaused ? label('label_paused', 'warning') : label('label_active', 'success')) +
			'</td></tr>';

		content += '<tr><td data-i18n="stat_post_processing"></td><td class="text-right">' + (Options.option('PostProcess') === '' ?
			label('label_disabled') :
			(status.PostPaused ? label('label_paused', 'warning') : label('label_active', 'success'))) +
			'</td></tr>';

		content += '<tr><td data-i18n="stat_nzb_directory_scan"></td><td class="text-right">' + (Options.option('NzbDirInterval') === '0' ?
			label('label_disabled') :
			(status.ScanPaused ? label('label_paused', 'warning') : label('label_active', 'success'))) +
			'</td></tr>';

		if (status.QuotaReached)
		{
			content += '<tr><td data-i18n="stat_download_quota"></td><td class="text-right">' + label('label_reached', 'warning') + '</td></tr>';
		}

		if (status.ResumeTime > 0)
		{
			content += '<tr><td data-i18n="stat_autoresume"></td><td class="text-right">' + Util.formatTimeHMS(status.ResumeTime - status.ServerTime) + '<i class="material-icon"><svg aria-hidden="true"><use href="' + Util.iconUrl() + '"></use></svg></i></td></tr>';
		}

		var $tbody = $('#StatusTable tbody');
		$tbody.html(content);
		I18n.translatePage($tbody);
	}
}(jQuery));


/*** LIMIT DIALOG *******************************************************/

var LimitDialog = (new function($)
{
	'use strict'

	// Controls
	var $LimitDialog;
	var $ServerTable;
	var $LimitDialog_SpeedInput;

	// State
	var changed;
	// exact string last programmatically written into the speed input,
	// so save() can detect an untouched field without a lossy unit round-trip
	var filledValue;

	this.init = function()
	{
		$LimitDialog = $('#LimitDialog');
		$LimitDialog_SpeedInput = $('#LimitDialog_SpeedInput');
		$('#LimitDialog_Save').click(save);
		$ServerTable = $('#LimitDialog_ServerTable');

		$ServerTable.fasttable(
			{
				pagerContainer: '#LimitDialog_ServerTable_pager',
				rowSelect: UISettings.rowSelect,
				pageSize: 100
			});

		if (UISettings.setFocus)
		{
			$LimitDialog.on('shown', function()
			{
				$('#LimitDialog_SpeedInput').focus();
			});
		}

		$LimitDialog.on('hidden', function()
		{
			// cleanup
			$ServerTable.fasttable('update', []);
		});
	}

	this.clicked = function(e)
	{
		if (e.metaKey || e.ctrlKey)
		{
			toggleLimit();
		}
		else
		{
			showModal();
		}
	}

	function showModal()
	{
		if (!Status.status) {
			return;
		}
		var limit = Status.status.DownloadLimit;
		filledValue = limit > 0 ? '' + Util.speedToMegaValue(limit) : '';
		$LimitDialog_SpeedInput.val(filledValue);
		$('#LimitDialog_SpeedUnit').text(I18n.getSpeedUnit());
		updateTable();
		$LimitDialog.modal({backdrop: 'static'});
	}

	function updateTable()
	{
		var data = [];
		if (!Status.status || !Status.status.NewsServers) {
			return;
		}
		for (var i=0; i < Status.status.NewsServers.length; i++)
		{
			var server = Status.status.NewsServers[i];
			var name = Status.serverName(server);
			var fields = ['<div class="check img-check"></div>', server.ID + '. ' + name];
			var item =
			{
				id: server.ID,
				fields: fields,
			};
			data.push(item);

			$ServerTable.fasttable('checkRow', server.ID, server.Active);
		}
		$ServerTable.fasttable('update', data);
		Util.show('#LimitDialog_ServerBlock', data.length > 0);
	}

	function save(e)
	{
		if (!Status.status || !Status.status.NewsServers) {
			return;
		}
		var val = Util.normalizeDecimalSeparator($LimitDialog_SpeedInput.val());
		var rate = 0;
		if (val == '')
		{
			rate = 0;
		}
		else if (val == filledValue)
		{
			rate = Util.round0(Status.status.DownloadLimit / 1024);
		}
		else
		{
			// validate before converting: a small negative value would round to -0
			// and silently save as "no limit"
			var parsed = parseFloat(val);
			if (!isFinite(parsed) || parsed < 0)
			{
				return;
			}
			rate = Util.megaValueToRate(parsed);
		}

		var checkedRows = $ServerTable.fasttable('checkedRows');
		var servers = [];

		for (var i=0; i < Status.status.NewsServers.length; i++)
		{
			var server = Status.status.NewsServers[i];
			var selected = checkedRows[server.ID] !== undefined;
			if (server.Active != selected)
			{
				servers.push(server.ID, selected);
			}
		}

		saveLimit(rate, servers);
	}

	function saveLimit(rate, servers)
	{
		if (!Status.status) {
			return;
		}
		function saveServers()
		{
			if (servers.length > 0)
			{
				changed = true;
				RPC.call('editserver', servers, function()
				{
					completed();
				});
			}
			else
			{
				completed();
			}
		}

		changed = false;
		var oldRate = Util.round0(Status.status.DownloadLimit / 1024);

		if (rate != oldRate)
		{
			changed = true;
			RPC.call('rate', [rate], function()
			{
				saveServers();
			});
		}
		else
		{
			saveServers();
		}
	}

	function completed()
	{
		$LimitDialog.modal('hide');
		if (changed)
		{
			PopupNotification.show('#Notif_SetSpeedLimit');
		}
		Refresher.update();
	}

	function toggleLimit()
	{
		if (!Status.status || !Status.status.NewsServers) {
			return;
		}
		var limited = Status.status.DownloadLimit > 0;
		for (var i=0; i < Status.status.NewsServers.length; i++)
		{
			var server = Status.status.NewsServers[i];
			limited = limited || !server.Active;
		}

		var defRate = Options.option('DownloadRate');
		var rate = limited ? 0 : parseInt(defRate === '' ? 0 : defRate);
		var servers = [];

		for (var i=0; i < Status.status.NewsServers.length; i++)
		{
			var server = Status.status.NewsServers[i];
			var defActive = Options.option('Server' + server.ID + '.Active') === 'yes';
			var newActive = limited ? true : defActive;
			if (server.Active != newActive)
			{
				servers.push(server.ID, newActive);
			}
		}

		saveLimit(rate, servers);
	}
}(jQuery));

/*** FILTER MENU *********************************************************/

var FilterMenu = (new function($)
{
	'use strict';

	var $SaveFilterDialog;
	var $SaveFilterInput;
	var $Table_filter;
	var ignoreClick = false;
	var $Table_filter;
	var tabName;
	var items;

	this.init = function()
	{
		$SaveFilterDialog = $('#SaveFilterDialog');
		$SaveFilterInput = $('#SaveFilterInput');

		if (UISettings.setFocus)
		{
			$SaveFilterDialog.on('shown', function ()
			{
				$SaveFilterInput.focus();
			});
		}
	}

	this.setTab = function(tabname)
	{
		tabName = tabname;
		$Table_filter = $('#' + tabName + 'Table_filter');
		load();
	}

	this.redraw = function()
	{
		var menu = $('#FilterMenu');
		var menuItemTemplate = $('.filter-menu-template', menu);
		var insertPos = $('#FilterMenu_Divider', menu);

		$('.filter-menu', menu).remove();

		for (var i = 0; i < items.length; i++)
		{
			var name = items[i].name;
			var item = menuItemTemplate.clone().removeClass('filter-menu-template').removeClass('hide').addClass('filter-menu');
			var t = $('span', item);
			t.text(name);
			var a = $('a', item);
			a.click(applyFilter);
			a.attr('data-id', i);
			var im = $('button', item);
			im.click(deleteFilter);
			im.attr('data-id', i);
			insertPos.before(item);
		}

		Util.show('#FilterMenu_Empty', items.length === 0);

		if (UISettings.miniTheme)
		{
			Frontend.alignPopupMenu('#FilterMenu');
		}
	}

	function applyFilter()
	{
		if (ignoreClick)
		{
			ignoreClick = false;
			return;
		}
		var id = parseInt($(this).attr('data-id'));
		$Table_filter.val(items[id].filter);
		$('#' + tabName +'Table').fasttable('applyFilter', $Table_filter.val());
	}

	function deleteFilter()
	{
		ignoreClick = true;
		var id = parseInt($(this).attr('data-id'));
		items.splice(id, 1);
		save();
	}

	this.saveDialogClick = function()
	{
		if ($Table_filter.val() === '')
		{
			PopupNotification.show('#Notif_SaveFilterEmpty');
			return;
		}

		var filter = $Table_filter.val();
		var name = filter;

		// reuse the name if the filter already exists
		for (var i = 0; i < items.length; i++)
		{
			if (items[i].filter === filter)
			{
				name = items[i].name;
				break;
			}
		}

		$SaveFilterInput.val(name);
		$SaveFilterDialog.modal();
	}

	this.saveClick = function()
	{
		$SaveFilterDialog.modal('hide');

		var name = $SaveFilterInput.val();
		var filter = $Table_filter.val();

		// rename if already exists
		for (var i = 0; i < items.length; i++)
		{
			if (items[i].filter === filter)
			{
				items[i].name = name;
				save();
				return;
			}
		}

		// doesn't exist - add new
		items.push({name: name, filter: filter});
		save();
	}

	function load()
	{
		items = JSON.parse(UISettings.read('Filter_' + tabName, '[]'));
	}

	function save()
	{
		UISettings.write('Filter_' + tabName, JSON.stringify(items));
	}
}(jQuery));
