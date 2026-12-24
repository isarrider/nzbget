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
	int checkedFiles = 0;
	int totalFiles = 0;
	bool repaired = false;
	std::vector<File> damagedFiles;
};

#endif
