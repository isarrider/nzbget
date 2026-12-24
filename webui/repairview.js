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
 * Post-processing of a download in the list: a line with its steps below the name, and with a click the result of the
 * par-check: missing blocks against repair blocks, and the damaged files with their holes.
 *
 * The rows of the list are built anew with each refresh, so this returns HTML and keeps only the last answer of the API
 * method "repairinfo".
 */

/*** REPAIR VIEW *******************************************************/

var RepairView = (new function($)
{
	'use strict';

	var MAX_FILES = 12;     // damaged files with a bar of their own
	var STEPS = ['check', 'blocks', 'repair', 'verify', 'unpack', 'finish'];
	var STEP_OF_STATUS = {
		LOADING_PARS: 'check', VERIFYING_SOURCES: 'check', REPAIRING: 'repair', VERIFYING_REPAIRED: 'verify',
		RENAMING: 'check', POST_DOWNLOAD_RENAMING: 'check',
		UNPACKING: 'unpack', MOVING: 'finish', POST_UNPACK_RENAMING: 'finish', EXECUTING_SCRIPT: 'finish'
	};

	// State
	var openId = 0;         // the download with the open panel
	var info = null;        // its last answer
	var loading = false;
	var seen = {};          // steps of each download that were seen since the page was opened

	this.init = function()
	{
		// The click must not reach the row, which would be selected.
		$('#DownloadsTable').on('click', '.repair-steps', function(e)
		{
			e.stopPropagation();
			var id = +$(this).attr('data-nzbid');
			openId = openId === id ? 0 : id;
			info = null;
			if (openId)
			{
				load();
			}
			Downloads.redraw(true);
		});
		$('#DownloadsTable').on('click', '.repair-panel', function(e) { e.stopPropagation(); });
	};

	function stepOf(group)
	{
		if (group.PostInfoText === 'Awaiting additional par-files')
		{
			return 'blocks';
		}
		// Files are renamed before the check, and archives once more after the repair.
		var steps = seen[group.NZBID] || {};
		var checked = steps.repair || steps.verify || steps.unpack || group.ParStatus !== 'NONE';
		return group.Status === 'RENAMING' && checked ? 'unpack' : STEP_OF_STATUS[group.Status];
	}

	// Empty for downloads that are not in post-processing or wait for it
	this.build = function(group)
	{
		var step = stepOf(group);
		if (!step || (Status.status.PostPaused && group.MinPriority < 900))
		{
			return '';
		}
		seen[group.NZBID] = seen[group.NZBID] || {};
		seen[group.NZBID][step] = true;
		if (openId === group.NZBID)
		{
			load();
		}
		return '<div class="repair-steps" data-nzbid="' + group.NZBID + '" title="' + I18n.translate('repair_title') + '">' +
			stepsHtml(group, step) + '</div>' + (openId === group.NZBID ? '<div class="repair-panel">' + panelHtml() + '</div>' : '');
	};

	function stepsHtml(group, current)
	{
		var position = STEPS.indexOf(current);
		var steps = seen[group.NZBID];
		// a quick repair can be over between two refreshes
		var repaired = group.RepairTimeSec > 0 || steps.repair || steps.verify || (openId === group.NZBID && info && info.Repaired);
		return STEPS.map(function(step, index)
		{
			// Without damage there is nothing to load, to repair and to verify.
			var skipped = index < position && (step === 'repair' || step === 'verify' ? !repaired :
				step === 'blocks' && !steps.blocks);
			var optional = index > position && position < 2 && index < 4;
			var state = skipped ? 'skipped' : index < position ? 'done' : index === position ? 'current' : 'next';
			if (step === 'blocks' && state !== 'current' && state !== 'done')
			{
				return ''; // rarely needed
			}
			var percent = index === position ? Math.round(group.PostStageProgress / 10) : 0;
			return '<span class="repair-step repair-step--' + state + (optional ? ' repair-step--optional' : '') + '"><i><i style="width:' +
				(state === 'done' ? 100 : percent) + '%"></i></i>' + (state === 'done' ? '✓ ' : '') +
				I18n.translate('repair_step_' + step) + (percent > 0 ? ' ' + percent + ' %' : '') + '</span>';
		}).join('');
	}

	function load()
	{
		if (loading)
		{
			return;
		}
		loading = true;
		var id = openId;
		RPC.call('repairinfo', [id], function(answer)
		{
			loading = false;
			var changed = JSON.stringify(answer) !== JSON.stringify(info);
			if (id === openId && changed)
			{
				info = answer;
				Downloads.redraw(true);
			}
		}, function() { loading = false; });
	}

	function sizeText(blocks)
	{
		return Util.formatSizeMB(blocks * (info.BlockSizeHi * 4294967296 + info.BlockSizeLo) / 1024 / 1024);
	}

	function panelHtml()
	{
		if (!info || !info.Checked)
		{
			return '<div class="repair-note">' + I18n.translate(info ? 'repair_not_checked' : 'repair_loading') + '</div>';
		}
		if (info.MissingBlocks === 0)
		{
			return '<div class="repair-ok">✓ ' + I18n.translate('repair_all_good', info.GoodFiles) + '</div>';
		}

		var spare = info.RepairBlocks - info.MissingBlocks;
		var whole = Math.max(info.MissingBlocks, info.RepairBlocks) * 1.25;
		var bar = function(parts) { return '<div class="repair-bar">' + parts + '</div>'; };
		var part = function(name, from, size) { return '<i class="repair-' + name + '" style="left:' + from.toFixed(2) + '%;width:' +
			size.toFixed(2) + '%"></i>'; };
		var needed = info.MissingBlocks / whole * 100;
		var loaded = info.RepairBlocks / whole * 100;

		var text, name;
		if (info.Repaired)
		{
			text = '✓ ' + I18n.translate('repair_done', info.MissingBlocks);
			name = 'ok';
		}
		else if (spare >= 0)
		{
			text = '✓ ' + I18n.translate('repair_enough', spare);
			name = 'ok';
		}
		else
		{
			text = I18n.translate(-spare <= info.MoreRepairBlocks ? 'repair_loading_more' : 'repair_not_enough', -spare);
			name = -spare <= info.MoreRepairBlocks ? 'wait' : 'bad';
		}

		return '<div class="repair-balance">' +
			'<span>' + I18n.translate('repair_missing') + '</span>' + bar(part(info.Repaired ? 'repaired' : 'missing', 0, needed)) +
			'<b>' + info.MissingBlocks + '</b><span>' + sizeText(info.MissingBlocks) + '</span>' +
			'<span>' + I18n.translate('repair_available') + '</span>' + bar(part('repaired', 0, Math.min(loaded, needed)) +
				(spare > 0 ? part('spare', needed, loaded - needed) : '')) +
			'<b>' + info.RepairBlocks + '</b><span>' +
				(info.MoreRepairBlocks > 0 ? I18n.translate('repair_more', info.MoreRepairBlocks) : '') + '</span></div>' +
			'<div class="repair-' + name + '">' + text + '</div>' + filesHtml();
	}

	function filesHtml()
	{
		var files = info.DamagedFiles.slice().sort(function(a, b) { return b.MissingBlocks - a.MissingBlocks; });
		var html = files.slice(0, MAX_FILES).map(function(file)
		{
			var holes = '';
			var position = 0;
			file.States.replace(/(\d+)([gm])/g, function(all, count, state)
			{
				if (state === 'm')
				{
					holes += '<i class="repair-' + (info.Repaired ? 'repaired' : 'missing') + '" style="left:' +
						(position / file.Blocks * 100).toFixed(2) + '%;width:' + (count / file.Blocks * 100).toFixed(2) + '%"></i>';
				}
				position += +count;
			});
			return '<span class="repair-file">' + Util.textToHtml(file.Filename) + '</span><div class="repair-bar repair-bar--file">' +
				holes + '</div><span>' + I18n.translate(info.Repaired ? 'repair_file_repaired' : 'repair_file_missing',
				file.MissingBlocks, file.Blocks) + '</span>';
		}).join('');
		var more = files.length - MAX_FILES;
		return '<div class="repair-files">' + html + '</div><div class="repair-note">' +
			(more > 0 ? I18n.translate('repair_more_files', more) + ', ' : '') +
			I18n.translate('repair_good_files', info.GoodFiles) + '</div>';
	}
}(jQuery));
