/*
 *  This file is part of nzbget. See <https://nzbget.com>.
 *
 *  Copyright (C) 2026 Alex <6953309+isarrider@users.noreply.github.com>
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
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef LIVEPARCHECK_H
#define LIVEPARCHECK_H

#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "DownloadInfo.h"
#include "RepairInfo.h"

/// What a small par2-file says about the files of a download.
struct ParSet
{
	struct File
	{
		std::string name;
		std::string hash16k; // of the first 16 KB, finds a file with another name
		int64 size = 0;
		std::vector<uint32> blockCrcs;
	};

	std::string id;
	std::string parFilename;
	int64 blockSize = 0;
	std::vector<File> files;
};

/// The comparison of one download, only in memory. After a restart it is made again from the files on the disk.
struct LiveParState
{
	struct File
	{
		const ParSet* set = nullptr;
		const ParSet::File* parFile = nullptr;
		std::vector<bool> missing; // one entry for each block
		int64 partSize = 0; // of the articles, 0 as long as none is finished
		bool finished = false;
		bool different = false; // all articles were good, but the file is not the one the par2-file describes
	};

	std::vector<std::unique_ptr<const ParSet>> sets;
	std::map<int, File> files; // by the ID of the file in the queue
	std::set<int> resumed;	   // repair files that would be paused otherwise
	bool loading = false;	   // a par2-file is being read
};

/// Compares a download with its par2-file while it is still loading. For this the small par2-file is loaded first. Nothing
/// is read again from the disk: the articles have checksums, and the par2-file has the checksums of the blocks.
///
/// If blocks are missing, as many repair files as needed are loaded together with the rest, so that nobody has to wait for
/// them after the par-check. The par-check itself stays as it is and has the last word.
///
/// All methods need the guard of the download queue.
class LiveParCheck
{
public:
	/// "pauseChanged" is called after files were resumed.
	explicit LiveParCheck(std::function<void(DownloadQueue*)> pauseChanged) : m_pauseChanged(std::move(pauseChanged)) {}

	void NzbAdded(DownloadQueue* downloadQueue, NzbInfo* nzbInfo);
	void QueueLoaded(DownloadQueue* downloadQueue);
	/// After direct rename, which also pauses all repair files.
	void FilesRenamed(DownloadQueue* downloadQueue, NzbInfo* nzbInfo);
	/// The article is finished, or it has failed because it is on no server.
	void ArticleSettled(DownloadQueue* downloadQueue, FileInfo* fileInfo, ArticleInfo* articleInfo);
	/// Call after the file was added to the completed files, but as long as it has its articles.
	void FileCompleted(DownloadQueue* downloadQueue, FileInfo* fileInfo);
	/// Resumes repair files, if the ones that are loaded or not paused are not enough. If all of them together are not
	/// enough, those that have not been started yet are paused again.
	void RequestRepairFiles(DownloadQueue* downloadQueue, NzbInfo* nzbInfo);

	/// The result so far, nullptr if nothing is known.
	static std::shared_ptr<const RepairInfo> MakeInfo(NzbInfo* nzbInfo);

private:
	void LoadFinishedParFiles(NzbInfo* nzbInfo);
	void StartLoader(NzbInfo* nzbInfo, CompletedFile& parFile);
	void AddSet(DownloadQueue* downloadQueue, NzbInfo* nzbInfo, std::unique_ptr<const ParSet> set);

	std::function<void(DownloadQueue*)> m_pauseChanged;

	friend class ParSetLoader;
};

#endif
