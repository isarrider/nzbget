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

#include "daemon/network/nntp/ConnectionLog.h"

using namespace network::nntp;

BOOST_AUTO_TEST_SUITE(NetworkTest)

BOOST_AUTO_TEST_CASE(ConnectionLogKeepsTheStatesOfAnArticle)
{
	const auto log = std::make_shared<ConnectionLog>();
	const ConnectionLog::Place place = log->Take(1);
	place.Get()->Set(ConnectionState::Waiting, 7, 3, 1000);
	place.Get()->Set(ConnectionState::Loading, 7, 3, 1000);
	place.Get()->Set(ConnectionState::Loading, 7, 3, 1000); // the same again is not a new event
	place.Get()->AddBytes(400);
	place.Get()->AddBytes(100);

	int last = 0;
	const std::vector<ConnectionInfo> infos = log->Snapshot(0, last);
	BOOST_REQUIRE_EQUAL(infos.size(), 1u);
	BOOST_CHECK_EQUAL(last, 2);
	BOOST_CHECK_EQUAL(infos[0].serverId, 1);
	BOOST_CHECK_EQUAL(infos[0].number, 1);
	BOOST_CHECK_EQUAL(infos[0].size, 1000);
	BOOST_CHECK_EQUAL(infos[0].loaded, 500);
	BOOST_CHECK_EQUAL(infos[0].received, 500);
	BOOST_REQUIRE_EQUAL(infos[0].events.size(), 2u);
	BOOST_CHECK(infos[0].events[0].state == ConnectionState::Waiting);
	BOOST_CHECK(infos[0].current.state == ConnectionState::Loading);
	BOOST_CHECK_EQUAL(infos[0].current.fileId, 7);
	BOOST_CHECK_EQUAL(infos[0].current.part, 3);
}

BOOST_AUTO_TEST_CASE(ConnectionLogGivesOnlyNewEvents)
{
	const auto log = std::make_shared<ConnectionLog>();
	const ConnectionLog::Place place = log->Take(1);
	place.Get()->Set(ConnectionState::Waiting, 7, 1);
	int last = 0;
	log->Snapshot(0, last);

	place.Get()->Set(ConnectionState::Missing, 7, 1);
	const std::vector<ConnectionInfo> infos = log->Snapshot(last, last);
	BOOST_REQUIRE_EQUAL(infos[0].events.size(), 1u);
	BOOST_CHECK(infos[0].events[0].state == ConnectionState::Missing);

	BOOST_CHECK(log->Snapshot(last, last)[0].events.empty());
	BOOST_CHECK(log->Snapshot(last, last)[0].current.state == ConnectionState::Missing);
}

BOOST_AUTO_TEST_CASE(ConnectionLogStartsEachArticleWithZeroBytes)
{
	const auto log = std::make_shared<ConnectionLog>();
	const ConnectionLog::Place place = log->Take(1);
	place.Get()->Set(ConnectionState::Loading, 7, 1, 100);
	place.Get()->AddBytes(100);
	place.Get()->Set(ConnectionState::Waiting, 7, 2, 200);

	int last = 0;
	const ConnectionInfo info = log->Snapshot(0, last)[0];
	BOOST_CHECK_EQUAL(info.loaded, 0);
	BOOST_CHECK_EQUAL(info.size, 200);
	BOOST_CHECK_EQUAL(info.received, 100);
}

BOOST_AUTO_TEST_CASE(ConnectionLogUsesAFreePlaceAgain)
{
	const auto log = std::make_shared<ConnectionLog>();
	ConnectionLog::Place first = log->Take(1);
	const ConnectionLog::Place second = log->Take(1);
	const ConnectionLog::Place other = log->Take(2);
	first.Get()->Set(ConnectionState::Idle);
	first = ConnectionLog::Place{};

	int last = 0;
	std::vector<ConnectionInfo> infos = log->Snapshot(0, last);
	BOOST_REQUIRE_EQUAL(infos.size(), 3u);
	BOOST_CHECK(infos[0].current.state == ConnectionState::Closed);
	BOOST_CHECK_EQUAL(infos[1].number, 2);
	BOOST_CHECK_EQUAL(infos[2].serverId, 2);
	BOOST_CHECK_EQUAL(infos[2].number, 1);

	const ConnectionLog::Place again = log->Take(1);
	again.Get()->Set(ConnectionState::Connecting);
	infos = log->Snapshot(0, last);
	BOOST_CHECK_EQUAL(infos.size(), 3u);
	BOOST_CHECK(infos[0].current.state == ConnectionState::Connecting);
	BOOST_CHECK_EQUAL(infos[0].events.size(), 3u); // the time line goes on
}

BOOST_AUTO_TEST_CASE(ConnectionLogCountsConnectionsInUse)
{
	const auto log = std::make_shared<ConnectionLog>();
	BOOST_CHECK_EQUAL(log->CountInUse(), 0);
	const ConnectionLog::Place connecting = log->Take(1);
	connecting.Get()->Set(ConnectionState::Connecting);
	const ConnectionLog::Place loading = log->Take(1);
	loading.Get()->Set(ConnectionState::Loading, 7, 1);
	const ConnectionLog::Place idle = log->Take(1);
	idle.Get()->Set(ConnectionState::Idle);
	const ConnectionLog::Place other = log->Take(2);
	other.Get()->Set(ConnectionState::Waiting, 7, 2);
	BOOST_CHECK_EQUAL(log->CountInUse(), 3);
	other.Get()->Set(ConnectionState::Closed);
	BOOST_CHECK_EQUAL(log->CountInUse(), 2);
}

// The last 5 minutes are complete, before that each second has one state, and after 30 minutes everything is forgotten.
BOOST_AUTO_TEST_CASE(ConnectionLogThinsOutOldEvents)
{
	using namespace std::chrono_literals;
	const auto log = std::make_shared<ConnectionLog>();
	const ConnectionLog::Place place = log->Take(1);
	const auto now = std::chrono::steady_clock::now();
	// Five parts each second: 50 ms waiting, 150 ms loading. One of them is missing.
	int part = 0;
	for (auto time = now - 40min; time < now; time += 200ms)
	{
		place.Get()->Set(time, ConnectionState::Waiting, 7, ++part, 1000);
		const bool missing = time == now - 20min;
		place.Get()->Set(time + 50ms, missing ? ConnectionState::Missing : ConnectionState::Loading, 7, part, 1000);
	}

	int last = 0;
	const std::vector<ConnectionEvent> events = log->Snapshot(0, last)[0].events;
	BOOST_CHECK_EQUAL(events.back().part, part);
	BOOST_CHECK(now - events.front().time >= 30min - 2s);
	BOOST_CHECK(now - events.front().time <= 30min + 2s);
	int complete = 0;
	int old = 0;
	int missing = 0;
	for (size_t i = 0; i < events.size(); ++i)
	{
		BOOST_REQUIRE(i == 0 || (events[i].time >= events[i - 1].time && events[i].sequence > events[i - 1].sequence));
		if (now - events[i].time <= 5min)
		{
			++complete;
			continue;
		}
		++old;
		missing += events[i].state == ConnectionState::Missing ? 1 : 0;
	}
	BOOST_CHECK_EQUAL(missing, 1);
	BOOST_CHECK(complete >= 5 * 60 * 10 && complete <= 5 * 60 * 10 + 2);
	BOOST_CHECK(old >= 25 * 60 - 5 && old <= 25 * 60 + 5);
	// The longer state wins. Only next to the missing part a waiting time can be alone.
	BOOST_CHECK(std::ranges::count_if(events, [&](const ConnectionEvent& event)
		{ return now - event.time > 5min + 1s && event.state == ConnectionState::Waiting; }) <= 1);

	// A shorter time line: only what is in it, and the state that lasted into it
	const std::vector<ConnectionEvent> minute = log->Snapshot(0, last, 60s)[0].events;
	BOOST_CHECK(minute.size() >= 590 && minute.size() <= 601);
	BOOST_CHECK_EQUAL(log->Snapshot(last - 3, last, 60s)[0].events.size(), 3u);
}

BOOST_AUTO_TEST_CASE(ConnectionLogKeepsLongStates)
{
	using namespace std::chrono_literals;
	const auto log = std::make_shared<ConnectionLog>();
	const ConnectionLog::Place place = log->Take(1);
	const auto now = std::chrono::steady_clock::now();
	place.Get()->Set(now - 50min, ConnectionState::Loading, 7, 1, 1000);
	place.Get()->Set(now - 45min, ConnectionState::Idle, 0, 0, 0);
	place.Get()->Set(now - 10min, ConnectionState::Loading, 7, 2, 1000);
	place.Get()->Set(now - 1min, ConnectionState::Idle, 0, 0, 0);
	int last = 0;
	BOOST_CHECK_EQUAL(log->Snapshot(0, last)[0].events.size(), 3u); // the first idle time lasted into the half hour
	BOOST_CHECK_EQUAL(log->Snapshot(0, last, 5min)[0].events.size(), 2u);
	BOOST_CHECK_EQUAL(log->Snapshot(0, last, 30s)[0].events.size(), 1u);
}

// A connection can still be closing when the component that opened it is gone.
BOOST_AUTO_TEST_CASE(ConnectionLogLivesAsLongAsAConnection)
{
	auto log = std::make_shared<ConnectionLog>();
	const std::weak_ptr<ConnectionLog> watch = log;
	{
		const ConnectionLog::Place place = log->Take(1);
		log.reset();
		BOOST_CHECK(!watch.expired());
		place.Get()->Set(ConnectionState::Idle);
	}
	BOOST_CHECK(watch.expired());
}

BOOST_AUTO_TEST_SUITE_END()
