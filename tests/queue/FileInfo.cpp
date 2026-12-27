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

#include "ArticleWriteSink.h"
#include "DownloadInfo.h"

namespace
{

struct TestSegment : SegmentData
{
	char data = 'x';
	char* GetData() override { return &data; }
};

// Adds the parts with these numbers, all waiting.
void AddParts(FileInfo& file, std::initializer_list<int> numbers)
{
	for (const int number : numbers)
	{
		auto article = std::make_unique<ArticleInfo>();
		article->SetPartNumber(number);
		file.GetArticles()->push_back(std::move(article));
	}
}

void SetStatus(FileInfo& file, size_t index, ArticleInfo::EStatus status)
{
	file.GetArticles()->at(index)->SetStatus(status);
}

} // namespace

BOOST_AUTO_TEST_SUITE(QueueTest)

BOOST_AUTO_TEST_CASE(FileInfo_PartStatesOfEachStatus)
{
	FileInfo file;
	AddParts(file, {1, 2, 3, 4, 5, 6});
	file.SetTotalArticles(6);
	BOOST_CHECK_EQUAL(file.GetPartStates(), "6w");

	SetStatus(file, 0, ArticleInfo::aiFinished);
	SetStatus(file, 1, ArticleInfo::aiFinished);
	SetStatus(file, 2, ArticleInfo::aiFinished);
	SetStatus(file, 3, ArticleInfo::aiFailed);
	SetStatus(file, 4, ArticleInfo::aiRunning);
	// Without data it still waits for a connection.
	auto lane = std::make_shared<std::atomic<size_t>>(UNBOUND_LANE);
	file.GetArticles()->at(4)->SetDiskLane(lane);
	BOOST_CHECK_EQUAL(file.GetPartStates(), "3d1f2w");
	*lane = 0;
	BOOST_CHECK_EQUAL(file.GetPartStates(), "3d1f1r1w");

	// The downloaded data waits in the cache until it is written.
	ArticleInfo* article = file.GetArticles()->at(1).get();
	article->AttachSegment(std::make_unique<TestSegment>(), 0, 1);
	BOOST_CHECK_EQUAL(file.GetPartStates(), "1d1m1d1f1r1w");
	article->DiscardSegment();
	BOOST_CHECK_EQUAL(file.GetPartStates(), "3d1f1r1w");
}

BOOST_AUTO_TEST_CASE(FileInfo_PartStatesShowThePartsMissingInTheNzbFile)
{
	FileInfo file;
	AddParts(file, {2, 3, 6});
	file.SetTotalArticles(7); // 1, 4, 5 and 7 are missing
	file.SetMissedArticles(4);
	BOOST_CHECK_EQUAL(file.GetPartStates(), "1n2w2n1w1n");
}

// Repeated or absurd numbers do not make more parts than the file has.
BOOST_AUTO_TEST_CASE(FileInfo_PartStatesWithDamagedNumbers)
{
	FileInfo file;
	AddParts(file, {1, 1, 1000000000, 2});
	file.SetTotalArticles(5);
	file.SetMissedArticles(1);
	BOOST_CHECK_EQUAL(file.GetPartStates(), "2w1n2w");
}

// After a restart the articles are loaded when the file continues; until then only the numbers are known.
BOOST_AUTO_TEST_CASE(FileInfo_PartStatesWithoutLoadedArticles)
{
	FileInfo file;
	file.SetTotalArticles(10);
	file.SetMissedArticles(1);
	BOOST_CHECK_EQUAL(file.GetPartStates(), "9w1n");

	file.SetSuccessArticles(4);
	file.SetFailedArticles(2);
	BOOST_CHECK_EQUAL(file.GetPartStates(), "4d2f3w1n");
}

BOOST_AUTO_TEST_CASE(FileInfo_ValidFilenameIsNotTooLong)
{
	const auto valid = [](const std::string& name)
	{
		FileInfo file;
		file.SetFilename(name);
		file.MakeValidFilename();
		return std::string(file.GetFilename());
	};
	const std::string longest = std::string(236, 'a') + ".mkv";
	BOOST_CHECK_EQUAL(valid(longest), longest);
	BOOST_CHECK_EQUAL(valid("What?.mkv"), "What_.mkv");

	const std::string one = valid(std::string(300, 'a') + "1.mkv");
	const std::string two = valid(std::string(300, 'a') + "2.mkv");
	BOOST_CHECK(one != two);
	for (const std::string& name : {one, two})
	{
		BOOST_CHECK(name.size() <= 240);
		BOOST_CHECK(name.ends_with(".mkv"));
	}

	// Windows counts characters, the others bytes.
	std::string umlauts;
	for (int i = 0; i < 150; i++)
	{
		umlauts += "\xc3\xa4";
	}
#ifdef WIN32
	BOOST_CHECK_EQUAL(valid(umlauts + ".mkv"), umlauts + ".mkv");
#else
	BOOST_CHECK(valid(umlauts + ".mkv").size() <= 240);
#endif
}

BOOST_AUTO_TEST_SUITE_END()
