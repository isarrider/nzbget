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
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include <openssl/ssl.h>

#include "CertBundle.h"
#include "CertHistory.h"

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
		File,		// a file of the system, not on Windows
		Downloaded, // downloaded at the start
		BuiltIn,	// the copy in the program, because the download failed
		Missing,	// there are none, encrypted connections fail
		Off			// option CertCheck is off, no certificate is checked
	};

	struct Roots
	{
		Source source{Source::File};
		std::time_t downloaded{0}; // 0 if they were not downloaded
		CertBundle::Facts facts;
		std::string file;		   // only for Source::File
	};

	enum class Verdict
	{
		Accepted,
		Refused,
		NotChecked, // connected, but checking is off for this server or for all
		Failed,		// the server does not offer encryption, or none that works here
		Plain		// encryption is off in the settings of this server
	};

	/// The last connection to one server. The names of the verdicts are used in the API too.
	struct Connection
	{
		std::string host;
		Verdict verdict{Verdict::NotChecked};
		std::string issuer;		   // who signed the certificate, e.g. "Let's Encrypt R12"
		std::string organization;  // only the organization of the issuer, e.g. "Let's Encrypt"
		std::time_t validUntil{0}; // 0 if the server sent no certificate
		std::string protocol;	   // "TLSv1.3"; empty if refused
		std::string reason;		   // why it was refused or has failed
		std::time_t time{0};
		std::vector<CertHistory::Change> changes; // that nobody has seen yet, only for news servers
	};

	enum class Kind
	{
		Info,
		Good,
		Change,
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
	static const char* VerdictName(Verdict verdict);

	void SetRoots(const Roots& roots);
	Roots GetRoots() const;

	/// Adds a line to the log.
	void AddEvent(Kind kind, std::string text);

	/// Call after a successful handshake of a connection to a server.
	void OnAccepted(const std::string& host, SSL* ssl);

	/// Call if the certificate of a server was refused. OpenSSL does not keep the certificate in this case, the caller
	/// gets it from the verify callback; nullptr if the server sent none.
	void OnRefused(const std::string& host, X509* certificate, const std::string& reason);

	/// Call if encryption was not possible for another reason than the certificate.
	void OnFailed(const std::string& host, const std::string& reason);

	/// Call for a news server that is used without encryption.
	void OnPlain(const std::string& host);

	/// Removes the servers without encryption from the list, before they are added again: the settings may have changed.
	void ForgetPlain();

	/// The last encrypted connection to this server, nothing if there was none.
	std::optional<Connection> GetEncrypted(const std::string& host) const;

	/// Sets the hosts of the active news servers with encryption. Changes are only looked for on these, not on the servers
	/// of feeds and links.
	void Watch(std::set<std::string> hosts);

	/// Number of these servers with a change that nobody has seen yet, see CertHistory.
	int CountChanged() const;

	/// A person has seen all changes up to this time.
	void ConfirmChanges(std::time_t until);

	/// What is known about the servers, to keep it until the next start.
	std::string SaveHistory() const;
	void LoadHistory(std::string_view text);

	State GetState() const;

private:
	void Remember(Connection connection);
	void LookForChanges(const Connection& connection);

	mutable std::mutex m_mutex;
	State m_state;
	std::set<std::string> m_watched;
	CertHistory m_history;
};

} // namespace network

#endif
