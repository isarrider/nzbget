/*
 * This file is part of nzbget. See <https://nzbget.com>.
 *
 * Copyright (C) 2025-2026 Denis <denis@nzbget.com>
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

var Statistics = new (function ($) {
	"use strict";

	var datetime = new DateTime();
	var TEST_SERVER_HOST = "my.newsserver.com";

	function Server() {
		this.SPEED_CHART = 0;
		this.VOLUME_CHART = 1;

		this.id = 0;
		this.connections = 0;
		this.host = "";
		this.name = "";
		this.port = "";
		this.active = false;
		this.quota = 0;
		this.customSizeMB = 0;
		this.customSizeLo = 0;
		this.weekSizeMB = 0;
		this.weekSizeLo = 0;
		this.monthSizeMB = 0;
		this.monthSizeLo = 0;
		this.totalSizeMB = 0;
		this.totalSizeLo = 0;
		this.successArticles = [];
		this.failedArticles = [];
		this.startCustomDate = datetime.getFirstMonthDate();
		this.endCustomDate = datetime.getLastMonthDate();
		this.lastResetDate = null;
		this.$details = null;
		this.$speedChart = null;
		this.$volumeChart = null;
		this.$spinner = null;
		this.$chartToggleBtn = null;
		this.$speedChartBtn = null;
		this.$volumeChartBtn = null;
		this.activeChart = this.SPEED_CHART;

		this.speedChartData = {
			range: "HOUR",
			data: null,
			dataMB: null,
			dataBits: null,
			curPoint: null,
			units: null,
			labels: null
		};

		this.volumeChartData = {
			range: "MONTH",
			data: null,
			dataMB: null,
			dataLo: null,
			units: null,
			curPoint: null,
			sumMB: null,
			sumLo: null,
			labels: null
		};

		this.makeId = function(suffix) {
			return "Server_" + this.id + "_" + suffix;
		}

		this.getChartData = function () {
			if (this.activeChart === this.SPEED_CHART) {
				return this.speedChartData;
			}
			return this.volumeChartData;
		};

		this.setChartData = function (data) {
			if (this.activeChart === this.SPEED_CHART) {
				this.speedChartData = data;
				return;
			}
			this.volumeChartData = data;
		};

		this.showChart = function () {
			if (this.activeChart === this.SPEED_CHART) {
				this.$speedChart.show();
				this.$volumeChart.hide();
			} else {
				this.$speedChart.hide();
				this.$volumeChart.show();
			}
		};

		this.hideChart = function () {
			if (this.activeChart === this.SPEED_CHART) {
				this.$speedChart.hide();
			} else {
				this.$volumeChart.hide();
			}
		};

		this.showDetails = function () {
			this.$details.show();
		};

		this.hideSpinner = function () {
			this.$spinner.hide();
		};

		this.showSpinner = function () {
			this.$spinner.show();
		};

		this.toggleChart = function () {
			if (this.activeChart === this.SPEED_CHART) {
				this.activeChart = this.VOLUME_CHART;
				this.$speedChart.hide();
				this.$volumeChart.show();
				this.$speedChartBtn.removeClass("btn-active");
				this.$volumeChartBtn.addClass("btn-active");
			} else {
				this.activeChart = this.SPEED_CHART;
				this.$speedChart.hide();
				this.$volumeChart.show();
				this.$speedChartBtn.addClass("btn-active");
				this.$volumeChartBtn.removeClass("btn-active");
			}
		};
	}

	var MS_PER_DAY = 24 * 60 * 60 * 1000;
	var $StatisticsSpinner;
	var $StatisticsTable;
	var $NoStatisticsAvailable;
	var serverStats = {};
	var options = null;
	var servervolumes = null;
	var serverVolumesLoaded = false;
	var loadTime = 0;
	var optionsHandler = {
		update: function update(options_) {
			if (options || !options_) return;
			options = options_;

			var id = 1;
			var server = Options.getServerById(id);
			while (server) {
				var newServer = new Server();
				newServer.id = id;
				newServer.connections = server.connections;
				newServer.host = server.host;
				newServer.name = server.name;
				newServer.port = server.port;
				newServer.active = server.active;
				newServer.quota = server.quota || 0;
				serverStats[newServer.id] = newServer;
				++id;
				server = Options.getServerById(id);
			}

			if (noServers(serverStats) || testServerOnly(serverStats)) {
				$StatisticsSpinner.hide();
				$NoStatisticsAvailable.show();
				return;
			}

			// the sum of all servers has the id 0 and comes first
			if (id > 2) {
				var allServers = new Server();
				allServers.id = 0;
				// Starts with everything downloaded so far, see renderServer. The servers start with their speed.
				allServers.volumeChartData.range = "ALL";
				serverStats[0] = allServers;
			}

			RPC.call("servervolumes", [], firstServervolumesLoaded);
			renderServers(serverStats);
		}
	};

	this.init = function () {
		$("#StatisticsTable_filter").val("");
		$StatisticsSpinner = $("#Statistics_Spinner");
		$StatisticsTable = $("#Statistics_Table");
		$NoStatisticsAvailable = $("#Statistics_NoStatisticsAvailable");
		$StatisticsTable.fasttable({
			filterInput: $("#StatisticsTable_filter"),
			filterClearButton: $("#StatisticsTable_clearfilter"),
			filterInputCallback: filterInput,
			filterClearCallback: filterClear
		});

		Options.subscribe(optionsHandler);
		I18n.subscribe(function onLangChange() { Statistics.redraw(); Statistics.update(); });
	};

	this.redraw = function () {
		if ($StatisticsTable && $StatisticsTable.is(":visible")) {
			I18n.translatePage($StatisticsTable);
			if (servervolumes) {
				updateServersDetails(serverStats);
			}
			for (var key in serverStats) {
				if (Object.prototype.hasOwnProperty.call(serverStats, key)) {
					redrawChart(serverStats[key]);
				}
			}
		}
	}

	this.update = function () {
		// In a background tab nothing is drawn. The server has the speeds of the last minute, so this leaves no gap.
		if (serverVolumesLoaded && !(document.hidden && Date.now() - loadTime < 20000)) {
			loadTime = Date.now();
			RPC.call("servervolumes", [], servervolumesLoaded);
		}
	};

	// Opens the page with the data volumes instead of the speed. Without a server the sum of all servers is on top.
	this.showVolumes = function (serverId) {
		$(".modal.in").modal("hide");
		$("#StatisticsTabLink").click();
		for (var key in serverStats) {
			if (serverStats[key].activeChart !== serverStats[key].VOLUME_CHART) {
				serverStats[key].toggleChart();
			}
			redrawChart(serverStats[key]);
		}
		if (serverStats[serverId]) {
			serverStats[serverId].$details[0].scrollIntoView();
		}
	};

	function filterInput() { }
	function filterClear() { }

	function noServers(servers) {
		return Util.emptyObject(servers);
	}

	function testServerOnly(servers) {
		var amount = 0;
		var hasTestServer = false;
		for (const key in servers) {
			if (Object.prototype.hasOwnProperty.call(servers, key)) {
				++amount;
				if (servers[key].host === TEST_SERVER_HOST) {
					hasTestServer = true;
				}
			}
		}

		return amount === 1 && hasTestServer;
	}

	function firstServervolumesLoaded(volumes) {
		if (serverVolumesLoaded || !volumes || !volumes.length) return;
		serverVolumesLoaded = true;
		$StatisticsSpinner.hide();
		$StatisticsTable.show();
		servervolumesLoaded(volumes);
	}

	function renderServers(servers) {
		for (var key in servers) {
			if (Object.prototype.hasOwnProperty.call(servers, key)) {
				renderServer(servers[key]);
			}
		}
	}

	function renderServer(server) {
		var $container = $(".statistics__server-container-template").children().clone();
		server.$details = makeServerDetails(server);
		server.$spinner = makeSpinner(server);
		server.$speedChart = makeSpeedChart(server);
		server.$volumeChart = makeVolumeChart(server);

		server.$details.css("flex-grow", "1").css("flex-basis", "400px").hide();
		server.$spinner.css("flex-grow", "3").css("flex-basis", "600px");
		server.$speedChart
			.css("flex-grow", "3")
			.css("flex-basis", "600px")
			.css("overflow", "hidden")
			.hide();
		server.$volumeChart
			.css("flex-grow", "3")
			.css("flex-basis", "600px")
			.css("overflow", "hidden")
			.hide();

		if (server.id === 0) {
			server.$details.find(".server-details__title").attr("data-i18n", "stat_all_news_servers").css("margin-bottom", "8px");
			server.$details.find(".server-details__connection").hide();
			I18n.translatePage(server.$details);
		}

		$container.append(
			server.$details,
			server.$spinner,
			server.$speedChart,
			server.$volumeChart
		);
		$StatisticsTable.append($container, "<hr>");

		// The buttons of the ranges that are shown first
		markRange(server, server.SPEED_CHART, server.speedChartData.range);
		markRange(server, server.VOLUME_CHART, server.volumeChartData.range);
		if (server.id === 0) {
			server.toggleChart(); // from speed to data
			server.hideChart();   // until the numbers are loaded
		}
	}

	function serverTitle(server) {
		return server.id === 0 ? I18n.translate("stat_all_news_servers") : server.name || server.host;
	}

	// counter: "CUSTOM" for the counter that is also used for the quota, "" for all
	function resetCounters(server, counter) {
		RPC.call("resetservervolume", [server.id === 0 ? -1 : server.id, counter], function () {
			PopupNotification.show("#Notif_StatReset");
			Refresher.update();
		});
	}

	function makeResetButton(server) {
		var $btn = $(
			'<button class="btn btn-default" data-i18n-title="btn_reset_counters_title">'
			+ '<i class="material-icon"><svg aria-hidden="true"><use href="' + Util.iconUrl('refresh') + '"></use></svg></i>'
			+ '<span data-i18n="btn_reset_counters"></span>'
			+ '</button>'
		);
		I18n.translatePage($btn);
		$btn
			.on("click", function () {
				$("#ServerStatResetConfirmDialog_Server").text(serverTitle(server));
				$("#ServerStatResetConfirmDialog_Time").text(server.lastResetDate);
				ConfirmDialog.showModal("ServerStatResetConfirmDialog", function () { resetCounters(server, ""); });
			});
		return $btn;
	}

	function makeServerDetails(server) {
		var $details = $(".statistics__server-details-template").children().clone();
		I18n.translatePage($details);

		$details.find(".server-details__name").text(server.name);
		$details.find(".server-details__host").text(server.host);
		$details.find(".server-details__connections").text(server.connections);
		$details.find(".server-details__active").html(
			server.active ? "<span class='txt-success' data-i18n='label_yes_cap'></span>" : "<span class='txt-important' data-i18n='label_no_cap'></span>"
		);
		I18n.translatePage($details.find(".server-details__active"));

		var $controls = $("<div>", {
			class: "btn-group"
		}).css("padding", "5px 0");

		var $serverConfigBtn = makeConfigServerBtn(server);
		var $resetCountersBtn = makeResetButton(server);
		if (server.id === 0) {
			$controls.append($resetCountersBtn);
		} else {
			$controls.append($serverConfigBtn, $resetCountersBtn);
		}

		$details.find(".server-details__custom-reset").on("click", function (ev) {
			ev.preventDefault();
			$("#StatDialogResetConfirmDialog_Server").text(serverTitle(server));
			$("#StatDialogResetConfirmDialog_Time").text(server.customResetDate);
			ConfirmDialog.showModal("StatDialogResetConfirmDialog", function () { resetCounters(server, "CUSTOM"); });
		});

		return $details.append($controls);
	}

	function updateServersDetails(servers) {
		for (var key in servers) {
			if (Object.prototype.hasOwnProperty.call(servers, key)) {
				updateServerDetails(servers[key]);
			}
		}
	}

	function calculateSizePerDays(dates, bytesPerDays, firstDay, daySlot) {
		var sizeMB = 0;
		var sizeLo = 0;
		for (var i = 0; i < dates.length; ++i) {
			var date = dates[i];
			var slot = Util.getDaySinceUnixEpoch(date);
			if (slot >= firstDay) {
				var idx = slot - firstDay;
				if (!bytesPerDays[idx] || idx > daySlot)
					continue;

				sizeMB += bytesPerDays[idx].SizeMB;
				sizeLo += bytesPerDays[idx].SizeLo;
			}
		}
		return {
			sizeMB: sizeMB,
			sizeLo: sizeLo
		};
	}

	// Average of the last 30 days in MB, or of all days if there are fewer. Used to estimate when a quota is used up.
	function recentPerDay(serverId) {
		var volume = servervolumes && servervolumes[serverId];
		if (!volume || volume.DaySlot < 0) return 0;
		var first = Math.max(0, volume.DaySlot - 29);
		var sum = 0;
		for (var i = first; i <= volume.DaySlot; ++i) {
			sum += size64(volume.BytesPerDays[i]);
		}
		return sum / (volume.DaySlot - first + 1);
	}

	/*
	 * Bar with the used part of a quota, all sizes in MB. Below it, the day on which the quota is used up if the
	 * downloads go on like in the last 30 days. With "resetDate" (the quota starts again) only if this is before it.
	 */
	this.quotaBar = function (quota, usedMB, usedLo, serverId, resetDate) {
		var used = usedMB < 2000 ? usedLo / 1024.0 / 1024.0 : usedMB;
		var percent = used * 100 / quota;
		var perDay = recentPerDay(serverId);
		var html = Util.bar(percent, percent >= 100 ? "danger" : percent >= 90 ? "warning" : "none",
			Util.formatSizeMB(used), Util.formatSizeMB(quota));

		if (percent >= 100) {
			return html + '<div class="txt-important">' + I18n.translate("stat_quota_used_up") + "</div>";
		}
		var days = perDay > 0 ? (quota - used) / perDay : Infinity;
		var end = new Date(Date.now() + days * MS_PER_DAY);
		if (days < 3650 && !(resetDate && end >= resetDate)) {
			html += "<div>" + I18n.translate("stat_quota_until", Util.formatDay(end)) + "</div>";
		}
		return html;
	};

	// Best day and month, the average per day, and how this month compares with the last one.
	function calculateRecords(volume) {
		var records = { bestDay: 0, bestDaySlot: 0, bestMonth: 0, bestMonthDate: null, average: 0, change: null };
		var months = {};
		var sum = 0;
		var today = new Date((volume.FirstDay + volume.DaySlot) * MS_PER_DAY);
		var month = today.getUTCFullYear() * 12 + today.getUTCMonth();
		var thisMonth = 0;
		var lastMonth = 0;

		for (var i = 0; i <= volume.DaySlot; ++i) {
			var size = size64(volume.BytesPerDays[i]);
			var date = new Date((volume.FirstDay + i) * MS_PER_DAY);
			var key = date.getUTCFullYear() * 12 + date.getUTCMonth();
			sum += size;
			months[key] = (months[key] || 0) + size;
			if (size > records.bestDay) {
				records.bestDay = size;
				records.bestDaySlot = volume.FirstDay + i;
			}
			if (months[key] > records.bestMonth) {
				records.bestMonth = months[key];
				records.bestMonthDate = date;
			}
			// for a fair comparison only the same days of the last month, for example 1 to 24
			if (date.getUTCDate() <= today.getUTCDate()) {
				if (key === month) thisMonth += size;
				if (key === month - 1) lastMonth += size;
			}
		}
		records.average = volume.DaySlot >= 0 ? sum / (volume.DaySlot + 1) : 0;
		// not if counting started in the middle of the last month
		var lastMonthStart = Date.UTC(today.getUTCFullYear(), today.getUTCMonth() - 1, 1) / MS_PER_DAY;
		if (lastMonth > 0 && volume.FirstDay <= lastMonthStart) {
			records.change = Math.round((thisMonth / lastMonth - 1) * 100);
		}
		return records;
	}

	function updateServerDetails(server) {
		if (!servervolumes || !servervolumes[server.id])
			return;

		var serverVolume = servervolumes[server.id];
		var daySlot = serverVolume.DaySlot;
		var week = datetime.getWeek();
		var month = datetime.getMonth();
		var weekSizes = calculateSizePerDays(
			week,
			serverVolume.BytesPerDays,
			serverVolume.FirstDay,
			daySlot
		);
		server.weekSizeMB = weekSizes.sizeMB;
		server.weekSizeLo = weekSizes.sizeLo;
		var monthSizes = calculateSizePerDays(
			month,
			serverVolume.BytesPerDays,
			serverVolume.FirstDay,
			daySlot
		);
		server.monthSizeMB = monthSizes.sizeMB;
		server.monthSizeLo = monthSizes.sizeLo;
		var year = datetime.getYear();
		var yearSizes = calculateSizePerDays(
			year,
			serverVolume.BytesPerDays,
			serverVolume.FirstDay,
			daySlot
		);
		server.yearSizeMB = yearSizes.sizeMB;
		server.yearSizeLo = yearSizes.sizeLo;
		server.todaySizeMB = serverVolume.BytesPerDays[daySlot].SizeMB;
		server.todaySizeLo = serverVolume.BytesPerDays[daySlot].SizeLo;
		server.totalSizeMB = serverVolume.TotalSizeMB;
		server.totalSizeLo = serverVolume.TotalSizeLo;
		server.customSizeMB = serverVolume.CustomSizeMB;
		server.customSizeLo = serverVolume.CustomSizeLo;
		server.lastResetDate = Util.formatDateTime(serverVolume.CountersResetTime);
		server.customResetDate = Util.formatDateTime(serverVolume.CustomTime);

		var successSum = 0;
		var failedSum = 0;
		serverVolume.ArticlesPerDays.forEach(function (articles) {
			successSum += articles.Success;
			failedSum += articles.Failed;
		});

		var completion =
			successSum + failedSum > 0
				? Util.round0((successSum * 100.0) / (successSum + failedSum)) + "%"
				: "--";

		if (failedSum > 0 && completion === "100%") {
			completion = "99.9%";
		}

		var $successArticles = $(
			"<span>".concat(Util.formatNumber(successSum), "</span>")
		).addClass("txt-success");

		var $failedArticles = $(
			"<span>".concat(Util.formatNumber(failedSum), "</span>")
		).addClass("txt-important");

		server.$details.find(".server-details__articles")
			.empty()
			.append($successArticles, " / ", $failedArticles);

		server.$details.find(".server-details__today").text(
			Util.formatSizeMB(server.todaySizeMB, server.todaySizeLo)
		);
		server.$details.find(".server-details__week").text(
			Util.formatSizeMB(server.weekSizeMB, server.weekSizeLo)
		);
		var records = calculateRecords(serverVolume);
		var $month = server.$details.find(".server-details__month").text(
			Util.formatSizeMB(server.monthSizeMB, server.monthSizeLo)
		);
		if (records.change !== null) {
			$month.append($("<span>").addClass("server-details__change")
				.text((records.change > 0 ? "+" : records.change < 0 ? "\u2212" : "") + Math.abs(records.change) + " %")
				.attr("title", I18n.translate("stat_change_title")));
		}
		var monthFormat = new Intl.DateTimeFormat(I18n.getLocale(), { year: "numeric", month: "short", timeZone: "UTC" });
		server.$details.find(".server-details__average").text(Util.formatSizeMB(records.average));
		server.$details.find(".server-details__best-day").text(records.bestDay === 0 ? "-" :
			Util.formatSizeMB(records.bestDay) + " (" + Util.formatDay(new Date(records.bestDaySlot * MS_PER_DAY), true) + ")");
		server.$details.find(".server-details__best-month").text(records.bestMonth === 0 ? "-" :
			Util.formatSizeMB(records.bestMonth) + " (" + monthFormat.format(records.bestMonthDate) + ")");
		server.$details.find(".server-details__year").text(
			Util.formatSizeMB(server.yearSizeMB, server.yearSizeLo)
		);
		server.$details.find(".server-details__total").text(
			Util.formatSizeMB(server.totalSizeMB, server.totalSizeLo)
		);
		server.$details.find(".server-details__custom")
			.text(Util.formatSizeMB(server.customSizeMB, server.customSizeLo))
			.attr("title", I18n.translate("stat_dialog_reset_on", server.customResetDate));
		if (server.quota > 0) {
			server.$details.find(".server-details__quota").html(
				Statistics.quotaBar(server.quota, server.customSizeMB, server.customSizeLo, server.id)
			);
			server.$details.find(".server-details__quota-row").removeClass("hide");
		} else {
			server.$details.find(".server-details__quota-row").addClass("hide");
		}
		server.$details.find(".server-details__completion").text(completion);
		server.showDetails();
	}

	function makeSpinner(server) {
		var $spinner = $(".statistics__chart-spinner-template").children().clone();
		$spinner.find("i").attr("id", server.id + "_ChartSpinner-" + server.activeChart);
		return $spinner;
	}

	function makeConfigServerBtn(server) {
		var $btn = $(
			'<button class="btn btn-default" data-i18n-title="btn_server_config_title">'
			+ '<i class="material-icon"><svg aria-hidden="true"><use href="' + Util.iconUrl('settings') + '"></use></svg></i>'
			+ '<span data-i18n="btn_server_config"></span>'
			+ '</button>'
		);
		I18n.translatePage($btn);

		$btn
			.attr("data-optid", "S_Server" + server.id + "_Active")
			.on("click", function (ev) {
				Options.setOnPageRenderedCallback(function() {
					$("a[href$='#NEWS-SERVERS']").click();
					Config.scrollToOption(ev, $btn);
				});
				$('#ConfigTabLink').click();
			});

		return $btn;
	}

	this.navigateToNewsServersConfiguration = function() {
		Options.setOnPageRenderedCallback(function() {
			$("a[href$='#NEWS-SERVERS']").click();
		});
		$('#ConfigTabLink').click();
	}

	function makeToggleChartBtn(server) {
		var $container = $(".statistics__chart-toggle-template").children().clone();
		I18n.translatePage($container);

		var $speedChartBtn = $container.find(".chart-toggle-speed");
		var $volumeChartBtn = $container.find(".chart-toggle-data");

		$speedChartBtn.on("click", function () {
			server.toggleChart();
			redrawChart(server);
		});
		$volumeChartBtn.on("click", function () {
			server.toggleChart();
			redrawChart(server);
		});

		server.$speedChartBtn = $speedChartBtn;
		server.$volumeChartBtn = $volumeChartBtn;
		return $container;
	}

	function makeSpeedChart(server) {
		var $container = $(".statistics__speed-chart-template").children().clone();
		I18n.translatePage($container);

		var $title = makeToggleChartBtn(server);
		$container.prepend($title);

		$container.find(".speed-range-min").attr("id", server.makeId(server.SPEED_CHART + "_MIN"))
			.on("click", function () { chooseRange(server, "MIN"); });
		$container.find(".speed-range-5min").attr("id", server.makeId(server.SPEED_CHART + "_5MIN"))
			.on("click", function () { chooseRange(server, "5MIN"); });
		$container.find(".speed-range-hour").attr("id", server.makeId(server.SPEED_CHART + "_HOUR"))
			.on("click", function () { chooseRange(server, "HOUR"); });

		$container.find(".speed-range-min2").attr("id", server.makeId(server.SPEED_CHART + "_MIN2"))
			.on("click", function () { chooseRange(server, "MIN"); });
		$container.find(".speed-range-5min2").attr("id", server.makeId(server.SPEED_CHART + "_5MIN2"))
			.on("click", function () { chooseRange(server, "5MIN"); });
		$container.find(".speed-range-hour2").attr("id", server.makeId(server.SPEED_CHART + "_HOUR2"))
			.on("click", function () { chooseRange(server, "HOUR"); });

		$container.find(".statistics__tooltip").attr("id", server.makeId(server.SPEED_CHART + "_TOOLTIP"));
		$container.find(".statistics__tooltip-unit").attr("id", server.makeId(server.SPEED_CHART + "_TOOLTIP_UNIT"));
		$container.find(".statistics__chart").attr("id", server.makeId(server.SPEED_CHART + "_CHART"));

		return $container;
	}

	function makeVolumeChart(server) {
		var $container = $(".statistics__volume-chart-template").children().clone();
		I18n.translatePage($container);

		var $title = makeToggleChartBtn(server);
		$container.prepend($title);

		$container.find(".volume-range-day").attr("id", server.makeId(server.VOLUME_CHART + "_DAY"))
			.on("click", function () { chooseRange(server, "DAY"); redrawVolumeChart(server); });
		$container.find(".volume-range-week").attr("id", server.makeId(server.VOLUME_CHART + "_WEEK"))
			.on("click", function () { chooseRange(server, "WEEK"); redrawVolumeChart(server); });
		$container.find(".volume-range-month").attr("id", server.makeId(server.VOLUME_CHART + "_MONTH"))
			.on("click", function () { chooseRange(server, "MONTH"); redrawVolumeChart(server); });
		$container.find(".volume-range-year").attr("id", server.makeId(server.VOLUME_CHART + "_YEAR"))
			.on("click", function () { chooseRange(server, "YEAR"); redrawVolumeChart(server); });
		$container.find(".volume-range-all").attr("id", server.makeId(server.VOLUME_CHART + "_ALL"))
			.on("click", function () { chooseRange(server, "ALL"); redrawVolumeChart(server); });

		$container.find(".volume-range-day2").attr("id", server.makeId(server.VOLUME_CHART + "_DAY2"))
			.on("click", function () { chooseRange(server, "DAY"); redrawVolumeChart(server); });
		$container.find(".volume-range-week2").attr("id", server.makeId(server.VOLUME_CHART + "_WEEK2"))
			.on("click", function () { chooseRange(server, "WEEK"); redrawVolumeChart(server); });
		$container.find(".volume-range-month2").attr("id", server.makeId(server.VOLUME_CHART + "_MONTH2"))
			.on("click", function () { chooseRange(server, "MONTH"); redrawVolumeChart(server); });
		$container.find(".volume-range-year2").attr("id", server.makeId(server.VOLUME_CHART + "_YEAR2"))
			.on("click", function () { chooseRange(server, "YEAR"); redrawVolumeChart(server); });
		$container.find(".volume-range-all2").attr("id", server.makeId(server.VOLUME_CHART + "_ALL2"))
			.on("click", function () { chooseRange(server, "ALL"); redrawVolumeChart(server); });

		var $startDateInput = $container.find(".statistics__start-date");
		var $endDateInput = $container.find(".statistics__end-date");
		var startDateStr = datetime.formatDateForInput(server.startCustomDate);
		var endDateStr = datetime.formatDateForInput(server.endCustomDate);

		$startDateInput.val(startDateStr).attr("max", endDateStr).on("change", function () {
			var startDate = $(this).val();
			chooseRange(server, "CUSTOM");
			server.startCustomDate = new Date(startDate);
			$endDateInput.attr("min", datetime.formatDateForInput(startDate));
			redrawVolumeChart(server);
		});
		$endDateInput.val(endDateStr).attr("min", startDateStr).on("change", function () {
			var endDate = $(this).val();
			chooseRange(server, "CUSTOM");
			server.endCustomDate = new Date(endDate);
			$startDateInput.attr("max", datetime.formatDateForInput(endDate));
			redrawVolumeChart(server);
		});

		$container.find(".statistics__tooltip").attr("id", server.makeId(server.VOLUME_CHART + "_TOOLTIP"));
		$container.find(".statistics__chart").attr("id", server.makeId(server.VOLUME_CHART + "_CHART"));

		return $container;
	}

	function servervolumesLoaded(volumes) {
		if (!volumes || !volumes.length) return;
		var sameDay = servervolumes && servervolumes.length > 0 && servervolumes[0] && volumes[0] &&
			servervolumes[0].DaySlot === volumes[0].DaySlot;
		servervolumes = volumes;

		if (!sameDay) {
			datetime.recalculate();
		}

		VolumeStrip.update(volumes);
		// On another page nothing is visible; "redraw" is called when the page is opened.
		if ($StatisticsTable.is(":visible") && !document.hidden) {
			updateServersDetails(serverStats);
			redrawCharts(serverStats);
		}
	}

	function redrawCharts(serverStats) {
		for (var key in serverStats) {
			if (Object.prototype.hasOwnProperty.call(serverStats, key)) {
				var server = serverStats[key];
				redrawChart(server);
			}
		}
	}

	function size64(size) {
		return size.SizeMB < 2000 ? size.SizeLo / 1024.0 / 1024.0 : size.SizeMB;
	}

	function redrawSpeedChart(server) {
		var serverNo = server.id;
		if (!servervolumes || !servervolumes[serverNo]) return;
		var serverData = server.getChartData();
		var curRange = serverData.range;
		var dataLabels = [];
		var chartSpeedMB = [];
		var chartSpeedB = [];
		var chartSpeedBits = [];
		var curPoint = null;
		var sumMb = 0;
		var sumLo = 0;
		var maxSizeMB = 0;
		var maxSizeLo = 0;

		function addData(data, dataLabel, timeIntervalSeconds) {
			dataLabels.push(dataLabel);
			var sizeMB = size64(data);
			var speedMB = (sizeMB / timeIntervalSeconds);
			var speedLoMB = (data.SizeLo / timeIntervalSeconds);
			chartSpeedMB.push(speedMB);
			chartSpeedB.push(speedMB * 1024.0 * 1024.0);
			chartSpeedBits.push(speedMB * 1024.0 * 1024.0 * 8);
			if (speedMB > maxSizeMB) {
				maxSizeMB = speedMB;
			}
			if (speedLoMB > maxSizeLo) {
				maxSizeLo = speedLoMB;
			}
			sumMb += speedMB;
			sumLo += speedLoMB;
		}

		function rerangeCircularBuffer(buffer, currentSlot) {
			var rearranged = [];
			for (var i = currentSlot + 1; i < buffer.length; i++) {
				rearranged.push(buffer[i]);
			}
			for (var i = 0; i <= currentSlot; i++) {
				rearranged.push(buffer[i]);
			}
			return rearranged;
		}

		function drawMinuteGraph() {
			if (!servervolumes[serverNo].BytesPerSeconds) return;
			var buffer = rerangeCircularBuffer(
				servervolumes[serverNo].BytesPerSeconds,
				servervolumes[serverNo].SecSlot
			);
			for (var i = 0; i < buffer.length; i++) {
				// the current slot may be not fully filled yet,
				// to make the chart smoother for current slot 
				// we show the previous slot as current.
				var s = I18n.translate('time_seconds_short');
				if (i === 59) {
					addData(buffer[58], i + s, 1);
				}
				else {
					addData(buffer[i], i + s, 1);
				}
			}
			curPoint = 59;
		}

		function drawFiveMinuteGraph() {
			if (!servervolumes[serverNo].BytesPerMinutes) return;
			var buffer = rerangeCircularBuffer(
				servervolumes[serverNo].BytesPerMinutes,
				servervolumes[serverNo].MinSlot
			);
			var m = I18n.translate('time_minutes_short');
			for (var i = 55; i < buffer.length; i++) {
				addData(buffer[i], (i - 55) + m, 60);
			}
			curPoint = 4;
		}

		function drawHourGraph() {
			if (!servervolumes[serverNo].BytesPerMinutes) return;
			var buffer = rerangeCircularBuffer(
				servervolumes[serverNo].BytesPerMinutes,
				servervolumes[serverNo].MinSlot
			);
			var m = I18n.translate('time_minutes_short');
			for (var i = 0; i < buffer.length; i++) {
				addData(buffer[i], i + m, 60);
			}
			curPoint = 59;
		}

		if (curRange === "MIN") {
			drawMinuteGraph();
		} else if (curRange === "5MIN") {
			drawFiveMinuteGraph();
		} else if (curRange === "HOUR") {
			drawHourGraph();
		}

		if (server.activeChart !== server.SPEED_CHART) {
			return;
		}

		var useBits = (I18n.getSpeedUnit() === 'Mb/s');
		var unitSuffix = useBits ? 'b/s' : 'B/s';
		var kBase = 1000;
		var speedValues = useBits ? chartSpeedBits : chartSpeedB;
		var effectiveMaxSize = useBits ? (maxSizeMB * 1024 * 1024 * 8) / (kBase * kBase) : (maxSizeMB * 1024 * 1024) / (kBase * kBase);

		var serieData =
			effectiveMaxSize >= kBase * kBase
				? speedValues.map(function(b){return b / (kBase*kBase*kBase*kBase);})
				: effectiveMaxSize >= kBase
					? speedValues.map(function(b){return b / (kBase*kBase*kBase);})
					: effectiveMaxSize >= 1
						? speedValues.map(function(b){return b / (kBase*kBase);})
						: speedValues.map(function(b){return b / kBase;});
		var units =
			effectiveMaxSize >= kBase * kBase
				? " T" + unitSuffix
				: effectiveMaxSize >= kBase
					? " G" + unitSuffix
					: effectiveMaxSize >= 1
						? " M" + unitSuffix
						: " K" + unitSuffix;
		server.setChartData({
			data: serieData,
			dataMB: chartSpeedMB,
			dataBits: chartSpeedBits,
			curPoint: curPoint,
			units: units,
			range: curRange,
			labels: dataLabels
		});

		server.showChart();
		server.hideSpinner();

		var $chart = $("#" + server.makeId(server.SPEED_CHART + "_CHART"));
		if (!$chart) return;
		if (!isParentContainerRendered($chart)) {
			server.hideChart();
			server.showSpinner();
			return;
		}

		LineChart.draw($chart, {
			values: serieData,
			units: units,
			marked: curPoint,
			onHover: function(index) { speedChartMouseOver(server, index); },
			onLeave: function() { speedChartMouseExit(server); }
		});
	}

	function redrawVolumeChart(server) {
		var serverNo = server.id;
		if (!servervolumes || !servervolumes[serverNo]) return;
		var serverData = server.getChartData();
		var startCustomDate = server.startCustomDate;
		var endCustomDate = server.endCustomDate;
		var curRange = serverData.range;
		var dataLabels = [];
		var chartDataTB = [];
		var chartDataGB = [];
		var chartDataMB = [];
		var chartDataKB = [];
		var chartDataB = [];
		var curPoint = null;
		var sumMB = 0;
		var sumLo = 0;
		var maxSizeMB = 0;
		var maxSizeLo = 0;

		function addData(bytes, dataLab) {
			dataLabels.push(dataLab);
			if (bytes === null) {
				chartDataTB.push(null);
				chartDataGB.push(null);
				chartDataMB.push(null);
				chartDataKB.push(null);
				chartDataB.push(null);
				return;
			}
			chartDataTB.push(bytes.SizeMB / 1024.0 / 1024.0);
			chartDataGB.push(bytes.SizeMB / 1024.0);
			chartDataMB.push(size64(bytes));
			chartDataKB.push(bytes.SizeLo / 1024.0);
			chartDataB.push(bytes.SizeLo);
			if (bytes.SizeMB > maxSizeMB) {
				maxSizeMB = bytes.SizeMB;
			}
			if (bytes.SizeLo > maxSizeLo) {
				maxSizeLo = bytes.SizeLo;
			}
			sumMB += bytes.SizeMB;
			sumLo += bytes.SizeLo;
		}

		function drawGraph(dates) {
			if (!servervolumes[serverNo].BytesPerDays) return;
			var bytesPerDays = servervolumes[serverNo].BytesPerDays;
			var firstDay = servervolumes[serverNo].FirstDay;
			var daySlot = servervolumes[serverNo].DaySlot;
			var currDaySlot = Util.getDaySinceUnixEpoch(datetime.getCurrentDay());
			for (var i = 0; i < dates.length; ++i) {
				var date = dates[i];
				var label = Util.formatDay(date, true);
				var slot = Util.getDaySinceUnixEpoch(date);
				if (slot >= firstDay) {
					var idx = slot - firstDay;
					if (idx <= daySlot) {
						addData(bytesPerDays[idx], label);
					}
					else {
						addData({ SizeMB: 0, SizeLo: 0 }, label);
					}
				} else {
					addData({ SizeMB: 0, SizeLo: 0 }, label);
				}

				if (currDaySlot == slot) {
					curPoint = i;
				}
			}
		}

		// One point per month with the sum of its days. Both days are counted from 1 January 1970, like in the statistics.
		function drawMonths(firstSlot, lastSlot) {
			var volume = servervolumes[serverNo];
			var today = Util.getDaySinceUnixEpoch(datetime.getCurrentDay());
			var format = new Intl.DateTimeFormat(I18n.getLocale(), { year: "numeric", month: "short", timeZone: "UTC" });
			var sum = null;
			var date = null;

			for (var slot = firstSlot; slot <= lastSlot; ++slot) {
				var day = new Date(slot * MS_PER_DAY);
				if (!date || day.getUTCMonth() !== date.getUTCMonth()) {
					if (sum) {
						addData(sum, format.format(date));
					}
					sum = { SizeMB: 0, SizeLo: 0 };
					date = day;
				}

				var bytes = slot - volume.FirstDay <= volume.DaySlot ? volume.BytesPerDays[slot - volume.FirstDay] : null;
				if (bytes) {
					sum.SizeMB += bytes.SizeMB;
					sum.SizeLo += bytes.SizeLo;
				}
				if (slot === today) {
					curPoint = dataLabels.length; // the point of this month is added after its last day
				}
			}
			addData(sum, format.format(date));
		}

		function drawDayGraph() {
			if (!servervolumes[serverNo].BytesPerHours) return;
			var h = I18n.translate('time_hours_short');
			var bytesPerHours = servervolumes[serverNo].BytesPerHours;
			for (var i = 0; i < 24; ++i) {
				addData(bytesPerHours[i], i + h);
			}
			curPoint = servervolumes[serverNo].HourSlot;
		}

		if (curRange == "DAY") {
			drawDayGraph();
		}
		else if (curRange == "WEEK") {
			var dates = datetime.getWeekRange();
			drawGraph(dates);

		}
		else if (curRange == "MONTH") {
			var dates = datetime.getMonthRange();
			drawGraph(dates);
		}
		else if (curRange == "YEAR") {
			var dates = datetime.getYearRange();
			drawMonths(Util.getDaySinceUnixEpoch(dates[0]), Util.getDaySinceUnixEpoch(dates[dates.length - 1]));
		}
		else if (curRange == "ALL") {
			// from the first day with statistics: by days for up to two months, by months for a longer time
			var firstSlot = servervolumes[serverNo].FirstDay;
			// NZBGet can run in another time zone, where it is already tomorrow.
			var lastSlot = Math.max(Util.getDaySinceUnixEpoch(datetime.getCurrentDay()), firstSlot + servervolumes[serverNo].DaySlot);
			if (lastSlot - firstSlot < 62) {
				drawGraph(datetime.getDateRange(new Date(firstSlot * MS_PER_DAY), new Date(lastSlot * MS_PER_DAY)));
			} else {
				drawMonths(firstSlot, lastSlot);
			}
		}
		else if (curRange == "CUSTOM") {
			var dates = datetime.getDateRange(startCustomDate, endCustomDate);
			drawGraph(dates);
		}
		else {
			return;
		}

		if (server.activeChart !== server.VOLUME_CHART) {
			return;
		}

		var serieData =
			maxSizeMB > 1024 * 1024
				? chartDataTB
				: maxSizeMB > 1024
					? chartDataGB
					: maxSizeMB > 1 || maxSizeLo == 0
						? chartDataMB
						: maxSizeLo > 1024
							? chartDataKB
							: chartDataB;

		if (serieData.length === 0) return;

		var units =
			maxSizeMB > 1024 * 1024
				? " TB"
				: maxSizeMB > 1024
					? " GB"
					: maxSizeMB > 1 || maxSizeLo == 0
						? " MB"
						: maxSizeLo > 1024
							? " KB"
							: " B";

		server.setChartData({
			data: serieData,
			dataMB: chartDataMB,
			dataLo: chartDataB,
			range: curRange,
			units: units,
			curPoint: curPoint,
			labels: dataLabels,
			sumMB: sumMB,
			sumLo: sumLo
		});

		server.showChart();
		server.hideSpinner();

		var $chart = $("#" + server.makeId(server.VOLUME_CHART + "_CHART"));
		if (!$chart) return;
		if (!isParentContainerRendered($chart)) {
			server.hideChart();
			server.showSpinner();
			return;
		}

		LineChart.draw($chart, {
			values: serieData,
			units: units,
			labels: dataLabels,
			marked: curPoint,
			onHover: function(index) { volumeChartMouseOver(server, index); },
			onLeave: function() { volumeChartMouseExit(server); }
		});
	}

	function isParentContainerRendered($chart) {
		return $chart.parent().width() > 0;
	}

	function redrawChart(server) {
		if (!server) return;
		if (server.activeChart === server.SPEED_CHART) {
			redrawSpeedChart(server);
		} else {
			redrawVolumeChart(server);
		}
	}

	function speedChartMouseOver(server, index) {
		var data = server.getChartData();
		if (!data || !data.dataMB || !data.labels) return;


		var $tooltip = $("#" + server.makeId(server.SPEED_CHART + "_TOOLTIP"));
		var $tooltipUnit = $("#" + server.makeId(server.SPEED_CHART + "_TOOLTIP_UNIT"));
		if (!$tooltip || !$tooltipUnit) return;

		var valueMB = data.dataMB[index];
		var label = data.labels[index];
		var title = '';
		if (valueMB === undefined || valueMB === null) {
			var useBits = (I18n.getSpeedUnit() === 'Mb/s');
			title = useBits ? "0.0 Mb/s" : "0.0 MB/s";
		} else {
			title = Util.formatSpeed(valueMB * 1024 * 1024);
		}
		$tooltipUnit.html(
			"<span>" + label + " " + "</span>" +
			'<span class="stat-size">' + title + '</span>',
		);
	}

	function volumeChartMouseOver(server, index) {
		var data = server.getChartData();
		if (!data || !data.labels || !data.dataMB || !data.dataLo) return;

		var $tooltip = $("#" + server.makeId(server.VOLUME_CHART + "_TOOLTIP"));

		if (!$tooltip) return;

		var data = server.getChartData();
		$tooltip.html(
			data.labels[index] +
			': <span class="stat-size">' +
			Util.formatSizeMB(data.dataMB[index], data.dataLo[index]) +
			"</span>"
		);
	}

	function speedChartMouseExit(server) {
		var $tooltip = $("#" + server.makeId(server.SPEED_CHART + "_TOOLTIP"));
		var $tooltipUnit = $("#" + server.makeId(server.SPEED_CHART + "_TOOLTIP_UNIT"));
		if (!$tooltip || !$tooltipUnit) return;

		var data = server.getChartData();
		if (!data || !data.dataBits || data.curPoint === null) return;

		var valueBytes = data.dataBits[data.curPoint] || 0;
		if (!(I18n.getSpeedUnit() === 'Mb/s')) {
			valueBytes = (data.dataMB[data.curPoint] || 0) * 1024 * 1024;
		} else {
			// formatSpeed multiplies by 8 internally if Mb/s is selected, so we must divide the stored bits by 8 to get raw bytes for it
			valueBytes = valueBytes / 8;
		}
		
		var title = Util.formatSpeed(valueBytes);
		
		$tooltipUnit.html('<span class="stat-size">' + title + '</span>');
	}

	function volumeChartMouseExit(server) {
		var $tooltip = $("#" + server.makeId(server.VOLUME_CHART + "_TOOLTIP"));
		if (!$tooltip) return;
		var data = server.getChartData();
		if (data.sumMB == null || data.sumLo == null || (data.sumMB === 0 && data.sumLo === 0)) return;

		var title = Util.formatSizeMB(data.sumMB, data.sumLo);
		var selectedPeriodTxt = I18n.translate('label_selected_period');
		$tooltip.html(
			selectedPeriodTxt + " " + '<span class="stat-size">' + title + "</span>"
		);
	}

	function chooseRange(server, range) {
		var data = server.getChartData();
		updateRangeButtons(server, range, data.range);
		data.range = range;
		redrawChart(server);
	}

	function updateRangeButtons(server, range, prevRange) {
		rangeButtons(server, server.activeChart, prevRange).removeClass("btn-active");
		markRange(server, server.activeChart, range);
	}

	function markRange(server, chartId, range) {
		rangeButtons(server, chartId, range).addClass("btn-active");
	}

	// There are two for each range, one has a shorter text for narrow windows.
	function rangeButtons(server, chartId, range) {
		return $(
			"#" + server.makeId(chartId + "_" + range) + "," +
			"#" + server.makeId(chartId + "_" + range) + "2"
		);
	}
})(jQuery);
