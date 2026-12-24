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

#ifndef CERTMONITOR_H
#define CERTMONITOR_H

#include <ctime>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

#include <openssl/ssl.h>

#include "CertBundle.h"

namespace network
{

/**
 * Remembers what happened with certificates since the start of the program, for the panel behind the seal in the
 * web-interface (API method "certificates"): where the root certificates come from, the certificate each server
 * showed on its last encrypted connection, and a short log.
 *
 * It only watches. Whether a certificate is accepted is decided by OpenSSL and the network code alone.
 *
 * There is one object for the whole program. It survives a reload after changed settings, so the log goes on. All
 * methods can be called from any thread.
 */
class CertMonitor
{
public:
	/// Where the root certificates come from. The names are used in the API, see SourceName.
	enum class Source
	{
		File,		// the file or directory in option CertStore
		Downloaded, // downloaded at the start, because the file is missing
		BuiltIn,	// the copy in the program, because the download failed
		Missing,	// there are none, encrypted connections fail
		Off			// option CertCheck is off, no certificate is checked
	};

	struct Roots
	{
		Source source{Source::File};
		std::time_t downloaded{0}; // 0 if they were not downloaded
		CertBundle::Facts facts;   // not filled for Source::File, the API method reads the file when it is asked
	};

	enum class Verdict
	{
		Accepted,
		Refused,
		NotChecked // connected, but checking is off for this server or for all
	};

	/// The last encrypted connection to one server.
	struct Connection
	{
		std::string host;
		Verdict verdict{Verdict::NotChecked};
		std::string issuer;		   // who signed the certificate, e.g. "Let's Encrypt R12"
		std::time_t validUntil{0}; // 0 if the server sent no certificate
		std::string protocol;	   // "TLSv1.3"; empty if refused
		std::string reason;		   // why it was refused
		std::time_t time{0};
	};

	enum class Kind
	{
		Info,
		Good,
		Bad
	};

	struct Event
	{
		std::time_t time{0};
		Kind kind{Kind::Info};
		std::string text;
	};

	struct State
	{
		Roots roots;
		std::vector<Connection> connections; // in the order of their first connection
		std::deque<Event> events;			 // the oldest first
	};

	// Feeds and links to NZB files can lead to any number of servers, so both lists have a limit. The entry that was
	// not used for the longest time is dropped first.
	static constexpr size_t MAX_CONNECTIONS = 50;
	static constexpr size_t MAX_EVENTS = 200;

	static CertMonitor& Instance();
	static const char* SourceName(Source source);

	void SetRoots(Roots roots);
	Roots GetRoots() const;

	/// Adds a line to the log.
	void AddEvent(Kind kind, std::string text);

	/// Call after a successful handshake of a connection to a server.
	void OnAccepted(const std::string& host, SSL* ssl);

	/// Call if the certificate of a server was refused. OpenSSL does not keep the certificate in this case, the caller
	/// gets it from the verify callback; nullptr if the server sent none.
	void OnRefused(const std::string& host, X509* certificate, const std::string& reason);

	State GetState() const;

private:
	void Remember(Connection connection);

	mutable std::mutex m_mutex;
	State m_state;
};

} // namespace network

#endif
