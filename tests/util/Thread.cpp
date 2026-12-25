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

#include <chrono>

#include "Thread.h"
#include "WakeSignal.h"

using namespace std::chrono_literals;

BOOST_AUTO_TEST_SUITE(UtilTest)
BOOST_AUTO_TEST_SUITE(ThreadSuite)

namespace
{

class ShortThread final : public Thread
{
protected:
	void Run() override {}
};

}

BOOST_AUTO_TEST_CASE(SignalBeforeTheWaitIsNotLost)
{
	WakeSignal signal;
	signal.Set();
	signal.Set();
	BOOST_CHECK(signal.WaitFor(0ms));
	BOOST_CHECK(!signal.WaitFor(1ms)); // only once
}

BOOST_AUTO_TEST_CASE(SignalEndsTheWait)
{
	WakeSignal signal;
	std::thread other([&signal]
	{
		std::this_thread::sleep_for(20ms);
		signal.Set();
	});
	BOOST_CHECK(signal.WaitFor(20s));
	other.join();
}

BOOST_AUTO_TEST_CASE(ThreadIsNotRunningAtItsEndSignal)
{
	for (int i = 0; i < 200; ++i)
	{
		const auto ended = std::make_shared<WakeSignal>();
		const auto thread = std::make_unique<ShortThread>();
		thread->SetEndSignal(ended);
		thread->Start();
		BOOST_REQUIRE(ended->WaitFor(20s));
		BOOST_REQUIRE(!thread->IsRunning());
		// and it can be deleted right away
	}
}

BOOST_AUTO_TEST_CASE(EndSignalOfAThreadThatDeletesItself)
{
	const auto ended = std::make_shared<WakeSignal>();
	auto* thread = new ShortThread();
	thread->SetAutoDestroy(true);
	thread->SetEndSignal(ended);
	thread->Start();
	BOOST_CHECK(ended->WaitFor(20s));
}

BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
