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

#include "ConnectionLog.h"

#include <algorithm>
#include <new>

namespace network::nntp
{

ConnectionLog::Record::Record(int serverId, int number, std::atomic<int>& sequence)
	: m_serverId(serverId), m_number(number), m_sequence(sequence)
{
}

namespace
{
// Over at once, so these must not get lost in a longer state.
bool IsProblem(const ConnectionEvent& event)
{
	return event.state == ConnectionState::Missing || event.state == ConnectionState::Failed;
}
} // namespace

// Of the states that begin within the same second only the longest one stays, and it takes the place of all of them.
// The same is done in connections.js, because the page can be open for a long time.
void ConnectionLog::Record::AddOldEvent(const ConnectionEvent& event, std::chrono::steady_clock::time_point end)
{
	if (!m_old.empty() && !IsProblem(event) && !IsProblem(m_old.back()) && event.time - m_old.back().time < RESOLUTION)
	{
		ConnectionEvent& previous = m_old.back();
		if (end - event.time > event.time - previous.time)
		{
			const auto start = previous.time;
			previous = event;
			previous.time = start;
		}
		return;
	}
	m_old.push_back(event);
}

void ConnectionLog::Record::MoveOldEvents(std::chrono::steady_clock::time_point now)
{
	while (m_events.size() > 1 && now - m_events[1].time > COMPLETE)
	{
		AddOldEvent(m_events[0], m_events[1].time);
		m_events.pop_front();
	}
	while (!m_old.empty() && now - (m_old.size() > 1 ? m_old[1] : m_events.front()).time > HISTORY)
	{
		m_old.pop_front();
	}
}

void ConnectionLog::Record::Set(std::chrono::steady_clock::time_point now, ConnectionState state, int64_t fileId, int part,
	int64_t size) noexcept
{
	std::lock_guard<std::mutex> lock(m_mutex);
	if (!m_events.empty() && m_events.back().state == state && m_events.back().fileId == fileId &&
		m_events.back().part == part)
	{
		return;
	}
	try
	{
		MoveOldEvents(now);
		m_events.push_back(ConnectionEvent{now, fileId, part, m_sequence.fetch_add(1) + 1, state});
	}
	catch (const std::bad_alloc&)
	{
		return;
	}
	if (state != ConnectionState::Loading) // the bytes of an article are counted from the request on
	{
		m_loaded.store(0, std::memory_order_relaxed);
	}
	m_size = size;
}

ConnectionInfo ConnectionLog::Record::Snapshot(int since, int last, std::chrono::steady_clock::time_point from) const
{
	ConnectionInfo info;
	info.serverId = m_serverId;
	info.number = m_number;
	info.loaded = m_loaded.load(std::memory_order_relaxed);
	info.received = m_received.load(std::memory_order_relaxed);
	std::lock_guard<std::mutex> lock(m_mutex);
	info.size = m_size;
	if (!m_events.empty())
	{
		info.current = m_events.back();
	}
	// From the newest one back, because most calls only ask for the last second.
	auto end = std::chrono::steady_clock::time_point::max();
	for (const auto* events : {&m_events, &m_old})
	{
		for (auto event = events->rbegin(); event != events->rend() && event->sequence > since && end >= from; ++event)
		{
			if (event->sequence <= last)
			{
				info.events.push_back(*event);
			}
			end = event->time;
		}
	}
	std::ranges::reverse(info.events);
	return info;
}

bool ConnectionLog::Record::IsInUse() const
{
	std::lock_guard<std::mutex> lock(m_mutex);
	return !m_events.empty() && m_events.back().state != ConnectionState::Closed && m_events.back().state != ConnectionState::Idle;
}

int ConnectionLog::CountInUse() const
{
	int count = 0;
	std::lock_guard<std::mutex> lock(m_mutex);
	for (const auto& [serverId, records] : m_records)
	{
		count += static_cast<int>(std::ranges::count_if(records, [](const auto& record) { return record->IsInUse(); }));
	}
	return count;
}

ConnectionLog::Place ConnectionLog::Take(int serverId)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	auto& records = m_records[serverId];
	auto free = std::ranges::find_if(records, [](const auto& record) { return !record->m_inUse; });
	if (free == records.end())
	{
		records.push_back(std::make_shared<Record>(serverId, static_cast<int>(records.size()) + 1, m_sequence));
		free = std::prev(records.end());
	}
	(*free)->m_inUse = true;
	return Place(shared_from_this(), *free);
}

void ConnectionLog::Release(Record& record) noexcept
{
	record.Set(ConnectionState::Closed);
	std::lock_guard<std::mutex> lock(m_mutex);
	record.m_inUse = false;
}

std::vector<ConnectionInfo> ConnectionLog::Snapshot(int since, int& last, std::chrono::seconds history) const
{
	const auto from = std::chrono::steady_clock::now() - history;
	last = m_sequence.load();
	std::vector<ConnectionInfo> infos;
	std::lock_guard<std::mutex> lock(m_mutex);
	for (const auto& [serverId, records] : m_records)
	{
		for (const auto& record : records)
		{
			infos.push_back(record->Snapshot(since, last, from));
		}
	}
	return infos;
}

} // namespace network::nntp
