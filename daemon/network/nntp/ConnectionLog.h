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

#ifndef NETWORK_NNTP_CONNECTION_LOG_H
#define NETWORK_NNTP_CONNECTION_LOG_H

#include <atomic>
#include <chrono>
#include <cstdint>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

namespace network::nntp
{

/// What a connection does. The values are the letters in the answer of the API method "connections".
enum class ConnectionState : char
{
	Closed = 'c',
	Connecting = 'o',
	Waiting = 'w', // the request is sent, no answer yet
	Loading = 'l',
	Missing = 'm', // the server does not have the article; the next state follows at once
	Failed = 'f',  // the article is damaged or could not be stored; the next state follows at once
	Idle = 'i'
};

struct ConnectionEvent
{
	std::chrono::steady_clock::time_point time;
	int64_t fileId{0}; // 0 = no article
	int part{0};
	int sequence{0};
	ConnectionState state{ConnectionState::Closed};
};

struct ConnectionInfo
{
	int serverId{0};
	int number{0};		 // from 1 for each server
	int64_t size{0};	 // encoded size of the current article
	int64_t loaded{0};	 // of it
	int64_t received{0}; // of all articles since the start of the program
	std::vector<ConnectionEvent> events; // the last one is the current state; empty if nothing is new
	ConnectionEvent current;
};

/// Remembers what each connection has done in the last half hour, for the web-interface. A connection writes twice per
/// article, so this is always on.
///
/// The last minutes are complete. What is older is only shown in a time line of 10 or 30 minutes, where a second is one
/// or two pixels wide, so there one state per second is enough. This limits the memory: at most about 60 KB for the older
/// part of each connection, however fast it is.
///
/// Held by shared_ptr: a closed connection says goodbye to its server on its own, and that can last longer than the
/// component that opened it, for example when the settings are saved.
class ConnectionLog : public std::enable_shared_from_this<ConnectionLog>
{
public:
	static constexpr std::chrono::minutes HISTORY{30};
	static constexpr std::chrono::minutes COMPLETE{5};  // the time in which each state is kept
	static constexpr std::chrono::seconds RESOLUTION{1}; // of what is older

	/// One place of a server. It stays when the connection is closed, and the next connection continues it.
	class Record
	{
	public:
		Record(int serverId, int number, std::atomic<int>& sequence);
		/// Never fails: without memory the event is only missing in the time line.
		void Set(ConnectionState state, int64_t fileId = 0, int part = 0, int64_t size = 0) noexcept
		{
			Set(std::chrono::steady_clock::now(), state, fileId, part, size);
		}
		void Set(std::chrono::steady_clock::time_point now, ConnectionState state, int64_t fileId, int part, int64_t size) noexcept;
		void AddBytes(size_t bytes) noexcept
		{
			m_loaded.fetch_add(static_cast<int64_t>(bytes), std::memory_order_relaxed);
			m_received.fetch_add(static_cast<int64_t>(bytes), std::memory_order_relaxed);
		}
		/// "from" is the start of the time line: the first event can be older if its state lasted into it.
		ConnectionInfo Snapshot(int since, int last, std::chrono::steady_clock::time_point from) const;
		bool IsInUse() const;

	private:
		friend class ConnectionLog;
		void MoveOldEvents(std::chrono::steady_clock::time_point now);
		void AddOldEvent(const ConnectionEvent& event, std::chrono::steady_clock::time_point end);

		const int m_serverId;
		const int m_number;
		std::atomic<int>& m_sequence;
		bool m_inUse{false}; // guarded by the mutex of the log
		std::atomic<int64_t> m_loaded{0};
		std::atomic<int64_t> m_received{0};
		mutable std::mutex m_mutex; // guards the members below
		std::deque<ConnectionEvent> m_old;	  // before "m_events", thinned out; the first one can reach into HISTORY
		std::deque<ConnectionEvent> m_events; // the first one can reach into COMPLETE
		int64_t m_size{0};
	};

	/// Holds the place while the connection exists. Without a place all calls do nothing.
	class Place
	{
	public:
		Place() = default;
		Place(std::shared_ptr<ConnectionLog> log, std::shared_ptr<Record> record)
			: m_log(std::move(log)), m_record(std::move(record))
		{
		}
		Place(Place&& other) noexcept : m_log(std::move(other.m_log)), m_record(std::move(other.m_record)) {}
		Place& operator=(Place&& other) noexcept
		{
			Place old(std::move(*this)); // releases it at the end of the function
			m_log = std::move(other.m_log);
			m_record = std::move(other.m_record);
			return *this;
		}
		~Place()
		{
			if (m_record)
			{
				m_log->Release(*m_record);
			}
		}
		Record* Get() const noexcept { return m_record.get(); }

	private:
		std::shared_ptr<ConnectionLog> m_log; // the record refers to it
		std::shared_ptr<Record> m_record;
	};

	/// The free place with the lowest number.
	Place Take(int serverId);

	/// Connections that download at the moment: they are being opened, wait for the server or load a part.
	int CountInUse() const;

	/// All places. Only events of the last "history" with a sequence above "since" are included. "last" is the value for
	/// the next call.
	std::vector<ConnectionInfo> Snapshot(int since, int& last, std::chrono::seconds history = HISTORY) const;

private:
	void Release(Record& record) noexcept;

	std::atomic<int> m_sequence{0};
	mutable std::mutex m_mutex; // guards m_records and m_inUse of the records
	std::map<int, std::vector<std::shared_ptr<Record>>> m_records; // by server
};

} // namespace network::nntp

#endif // NETWORK_NNTP_CONNECTION_LOG_H
