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

#include <boost/test/unit_test.hpp>
#include "LiveParCheck.h"
#include "Options.h"

BOOST_AUTO_TEST_SUITE(QueueTest)

namespace
{

// A download with one file of 100 blocks and some repair files.
struct Fixture
{
	Options options;
	Options* previousOptions = g_Options;
	NzbInfo nzbInfo;
	int pauseChanges = 0;
	LiveParCheck check{[this](DownloadQueue*) { ++pauseChanges; }};
	LiveParState::File* file = nullptr;

	explicit Fixture(std::initializer_list<int> repairBlocks) : options(Arguments(), nullptr)
	{
		g_Options = &options;
		nzbInfo.SetName("test");
		AddFile("movie.rar", false);
		int first = 0;
		for (int blocks : repairBlocks)
		{
			AddFile("movie.vol" + std::to_string(first) + "+" + std::to_string(blocks) + ".par2", true);
			first += blocks;
		}
		auto set = std::make_unique<ParSet>();
		set->id = "1";
		set->parFilename = "movie.par2";
		set->blockSize = 1000;
		set->files.push_back({ "movie.rar", "", 100 * 1000, std::vector<uint32>(100) });
		auto state = std::make_shared<LiveParState>();
		file = &state->files[1];
		file->set = set.get();
		file->parFile = &set->files.front();
		file->missing.resize(100, false);
		state->sets.push_back(std::move(set));
		nzbInfo.SetLiveParState(std::move(state));
	}

	~Fixture() { g_Options = previousOptions; }

	static Options::CmdOptList* Arguments()
	{
		static Options::CmdOptList list{ "ParRepair=yes" };
		return &list;
	}

	void AddFile(const std::string& name, bool paused)
	{
		auto fileInfo = std::make_unique<FileInfo>();
		fileInfo->SetNzbInfo(&nzbInfo);
		fileInfo->SetFilename(name.c_str());
		fileInfo->SetFilenameConfirmed(true);
		fileInfo->SetParFile(paused);
		fileInfo->SetPaused(paused);
		nzbInfo.GetFileList()->push_back(std::move(fileInfo));
	}

	void SetMissing(int count)
	{
		std::fill(file->missing.begin(), file->missing.begin() + count, true);
		check.RequestRepairFiles(nullptr, &nzbInfo);
	}

	// The names of the repair files that are loaded, without "movie.vol" and ".par2"
	std::string Resumed()
	{
		std::string result;
		for (FileInfo* fileInfo : nzbInfo.GetFileList())
		{
			const std::string name = fileInfo->GetFilename();
			if (!fileInfo->GetPaused() && name != "movie.rar")
			{
				result += (result.empty() ? "" : " ") + name.substr(9, name.size() - 14);
			}
		}
		return result;
	}
};

} // namespace

BOOST_AUTO_TEST_CASE(LiveParCheckLoadsNothingWithoutDamage)
{
	Fixture test{ 1, 2, 4 };
	test.SetMissing(0);
	BOOST_CHECK_EQUAL(test.Resumed(), "");
	BOOST_CHECK_EQUAL(test.pauseChanges, 0);
}

BOOST_AUTO_TEST_CASE(LiveParCheckLoadsTheSmallestFileThatIsEnough)
{
	Fixture test{ 1, 2, 4, 8 };
	test.SetMissing(3);
	BOOST_CHECK_EQUAL(test.Resumed(), "3+4");
	test.SetMissing(4); // still enough
	BOOST_CHECK_EQUAL(test.Resumed(), "3+4");
	test.SetMissing(5); // one more
	BOOST_CHECK_EQUAL(test.Resumed(), "0+1 3+4");
	BOOST_CHECK_EQUAL(test.pauseChanges, 2);
}

BOOST_AUTO_TEST_CASE(LiveParCheckCombinesFiles)
{
	Fixture test{ 1, 2, 4, 8 };
	test.SetMissing(11);
	BOOST_CHECK_EQUAL(test.Resumed(), "3+4 7+8");
	test.SetMissing(15); // all of them, exactly enough
	BOOST_CHECK_EQUAL(test.Resumed(), "0+1 1+2 3+4 7+8");
}

BOOST_AUTO_TEST_CASE(LiveParCheckCountsLoadedRepairFiles)
{
	Fixture test{ 4, 8 };
	test.nzbInfo.GetCompletedFiles()->emplace_back(9, "movie.vol12+2.par2", "", CompletedFile::cfSuccess, 0, true, "", "");
	test.SetMissing(2);
	BOOST_CHECK_EQUAL(test.Resumed(), "");
	test.SetMissing(3);
	BOOST_CHECK_EQUAL(test.Resumed(), "0+4");
}

BOOST_AUTO_TEST_CASE(LiveParCheckPausesAgainWhenItIsHopeless)
{
	Fixture test{ 1, 2, 4 };
	test.SetMissing(6);
	BOOST_CHECK_EQUAL(test.Resumed(), "1+2 3+4");
	test.SetMissing(8);
	BOOST_CHECK_EQUAL(test.Resumed(), "");
}

BOOST_AUTO_TEST_CASE(LiveParCheckLeavesPausedDownloadsAlone)
{
	Fixture test{ 1, 2, 4 };
	test.nzbInfo.GetFileList()->front()->SetPaused(true);
	test.SetMissing(3);
	BOOST_CHECK_EQUAL(test.Resumed(), "");
}

BOOST_AUTO_TEST_CASE(LiveParCheckInfo)
{
	Fixture test{ 1, 2 };
	test.file->missing[10] = test.file->missing[11] = test.file->missing[99] = true;
	const std::shared_ptr<const RepairInfo> info = LiveParCheck::MakeInfo(&test.nzbInfo);
	BOOST_REQUIRE(info);
	BOOST_CHECK(info->live && !info->finished);
	BOOST_CHECK_EQUAL(info->missingBlocks, 3);
	BOOST_REQUIRE_EQUAL(info->damagedFiles.size(), 1);
	BOOST_CHECK_EQUAL(info->damagedFiles[0].states, "10g2m87g1m");
}

BOOST_AUTO_TEST_SUITE_END()
