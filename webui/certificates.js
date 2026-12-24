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
 * Dialog behind the seal in the top bar: where the root certificates come from, which certificate each server showed on
 * its last encrypted connection, and a short log. The data comes from the API method "certificates" and is loaded again
 * while the dialog is open, so new connections show up by themselves. Names and reasons come from foreign servers, all of
 * them go through Util.textToHtml.
 */

/*** CERTIFICATES *********************************************************/

var Certificates = (new function($)
{
	'use strict';

	var REFRESH_MS = 2000;

	var $Dialog;
	var $Body;
	var $Download;
	var $Check;
	var timer = null;
	var busy = false;
	var loadId = 0;

	this.init = function()
	{
		$Dialog = $('#CertDialog');
		$Body = $('#CertDialog_Body');
		$Download = $('#CertDialog_Download');
		$Check = $('#CertDialog_Check');

		$('#CertSeal').click(show);
		$Download.click(function(e) { e.preventDefault(); run('downloadcertificates'); });
		$Check.click(function(e) { e.preventDefault(); run('checkcertificates'); });
		$Dialog.on('hidden', function()
		{
			clearTimeout(timer);
			timer = null;
			loadId++; // an answer that is still on its way is not wanted any more
		});
	}

	function show(e)
	{
		e.preventDefault();
		$Body.empty();
		$Download.hide();
		// Both buttons are refused by the server for the restricted user.
		$Check.toggle(!Options.restricted);
		$Dialog.modal({backdrop: true});
		load();
	}

	function load()
	{
		var id = ++loadId;
		clearTimeout(timer);
		RPC.call('certificates', [], function(state)
		{
			if (id !== loadId)
			{
				return;
			}
			redraw(state);
			timer = setTimeout(load, REFRESH_MS);
		});
	}

	// Both methods answer when they are done, which can take some seconds.
	function run(method)
	{
		if (busy)
		{
			return;
		}
		setBusy(true);
		var done = function()
		{
			setBusy(false);
			if ($Dialog.is(':visible'))
			{
				load();
			}
		};
		// A failed download is in the log and needs no other message.
		RPC.call(method, [], done, done);
	}

	function setBusy(value)
	{
		busy = value;
		$Download.add($Check).toggleClass('disabled', value);
		Util.show('#CertDialog_Transmit', value);
	}

	function redraw(state)
	{
		$Download.toggle(!Options.restricted && $.inArray(state.Source, ['Downloaded', 'BuiltIn', 'Missing']) > -1);

		var html = headHtml(state) + factsHtml(state) + connectionsHtml(state.Connections) + logHtml(state.Log);
		// Not drawn again without a change: this keeps a selected text and the position in the log.
		if ($Body.data('html') !== html || $Body.is(':empty'))
		{
			$Body.data('html', html).html(html);
			var log = $Body.find('.cert-log')[0];
			if (log)
			{
				log.scrollTop = log.scrollHeight;
			}
		}
	}

	function headHtml(state)
	{
		var kinds = {
			Downloaded: ['ok', 'verified', 'cert_checked', 'cert_current'],
			File: ['ok', 'verified', 'cert_checked', 'cert_from_file'],
			BuiltIn: ['warning', 'verified', 'cert_checked', 'cert_maybe_old'],
			Missing: ['error', 'error', 'cert_none', 'cert_none_desc'],
			Off: ['error', 'error', 'cert_unchecked', 'cert_seal_off']
		};
		var kind = kinds[state.Source] || kinds.File;
		return '<div class="cert-head"><span class="cert-seal--' + kind[0] + '"><svg aria-hidden="true"><use href="' +
			Util.iconUrl(kind[1]) + '"></use></svg></span><div><strong>' + text(kind[2]) + '</strong><br>' + text(kind[3]) +
			'</div></div>';
	}

	function factsHtml(state)
	{
		var rows = [];
		if (state.Source === 'Downloaded' || state.Source === 'BuiltIn')
		{
			rows.push(['cert_source', state.Source === 'Downloaded' ? 'curl.se (Mozilla)' : text('cert_builtin')]);
		}
		else if (state.Source === 'File')
		{
			rows.push(['cert_source', Util.textToHtml(state.File)]);
		}
		if (state.DownloadTime > 0)
		{
			rows.push(['cert_downloaded', Util.formatDateTime(state.DownloadTime)]);
		}
		if (state.ListTime > 0)
		{
			rows.push(['cert_list_date', formatDate(state.ListTime)]);
		}
		if (state.Count > 0)
		{
			rows.push(['cert_count', state.Count + ', ' +
				(state.Expired > 0 ? I18n.translate('cert_expired', state.Expired) : text('cert_none_expired'))]);
		}
		if (state.Source === 'Downloaded')
		{
			rows.push(['cert_kept', text('cert_in_memory')]);
		}

		return rows.length === 0 ? '' : '<dl class="cert-facts">' + rows.map(function(row)
		{
			return '<dt>' + text(row[0]) + '</dt><dd>' + row[1] + '</dd>';
		}).join('') + '</dl>';
	}

	function connectionsHtml(connections)
	{
		var rows = connections.map(function(connection)
		{
			var refused = connection.Status === 'Refused';
			var until = Util.joinInt64(connection.ValidUntilHi, connection.ValidUntilLo);
			var valid = until > 0 ? I18n.translate('cert_valid_until', formatDate(until)) : '';
			var info = refused ? Util.textToHtml(connection.Reason) + (valid ? '<br><small>' + valid + '</small>' : '') : valid;
			var state = refused ? text('cert_refused') : Util.textToHtml(connection.Protocol).replace('TLSv', 'TLS ') +
				(connection.Status === 'NotChecked' ? '<br><small>' + text('cert_not_checked') + '</small>' : '');
			var kind = {Accepted: 'Good', Refused: 'Bad'}[connection.Status] || 'Info';
			return '<div>' + dot(kind) + '<strong>' + Util.textToHtml(connection.Host) + '</strong><span>' + info +
				'</span><span>' + Util.textToHtml(connection.Issuer) + '</span><span class="cert-state">' + state + '</span></div>';
		});

		return '<h4>' + text('cert_connections') + '</h4>' + (rows.length > 0 ?
			'<div class="cert-connections">' + rows.join('') + '</div>' :
			'<p class="cert-empty">' + text('cert_no_connections') + '</p>');
	}

	function logHtml(log)
	{
		return log.length === 0 ? '' : '<h4>' + text('cert_log') + '</h4><div class="cert-log">' + log.map(function(entry)
		{
			return '<div title="' + Util.formatDateTime(entry.Time) + '"><time>' + formatTime(entry.Time) + '</time>' +
				dot(entry.Kind) + '<span>' + Util.textToHtml(entry.Text) + '</span></div>';
		}).join('') + '</div>';
	}

	function dot(kind)
	{
		return '<i class="cert-dot cert-dot--' + kind.toLowerCase() + '"></i>';
	}

	function text(key)
	{
		return I18n.translate(key);
	}

	function formatDate(time)
	{
		return new Intl.DateTimeFormat(I18n.getLocale(), {day: 'numeric', month: 'short', year: 'numeric'})
			.format(new Date(time * 1000));
	}

	function formatTime(time)
	{
		var date = new Date(time * 1000);
		return ('0' + date.getHours()).slice(-2) + ':' + ('0' + date.getMinutes()).slice(-2) + ':' +
			('0' + date.getSeconds()).slice(-2);
	}
}(jQuery));
