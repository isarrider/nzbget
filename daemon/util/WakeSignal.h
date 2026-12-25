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


#ifndef WAKESIGNAL_H
#define WAKESIGNAL_H

#include <chrono>
#include <condition_variable>
#include <mutex>

/// Lets a thread sleep until something happens. A signal is never lost: if nobody waits for it, the next wait returns at once.
class WakeSignal final
{
public:
	void Set()
	{
		{
			std::lock_guard<std::mutex> guard(m_mutex);
			m_set = true;
		}
		m_condition.notify_all();
	}

	void Wait()
	{
		std::unique_lock<std::mutex> lock(m_mutex);
		m_condition.wait(lock, [this] { return m_set; });
		m_set = false;
	}

	/// Returns false if there was no signal in this time.
	bool WaitFor(std::chrono::milliseconds time)
	{
		std::unique_lock<std::mutex> lock(m_mutex);
		const bool signaled = m_condition.wait_for(lock, time, [this] { return m_set; });
		m_set = false;
		return signaled;
	}

private:
	std::mutex m_mutex;
	std::condition_variable m_condition;
	bool m_set = false;
};

#endif
