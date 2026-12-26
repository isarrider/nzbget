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

#include "CertMonitor.h"
#include "Log.h"
#include "Util.h"

#include <algorithm>
#include <memory>
#include <utility>

#include <openssl/x509v3.h>

namespace network
{

namespace
{

using CertPtr = std::unique_ptr<X509, decltype(&X509_free)>;

// One field of a name, e.g. the organization, as UTF-8. The text comes from the server: control characters are
// removed, so that it cannot add lines to the log.
std::string GetField(const X509_NAME* name, int nid)
{
	const int index = name ? X509_NAME_get_index_by_NID(name, nid, -1) : -1;
	if (index < 0)
	{
		return {};
	}
	unsigned char* text = nullptr;
	const int length = ASN1_STRING_to_UTF8(&text, X509_NAME_ENTRY_get_data(X509_NAME_get_entry(name, index)));
	if (length < 0)
	{
		return {};
	}
	std::string result(reinterpret_cast<const char*>(text), length);
	OPENSSL_free(text);
	std::erase_if(result, [](unsigned char c) { return c < 32 || c == 127; });
	return result;
}

// The name of the issuer for people. Some only have a code as their name ("R12"), then the organization is needed to
// understand it ("Let's Encrypt R12"). Others repeat it already ("DigiCert TLS RSA SHA256 2020 CA1").
std::string GetIssuer(const X509* certificate)
{
	const X509_NAME* name = X509_get_issuer_name(certificate);
	std::string organization = GetField(name, NID_organizationName);
	std::string common = GetField(name, NID_commonName);
	if (organization.empty() || common.empty())
	{
		return common.empty() ? organization : common;
	}
	const bool repeated = common.find(organization.substr(0, organization.find(' '))) != std::string::npos;
	return repeated ? common : organization + " " + common;
}

CertMonitor::Connection Describe(const std::string& host, const X509* certificate)
{
	CertMonitor::Connection connection;
	connection.host = host;
	connection.time = Util::CurrentTime();
	if (certificate)
	{
		connection.issuer = GetIssuer(certificate);
		connection.organization = GetField(X509_get_issuer_name(certificate), NID_organizationName);
		if (connection.organization.empty())
		{
			connection.organization = connection.issuer;
		}
		connection.validUntil = CertBundle::ToTime(X509_get0_notAfter(certificate));
	}
	return connection;
}

} // namespace

CertMonitor& CertMonitor::Instance()
{
	static CertMonitor instance;
	return instance;
}

const char* CertMonitor::SourceName(Source source)
{
	switch (source)
	{
		case Source::Downloaded:
			return "Downloaded";
		case Source::BuiltIn:
			return "BuiltIn";
		case Source::Missing:
			return "Missing";
		case Source::Off:
			return "Off";
		default:
			return "File";
	}
}

const char* CertMonitor::VerdictName(Verdict verdict)
{
	switch (verdict)
	{
		case Verdict::Accepted:
			return "Accepted";
		case Verdict::Refused:
			return "Refused";
		case Verdict::Failed:
			return "Failed";
		case Verdict::Plain:
			return "Plain";
		default:
			return "NotChecked";
	}
}

void CertMonitor::SetRoots(const Roots& roots)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	m_state.roots = roots;
}

CertMonitor::Roots CertMonitor::GetRoots() const
{
	std::lock_guard<std::mutex> lock(m_mutex);
	return m_state.roots;
}

void CertMonitor::AddEvent(Kind kind, std::string text)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	m_state.events.push_back({Util::CurrentTime(), kind, std::move(text)});
	if (m_state.events.size() > MAX_EVENTS)
	{
		m_state.events.pop_front();
	}
}

void CertMonitor::OnAccepted(const std::string& host, SSL* ssl)
{
	const CertPtr certificate(SSL_get_peer_certificate(ssl), &X509_free);
	Connection connection = Describe(host, certificate.get());
	connection.verdict = SSL_get_verify_mode(ssl) == SSL_VERIFY_NONE ? Verdict::NotChecked : Verdict::Accepted;
	connection.protocol = SSL_get_version(ssl);
	Remember(std::move(connection));
}

void CertMonitor::OnRefused(const std::string& host, X509* certificate, const std::string& reason)
{
	Connection connection = Describe(host, certificate);
	connection.verdict = Verdict::Refused;
	connection.reason = reason;
	Remember(std::move(connection));
}

void CertMonitor::OnFailed(const std::string& host, const std::string& reason)
{
	Connection connection = Describe(host, nullptr);
	connection.verdict = Verdict::Failed;
	connection.reason = reason;
	Remember(std::move(connection));
}

void CertMonitor::OnPlain(const std::string& host)
{
	Connection connection = Describe(host, nullptr);
	connection.verdict = Verdict::Plain;
	Remember(std::move(connection));
}

void CertMonitor::ForgetPlain()
{
	std::lock_guard<std::mutex> lock(m_mutex);
	std::erase_if(m_state.connections, [](const Connection& c) { return c.verdict == Verdict::Plain; });
}

std::optional<CertMonitor::Connection> CertMonitor::GetEncrypted(const std::string& host) const
{
	std::lock_guard<std::mutex> lock(m_mutex);
	for (const Connection& connection : m_state.connections)
	{
		if (connection.host == host && connection.verdict != Verdict::Plain)
		{
			return connection;
		}
	}
	return std::nullopt;
}

void CertMonitor::Remember(Connection connection)
{
	Kind kind = Kind::Good;
	std::string text = connection.host + ": certificate accepted";
	if (connection.verdict == Verdict::Refused)
	{
		kind = Kind::Bad;
		text = connection.host + ": refused, " + connection.reason;
	}
	else if (connection.verdict == Verdict::NotChecked)
	{
		kind = Kind::Info;
		text = connection.host + ": connected, the certificate is not checked";
	}
	else if (connection.verdict == Verdict::Failed)
	{
		kind = Kind::Bad;
		text = connection.host + ": no encrypted connection, " + connection.reason;
	}
	else if (connection.verdict == Verdict::Plain)
	{
		kind = Kind::Bad;
		text = connection.host + ": encryption is off in the settings of this server";
	}

	const Connection latest = connection;
	bool changed = true;
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		auto& all = m_state.connections;
		// The same host can be in the settings twice, with and without encryption. That makes two entries.
		auto it = std::find_if(all.begin(), all.end(),
							   [&](const Connection& c)
							   {
								   return c.host == connection.host &&
									   (c.verdict == Verdict::Plain) == (connection.verdict == Verdict::Plain);
							   });
		if (it != all.end())
		{
			// There are many connections to a news server: only a change goes to the log, not each of them.
			changed = it->verdict != connection.verdict || it->reason != connection.reason;
			*it = std::move(connection);
		}
		else
		{
			if (all.size() >= MAX_CONNECTIONS)
			{
				all.erase(std::min_element(all.begin(), all.end(),
										   [](const Connection& a, const Connection& b) { return a.time < b.time; }));
			}
			all.push_back(std::move(connection));
		}
	}
	if (changed)
	{
		AddEvent(kind, std::move(text));
	}
	LookForChanges(latest);
}

void CertMonitor::LookForChanges(const Connection& connection)
{
	CertHistory::Result result;
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		// If certificates are not checked at all, the seal is red anyway.
		if (connection.verdict == Verdict::Plain || m_state.roots.source == Source::Off ||
			!m_watched.contains(connection.host))
		{
			return;
		}
		if (connection.verdict == Verdict::Refused || connection.verdict == Verdict::Failed)
		{
			m_history.OnProblem(connection.host, connection.reason);
			return;
		}
		result = m_history.Compare({connection.host, connection.organization, connection.protocol,
			connection.verdict == Verdict::Accepted, connection.validUntil}, Util::CurrentTime());
	}

	if (result.renewed)
	{
		AddEvent(Kind::Info, connection.host + ": has a new certificate of the same issuer");
	}
	for (const CertHistory::Change& change : result.changes)
	{
		std::string text = connection.host + ": ";
		switch (change.what)
		{
			case CertHistory::What::Issuer:
				text += "the certificate has another issuer now, " + change.now + " (before: " + change.before + ")";
				break;
			case CertHistory::What::Protocol:
				text += "the encryption is weaker now, " + change.now + " (before: " + change.before + ")";
				break;
			case CertHistory::What::Check:
				text += "the certificate is not checked any more";
				break;
			case CertHistory::What::Refused:
				text += "accepted again, before: " + change.before;
				break;
		}
		warn("News server %s", text.c_str());
		AddEvent(Kind::Change, std::move(text));
	}
}

void CertMonitor::Watch(std::set<std::string> hosts)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	m_watched = std::move(hosts);
}

int CertMonitor::CountChanged() const
{
	std::lock_guard<std::mutex> lock(m_mutex);
	return static_cast<int>(std::count_if(m_watched.begin(), m_watched.end(),
		[&](const std::string& host) { return !m_history.GetChanges(host).empty(); }));
}

void CertMonitor::ConfirmChanges(std::time_t until)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	m_history.Confirm(until);
}

std::string CertMonitor::SaveHistory() const
{
	std::lock_guard<std::mutex> lock(m_mutex);
	return m_history.Save();
}

void CertMonitor::LoadHistory(std::string_view text)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	m_history.Load(text);
}

CertMonitor::State CertMonitor::GetState() const
{
	std::lock_guard<std::mutex> lock(m_mutex);
	State state = m_state;
	for (Connection& connection : state.connections)
	{
		if (connection.verdict != Verdict::Plain && m_watched.contains(connection.host))
		{
			connection.changes = m_history.GetChanges(connection.host);
		}
	}
	return state;
}

} // namespace network
