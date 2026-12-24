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

#ifndef CERTHISTORY_H
#define CERTHISTORY_H

#include <ctime>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace network
{

/**
 * Remembers how the encryption of each news server looked before, to notice a change: another issuer of the certificate,
 * a weaker protocol, a certificate that is not checked any more, or a server that was refused for a time.
 *
 * A change stays until a person has seen it (Confirm). Only then the new state becomes the known one. So a change that
 * nobody has seen is found again after a restart.
 *
 * A renewed certificate of the same issuer is no change, that happens every few weeks.
 *
 * Not thread-safe, CertMonitor takes care of that.
 */
class CertHistory
{
public:
	/// An encrypted connection as it was just made.
	struct Seen
	{
		std::string host;
		std::string organization; // of the issuer, without the name of the single certificate
		std::string protocol;	  // "TLSv1.3"
		bool checked{true};
		std::time_t validUntil{0};
	};

	enum class What
	{
		Issuer,
		Protocol,
		Check,	// not checked any more
		Refused // refused or not encrypted in between; "before" is the reason
	};

	struct Change
	{
		What what{What::Issuer};
		std::string before;
		std::string now;
		std::time_t time{0};
	};

	struct Result
	{
		std::vector<Change> changes; // only new ones, not those that are waiting for Confirm already
		bool renewed{false};
	};

	/// The names are used in the API.
	static const char* WhatName(What what);

	/// Call for every encrypted connection to a news server. The first one to a server is remembered and no change.
	Result Compare(const Seen& seen, std::time_t now);

	/// Call if a server was refused or not encrypted. The change is reported as soon as it is accepted again.
	void OnProblem(const std::string& host, const std::string& reason);

	std::vector<Change> GetChanges(const std::string& host) const;

	/// A person has seen all changes up to this time.
	void Confirm(std::time_t until);

	/// The known state as text, one line per server.
	std::string Save() const;

	/// Replaces everything. Lines that make no sense are ignored.
	void Load(std::string_view text);

private:
	struct Known
	{
		// Big providers have many servers behind one name, not necessarily all with the same issuer or protocol. So all
		// issuers count as known, and of the protocols the weakest one.
		std::vector<std::string> organizations;
		std::string protocol;
		std::string problem;
		std::time_t validUntil{0};
		bool checked{true};
		std::vector<Change> changes;
	};

	std::map<std::string, Known> m_known;
};

} // namespace network

#endif
