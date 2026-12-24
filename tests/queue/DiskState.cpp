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

#include "nzbget.h"

#include <boost/test/unit_test.hpp>

#include <filesystem>
#include <fstream>
#include <sstream>

#include "DiskState.h"
#include "FileSystem.h"
#include "Options.h"
#include "ServerPool.h"
#include "StatMeter.h"
#include "WorkState.h"
#include "tests/network/TestSupport.h"

namespace
{

namespace stdfs = std::filesystem;

// Statistics of two servers in an own queue directory
struct StatsFixture
{
	StatsFixture() : dir("nzbget-diskstate-test-")
	{
		const std::string path = dir.Path().string();
		const std::string queueOption = "QueueDir=" + path;
		cmdOpts.push_back(queueOption.c_str());
		options = std::make_unique<Options>(&cmdOpts, nullptr);
		g_Options = options.get();

		AddServer(1, "First", "first.example.com");
		AddServer(2, "Second", "second.example.com");
	}

	~StatsFixture()
	{
		g_Options = prevOptions;
	}

	void AddServer(int id, const char* name, const char* host)
	{
		pool.AddServer(std::make_unique<NewsServer>(id, true, name, host, 563, 0, 0, "user", "pass", false, true,
			nullptr, 4, 0, 0, 0, false, Options::cvStrict, 0));
	}

	// index 0 is the sum of all servers
	static ServerVolumes Volumes(int64 total)
	{
		ServerVolumes volumes(3);
		for (size_t i = 0; i < volumes.size(); i++)
		{
			volumes[i].SetTotalBytes(total + static_cast<int64>(i));
			volumes[i].BytesPerDays()->assign(10, total);
			volumes[i].SetArticlesPerDays(ServerVolume::ArticlesArray(10));
		}
		return volumes;
	}

	bool Save(int64 total)
	{
		ServerVolumes volumes = Volumes(total);
		return diskState.SaveStats(pool.GetServers(), &volumes);
	}

	// total of all servers, -1 if loading has failed
	int64 Load()
	{
		for (NewsServer* server : pool.GetServers())
		{
			server->SetStateId(0);
		}
		ServerVolumes volumes(3);
		bool perfectMatch = false;
		return diskState.LoadStats(pool.GetServers(), &volumes, &perfectMatch) ? volumes[0].GetTotalBytes() : -1;
	}

	// as after a restart of the program: the time of the last check for a backup is forgotten
	void NewStart()
	{
		diskState = DiskState();
	}

	static void SetAge(const stdfs::path& path, std::chrono::hours age)
	{
		stdfs::last_write_time(path, stdfs::file_time_type::clock::now() - age);
	}

	std::vector<stdfs::path> Unreadable() const
	{
		std::vector<stdfs::path> files;
		for (const auto& entry : stdfs::directory_iterator(dir.Path()))
		{
			if (entry.path().filename().string().find(".unreadable-") != std::string::npos)
			{
				files.push_back(entry.path());
			}
		}
		return files;
	}

	void DeleteUnreadable() const
	{
		for (const stdfs::path& path : Unreadable())
		{
			stdfs::remove(path);
		}
	}

	stdfs::path File(const char* name) const { return dir.Path() / name; }

	static std::string Content(const stdfs::path& path)
	{
		std::ifstream file(path, std::ios::binary);
		std::stringstream content;
		content << file.rdbuf();
		return content.str();
	}

	static void Write(const stdfs::path& path, const std::string& content)
	{
		std::ofstream(path, std::ios::binary) << content;
	}

	network::TempDir dir;
	Options::CmdOptList cmdOpts;
	Options* prevOptions = g_Options;
	std::unique_ptr<Options> options;
	ServerPool pool;
	DiskState diskState;
};

} // namespace

BOOST_AUTO_TEST_SUITE(QueueTest)
BOOST_FIXTURE_TEST_SUITE(DiskStateSuite, StatsFixture)

BOOST_AUTO_TEST_CASE(StatsAreSavedAndLoaded)
{
	BOOST_REQUIRE(Save(5000));
	BOOST_CHECK_EQUAL(Load(), 5000);
	BOOST_REQUIRE(Save(6000)); // replaces the existing file
	BOOST_CHECK_EQUAL(Load(), 6000);
	BOOST_CHECK(!stdfs::exists(File("stats.new")));
}

#ifdef __linux__
// Each write to /dev/full fails like on a full disk, for small files only when the buffer is flushed.
BOOST_AUTO_TEST_CASE(FullDiskKeepsTheOldFile)
{
	BOOST_REQUIRE(Save(5000));
	const std::string before = Content(File("stats"));

	stdfs::create_symlink("/dev/full", File("stats.new"));
	BOOST_CHECK(!Save(6000));
	BOOST_CHECK(Content(File("stats")) == before);
	BOOST_CHECK(!stdfs::exists(stdfs::symlink_status(File("stats.new")))); // the incomplete file is deleted
	BOOST_CHECK_EQUAL(Load(), 5000);

	BOOST_CHECK(Save(7000)); // there is space again
	BOOST_CHECK_EQUAL(Load(), 7000);
}
#endif

BOOST_AUTO_TEST_CASE(BackupIsWrittenOncePerDay)
{
	BOOST_REQUIRE(Save(5000));
	BOOST_REQUIRE(stdfs::exists(File("stats.bak"))); // the first save makes the first backup
	const std::string first = Content(File("stats.bak"));

	// after a new start with a recent backup
	NewStart();
	BOOST_REQUIRE(Save(6000));
	BOOST_CHECK(Content(File("stats.bak")) == first);

	SetAge(File("stats.bak"), std::chrono::hours(25));
	NewStart();
	BOOST_REQUIRE(Save(7000));
	BOOST_CHECK(Content(File("stats.bak")) == Content(File("stats")));

	// the clock was set back, so the backup is from the future
	SetAge(File("stats.bak"), -std::chrono::hours(48));
	NewStart();
	BOOST_REQUIRE(Save(8000));
	BOOST_CHECK(Content(File("stats.bak")) == Content(File("stats")));
}

BOOST_AUTO_TEST_CASE(UnreadableFileIsKeptAndTheBackupUsed)
{
	BOOST_REQUIRE(Save(5000));
	NewStart();
	BOOST_REQUIRE(Save(6000)); // the backup still has 5000
	const std::string good = Content(File("stats"));

	std::string hugeNumber = good;
	hugeNumber.replace(hugeNumber.rfind("\n10\n"), 4, "\n2000000000\n"); // number of days
	std::string otherSeconds = good;
	otherSeconds.replace(otherSeconds.find("\n60\n"), 4, "\n59\n");
	std::string newerVersion = good;
	newerVersion.replace(newerVersion.find("version "), 9, "version 9");

	const std::string damaged[] = { "", "x", std::string(good.size(), '\0'), good.substr(0, 20), good.substr(0, good.size() / 2),
		good.substr(0, good.size() - 4), "something else\n" + good.substr(good.find('\n') + 1), hugeNumber, otherSeconds, newerVersion };
	for (const std::string& content : damaged)
	{
		BOOST_TEST_CONTEXT("damaged file starts with " << content.substr(0, 40) << ", size " << content.size())
		{
			NewStart();
			DeleteUnreadable();
			Write(File("stats"), content);
			BOOST_CHECK_EQUAL(Load(), 5000);
			const auto kept = Unreadable();
			BOOST_REQUIRE_EQUAL(kept.size(), 1);
			BOOST_CHECK(Content(kept[0]) == content);

			BOOST_CHECK(Save(5500)); // does not touch the kept file
			BOOST_CHECK(Content(Unreadable().at(0)) == content);
			BOOST_CHECK_EQUAL(Load(), 5500);
		}
	}
}

BOOST_AUTO_TEST_CASE(EachPossibleTruncationIsDetected)
{
	BOOST_REQUIRE(Save(5000));
	NewStart();
	BOOST_REQUIRE(Save(6000));
	const std::string good = Content(File("stats"));

	// The last line can lose its line end and still be complete, so it is left out.
	const size_t end = good.rfind('\n', good.size() - 2);
	for (size_t size = 0; size <= end; size += 7)
	{
		NewStart();
		DeleteUnreadable();
		Write(File("stats"), good.substr(0, size));
		BOOST_REQUIRE_MESSAGE(Load() == 5000, "with " << size << " of " << good.size() << " bytes");
	}
}

BOOST_AUTO_TEST_CASE(MissingFileIsRestoredFromTheBackup)
{
	BOOST_CHECK_EQUAL(Load(), 0); // the first start: no file, no backup, no error
	BOOST_REQUIRE(Save(5000));
	stdfs::remove(File("stats"));
	BOOST_CHECK_EQUAL(Load(), 5000);
}

BOOST_AUTO_TEST_CASE(BothFilesUnreadable)
{
	Write(File("stats"), "x");
	Write(File("stats.bak"), "y");
	BOOST_CHECK_EQUAL(Load(), -1);
	BOOST_CHECK_EQUAL(Unreadable().size(), 2);
	BOOST_CHECK(Save(100));
	BOOST_CHECK_EQUAL(Load(), 100);
}

BOOST_AUTO_TEST_CASE(NothingChangesWithoutServers)
{
	BOOST_REQUIRE(Save(5000));
	const std::string before = Content(File("stats"));
	ServerPool empty;
	ServerVolumes volumes(1);
	BOOST_CHECK(diskState.SaveStats(empty.GetServers(), &volumes));
	BOOST_CHECK(Content(File("stats")) == before);
}

BOOST_AUTO_TEST_CASE(NothingIsSavedBeforeLoading)
{
	BOOST_REQUIRE(Save(5000));
	const std::string before = Content(File("stats"));

	ServerPool* prevPool = g_ServerPool;
	DiskState* prevState = g_DiskState;
	g_ServerPool = &pool;
	g_DiskState = &diskState;
	g_Options->SetServerMode(true);
	StatMeter statMeter;
	statMeter.Init();

	statMeter.Save(); // for example if the program is stopped while it starts
	BOOST_CHECK(Content(File("stats")) == before);

	bool perfectMatch = false;
	BOOST_CHECK(statMeter.Load(&perfectMatch));
	BOOST_CHECK(perfectMatch);
	statMeter.AddServerStats({ 1000, {0, 1} }, 1);
	statMeter.Save();
	BOOST_CHECK_EQUAL(Load(), 6000);

	g_ServerPool = prevPool;
	g_DiskState = prevState;
}

BOOST_AUTO_TEST_CASE(MoveFileOverReplacesInOneStep)
{
	const std::string from = File("from").string();
	const std::string to = File("to").string();
	Write(from, "new");
	Write(to, "old");
	BOOST_CHECK(FileSystem::MoveFileOver(from.c_str(), to.c_str()));
	BOOST_CHECK_EQUAL(Content(to), "new");
	BOOST_CHECK(!stdfs::exists(from));

	// without a source nothing happens to the destination
	BOOST_CHECK(!FileSystem::MoveFileOver(from.c_str(), to.c_str()));
	BOOST_CHECK_EQUAL(Content(to), "new");
}

BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
