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

#include "nzbget.h"

#include "LiveParCheck.h"
#include "DiskState.h"
#include "FileSystem.h"
#include "Options.h"
#include "ParParser.h"
#include "Repair.h"
#include "Thread.h"
#include "Util.h"

#ifndef DISABLE_PARCHECK
#include <par2/libpar2.h>
#include <par2/par2repairer.h>

namespace
{

bool IsEnabled(NzbInfo* nzbInfo)
{
	return g_Options->GetParCheck() != Options::pcManual && !g_Options->GetSkipWrite() && !g_Options->GetRawArticle() &&
		!nzbInfo->GetSkipDiskWrite();
}

// The number of repair blocks in a par2-file: from its name, otherwise from its size. 0 for the small file without any.
int RepairBlocksOf(const char* filename, bool confirmed, int64 size, int64 blockSize)
{
	int blocks = 0;
	if (!ParParser::ParseParFilename(filename, confirmed, nullptr, &blocks))
	{
		return 0;
	}
	return blocks == ParParser::UNKNOWN_BLOCKS ? RepairController::EstimateParBlocks(size, blockSize) : blocks;
}

bool IsIndexFile(const char* filename, bool confirmed)
{
	int blocks = 0;
	return ParParser::ParseParFilename(filename, confirmed, nullptr, &blocks) && blocks == 0;
}

bool IsParFile(FileInfo* fileInfo)
{
	return fileInfo->GetParFile() ||
		ParParser::ParseParFilename(fileInfo->GetFilename(), fileInfo->GetFilenameConfirmed(), nullptr, nullptr);
}

// The checksum of the whole file, made of the checksums of its blocks. The last block is filled with zeros.
bool SameContent(const ParSet& set, const ParSet::File& file, uint32 crc)
{
	const int64 filled = set.blockSize * static_cast<int64>(file.blockCrcs.size()) - file.size;
	const uint32 downloaded = Par2::CRCUpdateBlock(crc ^ 0xFFFFFFFF, static_cast<size_t>(filled)) ^ 0xFFFFFFFF;
	uint32 expected = 0;
	for (size_t i = 0; i < file.blockCrcs.size(); ++i)
	{
		expected = i == 0 ? file.blockCrcs[i] :
			Crc32::Combine(expected, file.blockCrcs[i], static_cast<uint32>(set.blockSize));
	}
	return expected == downloaded;
}

// A block is there if it is completely covered by finished articles.
void MarkUncovered(LiveParState::File& file, ArticleList* articles)
{
	const int64 blockSize = file.set->blockSize;
	std::fill(file.missing.begin(), file.missing.end(), true);
	int64 start = 0;
	int64 end = -1; // of the articles that follow each other without a gap
	const auto finish = [&]
	{
		if (end <= start)
		{
			return;
		}
		const size_t first = static_cast<size_t>((start + blockSize - 1) / blockSize);
		const size_t last = end >= file.parFile->size ? file.missing.size() : static_cast<size_t>(end / blockSize);
		for (size_t i = first; i < last && i < file.missing.size(); ++i)
		{
			file.missing[i] = false;
		}
	};
	for (ArticleInfo* article : articles)
	{
		if (article->GetStatus() != ArticleInfo::aiFinished)
		{
			continue;
		}
		if (article->GetSegmentOffset() != end)
		{
			finish();
			start = article->GetSegmentOffset();
		}
		end = article->GetSegmentOffset() + article->GetSegmentSize();
	}
	finish();
}

// The blocks of an article that never came. True if they were not marked before.
bool MarkArticle(LiveParState::File& file, int partNumber)
{
	const int64 start = (partNumber - 1) * file.partSize;
	const int64 end = std::min(start + file.partSize, file.parFile->size);
	bool changed = false;
	for (int64 i = std::max<int64>(start, 0) / file.set->blockSize; i * file.set->blockSize < end; ++i)
	{
		changed |= !file.missing.at(static_cast<size_t>(i));
		file.missing[static_cast<size_t>(i)] = true;
	}
	return changed;
}

// The place of a missing article is only known from its number. All articles of a file except the last have the same size,
// so one finished article is enough. As long as there is none, nothing is marked.
bool MarkAllFailed(LiveParState::File& file, FileInfo* fileInfo)
{
	for (ArticleInfo* article : fileInfo->GetArticles())
	{
		if (article->GetStatus() == ArticleInfo::aiFinished && article->GetPartNumber() < fileInfo->GetTotalArticles())
		{
			file.partSize = article->GetSegmentSize();
			break;
		}
	}
	bool changed = false;
	for (ArticleInfo* article : fileInfo->GetArticles())
	{
		if (file.partSize > 0 && article->GetStatus() == ArticleInfo::aiFailed)
		{
			changed |= MarkArticle(file, article->GetPartNumber());
		}
	}
	return changed;
}

LiveParState::File* FindFile(LiveParState& state, int id, const char* hash16k, const char* filename)
{
	if (const auto known = state.files.find(id); known != state.files.end())
	{
		return &known->second;
	}
	const auto add = [&](const ParSet& set, const ParSet::File& parFile)
	{
		LiveParState::File& file = state.files[id];
		file.set = &set;
		file.parFile = &parFile;
		file.missing.resize(parFile.blockCrcs.size(), false);
		return &file;
	};
	// The hash first: the name can still be a random one.
	for (const bool byHash : { true, false })
	{
		for (const auto& set : state.sets)
		{
			for (const ParSet::File& parFile : set->files)
			{
				if (byHash ? !Util::EmptyStr(hash16k) && parFile.hash16k == hash16k :
					!strcasecmp(FileSystem::BaseFileName(parFile.name.c_str()), FileSystem::BaseFileName(filename)))
				{
					return add(*set, parFile);
				}
			}
		}
	}
	return nullptr;
}

void CompareFinished(LiveParState::File& file, CompletedFile::EStatus status, uint32 crc, ArticleList* articles)
{
	file.finished = true;
	if (status == CompletedFile::cfSuccess)
	{
		std::fill(file.missing.begin(), file.missing.end(), false);
		file.different = crc != 0 && !SameContent(*file.set, *file.parFile, crc); // 0: the option CrcCheck is off
	}
	else
	{
		MarkUncovered(file, articles);
	}
}

int64 MissingBlocks(const LiveParState& state, const ParSet* set)
{
	int64 missing = 0;
	for (const auto& [id, file] : state.files)
	{
		missing += !set || file.set == set ? std::count(file.missing.begin(), file.missing.end(), true) : 0;
	}
	return missing;
}

class ParSetReader : public Par2::Par2Repairer
{
public:
	ParSetReader() : Par2::Par2Repairer(m_out, m_out, Par2::nlNormal) {}

	std::unique_ptr<ParSet> Read(const std::string& path)
	{
		if (!LoadPacketsFromFile(path) || !mainpacket || mainpacket->BlockSize() == 0)
		{
			return nullptr;
		}
		auto set = std::make_unique<ParSet>();
		set->id = setid.print();
		set->parFilename = FileSystem::BaseFileName(path.c_str());
		set->blockSize = static_cast<int64>(mainpacket->BlockSize());
		for (const auto& [id, sourceFile] : sourcefilemap)
		{
			const Par2::DescriptionPacket* description = sourceFile ? sourceFile->GetDescriptionPacket() : nullptr;
			const Par2::VerificationPacket* verification = sourceFile ? sourceFile->GetVerificationPacket() : nullptr;
			if (!description || !verification)
			{
				continue;
			}
			ParSet::File file;
			file.name = description->FileName();
			file.hash16k = description->Hash16k().print();
			file.size = static_cast<int64>(description->FileSize());
			// Both numbers come from the par2-file, so they have to fit together.
			const uint64 blocks = verification->BlockCount();
			if (file.size <= 0 || blocks != (static_cast<uint64>(file.size) - 1) / static_cast<uint64>(set->blockSize) + 1)
			{
				continue;
			}
			file.blockCrcs.reserve(static_cast<size_t>(blocks));
			for (uint64 i = 0; i < blocks; ++i)
			{
				file.blockCrcs.push_back(verification->VerificationEntry(static_cast<Par2::u32>(i))->crc);
			}
			set->files.push_back(std::move(file));
		}
		return set;
	}

private:
	class NullStreamBuf : public std::streambuf {};
	NullStreamBuf m_nullbuf;
	std::ostream m_out{&m_nullbuf};
};

} // namespace

// Reads a par2-file without holding up the queue.
class ParSetLoader : public Thread
{
public:
	ParSetLoader(LiveParCheck* owner, int nzbId, std::string path) :
		m_owner(owner), m_nzbId(nzbId), m_path(std::move(path)) {}

	void Run() override
	{
		std::unique_ptr<const ParSet> set = ParSetReader().Read(m_path);

		GuardedDownloadQueue downloadQueue = DownloadQueue::Guard();
		NzbInfo* nzbInfo = downloadQueue->GetQueue()->Find(m_nzbId);
		if (!nzbInfo || !nzbInfo->GetLiveParState())
		{
			return; // deleted in the meantime
		}
		nzbInfo->GetLiveParState()->loading = false;
		if (set)
		{
			m_owner->AddSet(downloadQueue, nzbInfo, std::move(set));
		}
	}

private:
	LiveParCheck* m_owner;
	int m_nzbId;
	std::string m_path;
};

void LiveParCheck::NzbAdded(DownloadQueue* downloadQueue, NzbInfo* nzbInfo)
{
	if (!IsEnabled(nzbInfo))
	{
		return;
	}
	for (FileInfo* fileInfo : nzbInfo->GetFileList())
	{
		if (!fileInfo->GetPaused() && IsIndexFile(fileInfo->GetFilename(), fileInfo->GetFilenameConfirmed()))
		{
			fileInfo->SetExtraPriority(true);
		}
	}
}

void LiveParCheck::QueueLoaded(DownloadQueue* downloadQueue)
{
	for (NzbInfo* nzbInfo : downloadQueue->GetQueue())
	{
		if (!nzbInfo->GetFileList()->empty())
		{
			LoadFinishedParFiles(nzbInfo);
		}
	}
}

void LiveParCheck::FilesRenamed(DownloadQueue* downloadQueue, NzbInfo* nzbInfo)
{
	const LiveParState* state = nzbInfo->GetLiveParState().get();
	if (!state || (state->sets.empty() && !state->loading))
	{
		LoadFinishedParFiles(nzbInfo); // the name was changed just when the file should be read
	}
	RequestRepairFiles(downloadQueue, nzbInfo);
}

// The small files. If there is none, one of the others: each of them describes all files.
void LiveParCheck::LoadFinishedParFiles(NzbInfo* nzbInfo)
{
	if (!IsEnabled(nzbInfo))
	{
		return;
	}
	CompletedFile* other = nullptr;
	bool found = false;
	for (CompletedFile& completedFile : *nzbInfo->GetCompletedFiles())
	{
		if (completedFile.GetStatus() != CompletedFile::cfSuccess || !ParParser::ParseParFilename(completedFile.GetFilename(), true, nullptr, nullptr))
		{
			continue;
		}
		if (IsIndexFile(completedFile.GetFilename(), true))
		{
			StartLoader(nzbInfo, completedFile);
			found = true;
		}
		other = &completedFile;
	}
	if (!found && other)
	{
		StartLoader(nzbInfo, *other);
	}
}

void LiveParCheck::StartLoader(NzbInfo* nzbInfo, CompletedFile& parFile)
{
	if (!nzbInfo->GetLiveParState())
	{
		nzbInfo->SetLiveParState(std::make_shared<LiveParState>());
	}
	nzbInfo->GetLiveParState()->loading = true;

	const std::string path = std::string(nzbInfo->GetDestDir()) + PATH_SEPARATOR + parFile.GetFilename();
	ParSetLoader* loader = new ParSetLoader(this, nzbInfo->GetId(), path);
	loader->SetAutoDestroy(true);
	loader->Start();
}

// Everything that was loaded before the par2-file is compared now.
void LiveParCheck::AddSet(DownloadQueue* downloadQueue, NzbInfo* nzbInfo, std::unique_ptr<const ParSet> set)
{
	LiveParState& state = *nzbInfo->GetLiveParState();
	for (const auto& known : state.sets)
	{
		if (known->id == set->id)
		{
			return;
		}
	}
	state.sets.push_back(std::move(set));

	for (CompletedFile& completedFile : *nzbInfo->GetCompletedFiles())
	{
		LiveParState::File* file = completedFile.GetParFile() || completedFile.GetStatus() == CompletedFile::cfNone ? nullptr :
			FindFile(state, completedFile.GetId(), completedFile.GetHash16k(), completedFile.GetFilename());
		if (!file || file->finished)
		{
			continue;
		}
		FileInfo articles(completedFile.GetId());
		if (completedFile.GetStatus() == CompletedFile::cfPartial && !g_DiskState->LoadFileState(&articles, nullptr, true))
		{
			state.files.erase(completedFile.GetId());
			continue;
		}
		CompareFinished(*file, completedFile.GetStatus(), completedFile.GetCrc(), articles.GetArticles());
	}

	for (FileInfo* fileInfo : nzbInfo->GetFileList())
	{
		if (fileInfo->GetFailedArticles() > 0 && !IsParFile(fileInfo))
		{
			if (LiveParState::File* file = FindFile(state, fileInfo->GetId(), fileInfo->GetHash16k(), fileInfo->GetFilename()))
			{
				MarkAllFailed(*file, fileInfo);
			}
		}
	}

	RequestRepairFiles(downloadQueue, nzbInfo);
}

void LiveParCheck::ArticleSettled(DownloadQueue* downloadQueue, FileInfo* fileInfo, ArticleInfo* articleInfo)
{
	const bool failed = articleInfo->GetStatus() == ArticleInfo::aiFailed;
	LiveParState* state = fileInfo->GetNzbInfo()->GetLiveParState().get();
	if (!state || state->sets.empty() || fileInfo->GetFailedArticles() == 0 || IsParFile(fileInfo))
	{
		return;
	}
	LiveParState::File* file = FindFile(*state, fileInfo->GetId(), fileInfo->GetHash16k(), fileInfo->GetFilename());
	if (!file || (!failed && file->partSize > 0))
	{
		return;
	}
	if (file->partSize > 0 ? MarkArticle(*file, articleInfo->GetPartNumber()) : MarkAllFailed(*file, fileInfo))
	{
		RequestRepairFiles(downloadQueue, fileInfo->GetNzbInfo());
	}
}

void LiveParCheck::FileCompleted(DownloadQueue* downloadQueue, FileInfo* fileInfo)
{
	NzbInfo* nzbInfo = fileInfo->GetNzbInfo();
	if (!IsEnabled(nzbInfo) || nzbInfo->GetDeleting() || nzbInfo->GetParking() || nzbInfo->GetCompletedFiles()->empty())
	{
		return;
	}
	CompletedFile& completedFile = nzbInfo->GetCompletedFiles()->back();
	LiveParState* state = nzbInfo->GetLiveParState().get();
	if (IsParFile(fileInfo))
	{
		// With random names there is no small file, then the first one is as good: each of them describes all files.
		if (completedFile.GetStatus() == CompletedFile::cfSuccess &&
			(!state || (state->sets.empty() && !state->loading) || IsIndexFile(completedFile.GetFilename(), true)))
		{
			StartLoader(nzbInfo, completedFile);
		}
		return;
	}
	if (!state || state->sets.empty())
	{
		return; // compared as soon as the par2-file is there
	}
	if (LiveParState::File* file = FindFile(*state, fileInfo->GetId(), fileInfo->GetHash16k(), completedFile.GetFilename()))
	{
		CompareFinished(*file, completedFile.GetStatus(), completedFile.GetCrc(), fileInfo->GetArticles());
	}
	RequestRepairFiles(downloadQueue, nzbInfo);
}

void LiveParCheck::RequestRepairFiles(DownloadQueue* downloadQueue, NzbInfo* nzbInfo)
{
	LiveParState* state = nzbInfo->GetLiveParState().get();
	if (!state || state->sets.empty() || !g_Options->GetParRepair() || nzbInfo->GetDeleting() || nzbInfo->GetParking())
	{
		return;
	}
	// The user has paused the download: do not load anything.
	bool hasData = false;
	bool active = false;
	for (FileInfo* fileInfo : nzbInfo->GetFileList())
	{
		if (!IsParFile(fileInfo) && !fileInfo->GetDeleted())
		{
			hasData = true;
			active |= !fileInfo->GetPaused();
		}
	}
	if (hasData && !active)
	{
		return;
	}

	for (const auto& set : state->sets)
	{
		int64 needed = MissingBlocks(*state, set.get());
		if (needed == 0)
		{
			continue;
		}
		const int64 missing = needed;
		// With several sets each one has its own repair files.
		const auto belongs = [&](const char* filename, bool confirmed)
		{ return state->sets.size() == 1 || ParParser::SameParCollection(filename, set->parFilename.c_str(), confirmed); };

		for (CompletedFile& file : *nzbInfo->GetCompletedFiles())
		{
			if (file.GetStatus() == CompletedFile::cfSuccess && belongs(file.GetFilename(), true))
			{
				needed -= RepairBlocksOf(file.GetFilename(), true, 0, 0);
			}
		}
		std::vector<std::pair<int, FileInfo*>> paused;
		int64 available = 0;
		for (FileInfo* fileInfo : nzbInfo->GetFileList())
		{
			const int blocks = fileInfo->GetDeleted() || !belongs(fileInfo->GetFilename(), fileInfo->GetFilenameConfirmed()) ? 0 :
				RepairBlocksOf(fileInfo->GetFilename(), fileInfo->GetFilenameConfirmed(), fileInfo->GetSize(), set->blockSize);
			if (blocks > 0 && fileInfo->GetPaused())
			{
				paused.emplace_back(blocks, fileInfo);
				available += blocks;
			}
			else
			{
				needed -= blocks;
			}
		}
		if (needed > available)
		{
			// Hopeless. The articles fail one after the other, so some files can already be resumed.
			for (FileInfo* fileInfo : nzbInfo->GetFileList())
			{
				if (state->resumed.erase(fileInfo->GetId()) > 0 && fileInfo->GetActiveDownloads() == 0 &&
					fileInfo->GetCompletedArticles() == 0)
				{
					fileInfo->SetPaused(true);
					nzbInfo->SetChanged(true);
				}
			}
			m_pauseChanged(downloadQueue);
			continue;
		}
		if (needed <= 0)
		{
			continue;
		}

		// The smallest one that is enough alone; if there is none, the largest one and again for the rest.
		std::sort(paused.begin(), paused.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
		int64 resumed = 0;
		while (needed > 0 && !paused.empty())
		{
			auto pos = std::find_if(paused.begin(), paused.end(), [needed](const auto& entry) { return entry.first >= needed; });
			pos = pos == paused.end() ? std::prev(pos) : pos;
			pos->second->SetPaused(false);
			state->resumed.insert(pos->second->GetId());
			needed -= pos->first;
			resumed += pos->first;
			paused.erase(pos);
		}
		nzbInfo->PrintMessage(Message::mkInfo, "%lld block(s) of %s are missing so far, loading %lld more repair block(s)",
			static_cast<long long>(missing), nzbInfo->GetName(), static_cast<long long>(resumed));
		nzbInfo->SetChanged(true);
		m_pauseChanged(downloadQueue);
	}
}

std::shared_ptr<const RepairInfo> LiveParCheck::MakeInfo(NzbInfo* nzbInfo)
{
	const LiveParState* state = nzbInfo->GetLiveParState().get();
	if (!state || state->sets.empty())
	{
		return nullptr;
	}
	auto info = std::make_shared<RepairInfo>();
	info->finished = false;
	info->live = true;
	info->blockSize = state->sets.front()->blockSize;
	info->missingBlocks = static_cast<int>(MissingBlocks(*state, nullptr));
	for (const auto& set : state->sets)
	{
		info->totalFiles += static_cast<int>(set->files.size());
	}
	for (CompletedFile& file : *nzbInfo->GetCompletedFiles())
	{
		info->repairBlocks += file.GetStatus() == CompletedFile::cfSuccess ? RepairBlocksOf(file.GetFilename(), true, 0, 0) : 0;
	}
	for (const auto& [id, file] : state->files)
	{
		const int missing = static_cast<int>(std::count(file.missing.begin(), file.missing.end(), true));
		info->checkedFiles += file.finished ? 1 : 0;
		info->differentFiles += file.different ? 1 : 0;
		if (missing == 0)
		{
			info->goodFiles += file.finished && !file.different ? 1 : 0;
			continue;
		}
		RepairInfo::File& damaged = info->damagedFiles.emplace_back();
		damaged.name = FileSystem::BaseFileName(file.parFile->name.c_str());
		damaged.blocks = static_cast<int>(file.missing.size());
		damaged.missingBlocks = missing;
		damaged.states = EncodeBlockStates(damaged.blocks, [&file = file](int i) { return !file.missing[i]; });
	}
	return info;
}

#else

void LiveParCheck::NzbAdded(DownloadQueue*, NzbInfo*) {}
void LiveParCheck::QueueLoaded(DownloadQueue*) {}
void LiveParCheck::FilesRenamed(DownloadQueue*, NzbInfo*) {}
void LiveParCheck::ArticleSettled(DownloadQueue*, FileInfo*, ArticleInfo*) {}
void LiveParCheck::FileCompleted(DownloadQueue*, FileInfo*) {}
void LiveParCheck::RequestRepairFiles(DownloadQueue*, NzbInfo*) {}
std::shared_ptr<const RepairInfo> LiveParCheck::MakeInfo(NzbInfo*) { return nullptr; }

#endif
