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
 * Post-processing in the list of downloads: the steps from the check to the finish, and what the par-check has found. As
 * long as the panel of a download is closed, the steps are below its name. The panel itself is in fileslist.js.
 */

/*** REPAIR VIEW *******************************************************/

var RepairView = (new function($)
{
	'use strict';

	var STEPS = ['check', 'blocks', 'repair', 'verify', 'unpack', 'finish'];
	var STEP_OF_STATUS = {
		LOADING_PARS: 'check', VERIFYING_SOURCES: 'check', REPAIRING: 'repair', VERIFYING_REPAIRED: 'verify',
		RENAMING: 'check', POST_DOWNLOAD_RENAMING: 'check',
		UNPACKING: 'unpack', MOVING: 'finish', POST_UNPACK_RENAMING: 'finish', EXECUTING_SCRIPT: 'finish'
	};

	var seen = {};          // steps of each download that were seen since the page was opened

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

	// False for downloads that are not in post-processing or wait for it
	this.isActive = function(group)
	{
		return !!stepOf(group) && !(Status.status.PostPaused && group.MinPriority < 900);
	};

	this.isDamaged = function(group)
	{
		var steps = seen[group.NZBID] || {};
		return group.Health < 1000 || !!(steps.blocks || steps.repair || steps.verify);
	};

	// The steps as HTML, empty without post-processing. "repaired": known from the par-check, see "stepsHtml".
	this.steps = function(group, repaired)
	{
		if (!this.isActive(group))
		{
			return '';
		}
		var step = stepOf(group);
		seen[group.NZBID] = seen[group.NZBID] || {};
		seen[group.NZBID][step] = true;
		return stepsHtml(group, step, repaired);
	};

	// For the cell with the name while the panel is closed; a click opens it (fileslist.js).
	this.build = function(group)
	{
		var html = this.steps(group);
		return html && !FilesList.isOpen(group) ? '<div class="repair-steps repair-steps--link" data-nzbid="' + group.NZBID +
			'" title="' + I18n.translate('repair_title') + '">' + html + '</div>' : '';
	};

	function stepsHtml(group, current, repaired)
	{
		var position = STEPS.indexOf(current);
		var steps = seen[group.NZBID];
		// a quick repair can be over between two refreshes
		repaired = repaired || group.RepairTimeSec > 0 || steps.repair || steps.verify;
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

	// The result of the par-check in one line. "info" is the answer of the API method "repairinfo".
	this.summary = function(info)
	{
		if (!info || (!info.Checked && !info.TotalFiles))
		{
			return '<span class="repair-note">' + I18n.translate(info ? 'repair_not_checked' : 'repair_loading') + '</span>';
		}
		if (!info.Checked)
		{
			return '<b class="repair-wait">' + I18n.translate('repair_progress', info.CheckedFiles, info.TotalFiles) + '</b> ' +
				I18n.translate('repair_so_far', info.MissingBlocks);
		}
		if (info.MissingBlocks === 0)
		{
			return '<b class="repair-ok">✓ ' + I18n.translate('repair_all_good', info.GoodFiles) + '</b>';
		}

		var spare = info.RepairBlocks - info.MissingBlocks;
		var details = I18n.translate('repair_missing') + ': <b>' + info.MissingBlocks + '</b> (' + sizeText(info, info.MissingBlocks) +
			'), ' + I18n.translate('repair_available') + ': <b>' + info.RepairBlocks + '</b>' +
			(info.MoreRepairBlocks > 0 ? ', ' + I18n.translate('repair_more', info.MoreRepairBlocks) : '');
		if (info.Repaired)
		{
			return '<b class="repair-ok">✓ ' + I18n.translate('repair_done', info.MissingBlocks) + '</b>';
		}
		if (spare >= 0)
		{
			return '<b class="repair-ok">✓ ' + I18n.translate('repair_enough', spare) + '</b><br>' + details + needsHtml(info);
		}
		var possible = -spare <= info.MoreRepairBlocks;
		return '<b class="' + (possible ? 'repair-wait' : 'repair-bad') + '">' +
			I18n.translate(possible ? 'repair_loading_more' : 'repair_not_enough', -spare) + '</b><br>' + details;
	};

	// The comparison with the par2-file while the download is still loading, in one line
	this.live = function(info)
	{
		if (!info || !info.Live || (info.CheckedFiles === 0 && info.MissingBlocks === 0))
		{
			return '';
		}
		var texts = [];
		if (info.MissingBlocks > 0)
		{
			var available = info.RepairBlocks + info.MoreRepairBlocks;
			var enough = available >= info.MissingBlocks;
			texts.push('<b class="' + (enough ? 'repair-wait' : 'repair-bad') + '">' +
				I18n.translate('repair_live_missing', info.MissingBlocks, sizeText(info, info.MissingBlocks)) + '</b>');
			texts.push(enough ? I18n.translate('repair_live_enough', available) :
				'<span class="repair-bad">' + I18n.translate('repair_not_enough', info.MissingBlocks - available) + '</span>');
		}
		else if (info.DifferentFiles === 0)
		{
			texts.push('<b class="repair-ok">✓ ' + I18n.translate('repair_live_good') + '</b>');
		}
		if (info.DifferentFiles > 0)
		{
			texts.push('<span class="repair-wait">' + I18n.translate('repair_live_different', info.DifferentFiles) + '</span>');
		}
		texts.push(I18n.translate('repair_live_files', info.CheckedFiles, info.TotalFiles));
		return texts.join(' · ');
	};

	// What the repair needs, known as soon as the check is finished
	function needsHtml(info)
	{
		if (!info.Passes)
		{
			return '';
		}
		return '<br>' + I18n.translate('repair_needs', Util.formatSizeMB(info.MemoryMB), info.Threads) + ', ' +
			(info.Passes === 1 ? I18n.translate('repair_one_pass') : I18n.translate('repair_passes', info.Passes)) +
			(info.Passes > info.BestPasses ? '. <span class="repair-wait">' + I18n.translate(info.BestPasses === 1 ? 'repair_tip_one' :
				'repair_tip', info.BestMemoryMB, info.BestPasses) + '</span>' : '');
	}

	// What NZBGet uses during the repair. "last" is the answer of the API method before this one.
	this.usage = function(group, info, last)
	{
		if (group.Status !== 'REPAIRING' || !info || !info.Passes)
		{
			return '';
		}
		var texts = [];
		var clock = last ? info.ClockMs - last.ClockMs : 0;
		if (clock > 0 && info.CpuTimeMs >= last.CpuTimeMs)
		{
			var cores = (info.CpuTimeMs - last.CpuTimeMs) / clock;
			texts.push(I18n.translate('repair_cpu', Math.round(cores * 100 / info.CpuCores), cores.toFixed(1), info.CpuCores));
		}
		if (info.ProcessMemoryMB > 0)
		{
			texts.push(I18n.translate('repair_memory', Util.formatSizeMB(info.ProcessMemoryMB)));
		}
		if (info.Passes > 1)
		{
			var pass = Math.min(Math.floor(group.PostStageProgress / 1000 * info.Passes) + 1, info.Passes);
			texts.push(I18n.translate('repair_pass', pass, info.Passes));
		}
		return texts.join(' · ');
	};

	function sizeText(info, blocks)
	{
		return Util.formatSizeMB(blocks * Util.joinInt64(info.BlockSizeHi, info.BlockSizeLo) / 1024 / 1024);
	}

	// The blocks of a damaged file for the drawing functions in fileparts.js. Repaired ones have a color of their own. The
	// places can be unknown while the check is running.
	this.blocksOf = function(file, repaired)
	{
		return FileParts.parse(file.States ? (repaired ? file.States.replace(/m/g, 'p') : file.States) : file.Blocks + 'u', 'blocks');
	};
}(jQuery));
