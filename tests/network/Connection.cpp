/*
 *  This file is part of nzbget. See <https://nzbget.com>.
 *
 *  Copyright (C) 2026 Denis <denis@nzbget.com>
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

#include <chrono>

#ifndef WIN32
#include <fcntl.h>
#include <sys/resource.h>
#include <unistd.h>
#endif

#include "Connection.h"

BOOST_AUTO_TEST_SUITE(NetworkTest)

namespace
{
// A port that is free at the moment
int FreePort()
{
	boost::asio::io_context context;
	return boost::asio::ip::tcp::acceptor(context, { boost::asio::ip::address_v4::loopback(), 0 }).local_endpoint().port();
}
}

// On Windows both programs got the port, and a request went to one of them by chance.
BOOST_AUTO_TEST_CASE(PortIsOnlyForOneConnection)
{
	Connection::Init();
	const int port = FreePort();
	Connection first("127.0.0.1", port, false);
	BOOST_REQUIRE(first.Bind());
	Connection second("127.0.0.1", port, false);
	BOOST_CHECK(!second.Bind());

	first.Disconnect();
	BOOST_CHECK(second.Bind());
}

// On Windows this lasted until the timeout.
BOOST_AUTO_TEST_CASE(RefusedConnectionFailsAtOnce)
{
	Connection::Init();
	Connection connection("127.0.0.1", FreePort(), false);
	connection.SetTimeout(30);
	const auto start = std::chrono::steady_clock::now();
	BOOST_CHECK(!connection.Connect());
	BOOST_CHECK(std::chrono::steady_clock::now() - start < std::chrono::seconds(15));
}

#ifndef WIN32
// The program was stopped, because "select" only works with file numbers below 1024.
BOOST_AUTO_TEST_CASE(ConnectWithManyOpenFiles)
{
	rlimit limit{};
	BOOST_REQUIRE_EQUAL(getrlimit(RLIMIT_NOFILE, &limit), 0);
	const rlimit before = limit;
	limit.rlim_cur = std::min<rlim_t>(limit.rlim_max, 1200);
	if (before.rlim_cur < limit.rlim_cur)
	{
		setrlimit(RLIMIT_NOFILE, &limit);
	}

	std::vector<int> files;
	while (files.empty() || (files.back() > 0 && files.back() < 1100))
	{
		files.push_back(open("/dev/null", O_RDONLY));
	}
	if (files.back() >= 1100)
	{
		const int port = FreePort();
		Connection server("127.0.0.1", port, false);
		BOOST_REQUIRE(server.Bind());
		Connection client("127.0.0.1", port, false);
		client.SetTimeout(5);
		BOOST_CHECK(client.Connect());
	}

	for (const int file : files)
	{
		if (file >= 0) close(file);
	}
	setrlimit(RLIMIT_NOFILE, &before);
}
#endif

BOOST_AUTO_TEST_SUITE_END()
