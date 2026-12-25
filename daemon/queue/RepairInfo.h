/*
 *  This file is part of nzbget. See <https://nzbget.com>.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef REPAIRINFO_H
#define REPAIRINFO_H

#include <cstdint>
#include <string>
#include <vector>

/// What a repair needs. The same calculation as in Par2Repairer::AllocateBuffers of par2cmdline-turbo: the repair keeps all
/// missing blocks in memory and some buffers for reading. If that is more than the option ParBuffer allows, it works on
/// a part of each block only and reads all files again for the next part.
struct RepairPlan
{
	int64_t memory = 0;			  // in bytes
	int64_t memoryForBestPlan = 0; // with as few passes as possible
	int passes = 0;				  // how often all files are read, 0 if there is nothing to repair
	int bestPasses = 0;

	static constexpr RepairPlan Calc(int64_t blockSize, int64_t missingBlocks, int64_t sourceBlocks, int64_t limit)
	{
		constexpr int64_t TRANSFER_BUFFERS = 2;					  // NUM_TRANSFER_BUFFERS
		constexpr int64_t STAGING_BUFFERS = int64_t{12} * 2;	  // NUM_PARPAR_BUFFERS * 2
		constexpr int64_t MAX_CHUNK = int64_t{32} * 1024 * 1024; // MAX_CHUNK_SIZE

		RepairPlan plan;
		if (blockSize <= 0 || missingBlocks <= 0)
		{
			return plan;
		}
		const int64_t buffers = missingBlocks + TRANSFER_BUFFERS + (sourceBlocks + 1 < STAGING_BUFFERS ? sourceBlocks + 1 : STAGING_BUFFERS);
		const int64_t bestChunk = blockSize < MAX_CHUNK ? blockSize : MAX_CHUNK;
		int64_t chunk = blockSize * buffers > limit ? (limit / buffers) & ~int64_t{3} : blockSize;
		chunk = chunk < bestChunk ? chunk : bestChunk;
		if (chunk <= 0)
		{
			return plan;
		}
		plan.memory = chunk * buffers;
		plan.memoryForBestPlan = bestChunk * buffers;
		plan.passes = static_cast<int>((blockSize + chunk - 1) / chunk);
		plan.bestPasses = static_cast<int>((blockSize + bestChunk - 1) / bestChunk);
		return plan;
	}
};

/// The blocks of a file in their order, see RepairInfo::File::states.
template <typename IsGood> std::string EncodeBlockStates(int count, IsGood isGood)
{
	std::string states;
	int runLength = 0;
	bool runGood = true;
	for (int i = 0; i < count; ++i)
	{
		const bool good = isGood(i);
		if (good != runGood && runLength > 0)
		{
			states += std::to_string(runLength) + (runGood ? 'g' : 'm');
			runLength = 0;
		}
		runGood = good;
		++runLength;
	}
	if (runLength > 0)
	{
		states += std::to_string(runLength) + (runGood ? 'g' : 'm');
	}
	return states;
}

/// What the par-check has found, for the web-interface. Written once and then only read, so it is shared between the
/// threads without a lock.
struct RepairInfo
{
	struct File
	{
		std::string name;
		int blocks = 0;
		int missingBlocks = 0;
		/// The blocks in their order, run-length encoded: "120g3m40g" are 120 good, 3 missing and 40 good blocks. Empty
		/// if only their number is known: that is possible while the check is running.
		std::string states;
	};

	int64_t blockSize = 0;
	int missingBlocks = 0;
	int repairBlocks = 0; // loaded from the par2-files
	int goodFiles = 0;
	/// False while the check is running: then the numbers are about the files checked so far.
	bool finished = true;
	/// The download is still loading, see LiveParCheck.
	bool live = false;
	/// Files that were loaded without a problem, but the par2-file describes another content. Only with "live".
	int differentFiles = 0;
	int checkedFiles = 0;
	int totalFiles = 0;
	bool repaired = false;
	RepairPlan plan;
	int threads = 0;
	std::vector<File> damagedFiles;
};

#endif
