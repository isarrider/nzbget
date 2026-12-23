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

#include "Options.h"
#include "QueuedNzbStore.h"

BOOST_AUTO_TEST_SUITE(QueueTest)

namespace
{

struct StoreFixture
{
	fs::path root = fs::temp_directory_path() / fs::make_unique_filename();
	std::string queueDir = "QueueDir=" + (root / "queue").string();
	std::unique_ptr<Options> options;
	Options* previous = g_Options;

	StoreFixture()
	{
		fs::create_directories(root / "nzb");
		Options::CmdOptList cmdOpts;
		cmdOpts.push_back(queueDir.c_str());
		options = std::make_unique<Options>(&cmdOpts, nullptr);
		g_Options = options.get();
	}

	~StoreFixture()
	{
		// The destructor of Options clears g_Options, so the shared instance is restored after it.
		options.reset();
		g_Options = previous;
		fs::error_code ec;
		fs::remove_all(root, ec);
	}

	std::string Create(const fs::path& name, const char* content)
	{
		const fs::path file = root / "nzb" / name;
		fs::create_directories(file.parent_path());
		std::ofstream(file) << content;
		return file.string();
	}

	static std::string Read(const char* filename)
	{
		std::ifstream file(filename);
		return std::string(std::istreambuf_iterator<char>(file), {});
	}
};

} // namespace

// The file leaves the incoming directory. A second one with the same name does not replace the first.
BOOST_FIXTURE_TEST_CASE(QueuedNzbStoreMovesFilesUnderUniqueNames, StoreFixture)
{
	const std::string first = Create("a.nzb", "first");
	const std::string second = Create(fs::path("Movies") / "a.nzb", "second");
	CString firstName;
	CString secondName;

	BOOST_REQUIRE(QueuedNzbStore::Move(first.c_str(), firstName));
	BOOST_REQUIRE(QueuedNzbStore::Move(second.c_str(), secondName));

	BOOST_CHECK(!fs::exists(first));
	BOOST_CHECK(!fs::exists(second));
	BOOST_CHECK_EQUAL(Read(firstName), "first");
	BOOST_CHECK_EQUAL(Read(secondName), "second");
	BOOST_CHECK(QueuedNzbStore::Contains(firstName));
	BOOST_CHECK(QueuedNzbStore::Contains(secondName));
}

// Only files in the store belong to the program, not files next to it or in the incoming directory.
BOOST_FIXTURE_TEST_CASE(QueuedNzbStoreContainsOnlyItsOwnFiles, StoreFixture)
{
	BOOST_CHECK(!QueuedNzbStore::Contains(Create("a.nzb", "").c_str()));
	BOOST_CHECK(!QueuedNzbStore::Contains((root / "queue" / "nzb-other" / "a.nzb").string().c_str()));
	BOOST_CHECK(!QueuedNzbStore::Contains(""));
}

// If the store cannot be created, the file stays where it is.
BOOST_FIXTURE_TEST_CASE(QueuedNzbStoreKeepsTheFileIfItCannotBeMoved, StoreFixture)
{
	fs::create_directories(root / "queue");
	std::ofstream(root / "queue" / "nzb") << "a file, not a directory";
	const std::string file = Create("a.nzb", "content");
	CString newName = "unchanged";

	BOOST_CHECK(!QueuedNzbStore::Move(file.c_str(), newName));
	BOOST_CHECK_EQUAL(*newName, "unchanged");
	BOOST_CHECK_EQUAL(Read(file.c_str()), "content");
}

BOOST_AUTO_TEST_SUITE_END()
