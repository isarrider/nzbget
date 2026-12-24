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

#include "CertHistory.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <utility>

namespace network
{

namespace
{

// One line per server, the fields are separated by tabs:
// host, end of the certificate, checked (1 or 0), protocol, issuers (one or more)
constexpr std::string_view FIRST_LINE = "nzbget news server encryption 1";
constexpr size_t MIN_FIELDS = 5;

constexpr size_t MAX_SERVERS = 200;
constexpr size_t MAX_ISSUERS = 10;

// "DigiCert Inc" and "DigiCert, Inc." are the same.
std::string Simplify(const std::string& name)
{
	std::string result;
	for (const unsigned char c : name)
	{
		if (std::isalnum(c) || c >= 128)
		{
			result += static_cast<char>(std::tolower(c));
		}
	}
	return result;
}

bool Contains(const std::vector<std::string>& names, const std::string& name)
{
	return std::any_of(names.begin(), names.end(),
					   [&](const std::string& other) { return Simplify(other) == Simplify(name); });
}

bool HasControlCharacter(const std::string& text)
{
	return std::any_of(text.begin(), text.end(), [](unsigned char c) { return c < 32; });
}

std::vector<std::string> Split(std::string_view text, char separator)
{
	std::vector<std::string> parts;
	while (true)
	{
		const size_t end = text.find(separator);
		parts.emplace_back(text.substr(0, end));
		if (end == std::string_view::npos)
		{
			return parts;
		}
		text.remove_prefix(end + 1);
	}
}

} // namespace

const char* CertHistory::WhatName(What what)
{
	switch (what)
	{
		case What::Issuer:
			return "Issuer";
		case What::Protocol:
			return "Protocol";
		case What::Check:
			return "Check";
		default:
			return "Refused";
	}
}

CertHistory::Result CertHistory::Compare(const Seen& seen, std::time_t now)
{
	Result result;
	auto it = m_known.find(seen.host);
	if (it == m_known.end())
	{
		if (m_known.size() < MAX_SERVERS)
		{
			Known known;
			known.organizations = {seen.organization};
			known.protocol = seen.protocol;
			known.validUntil = seen.validUntil;
			known.checked = seen.checked;
			m_known.emplace(seen.host, std::move(known));
		}
		return result;
	}

	Known& known = it->second;
	const auto add = [&](What what, const std::string& before, const std::string& after)
	{
		for (const Change& change : known.changes)
		{
			if (change.what == what && change.now == after)
			{
				return; // not confirmed yet
			}
		}
		result.changes.push_back({what, before, after, now});
		known.changes.push_back(result.changes.back());
	};

	if (!Contains(known.organizations, seen.organization))
	{
		add(What::Issuer, known.organizations.back(), seen.organization);
	}
	else if (seen.validUntil > known.validUntil)
	{
		result.renewed = true;
	}
	known.validUntil = std::max(known.validUntil, seen.validUntil);

	// The names of the versions are in the order of their strength: "TLSv1.2" < "TLSv1.3".
	if (seen.protocol < known.protocol)
	{
		add(What::Protocol, known.protocol, seen.protocol);
	}

	if (known.checked && !seen.checked)
	{
		add(What::Check, "", "");
	}
	known.checked = known.checked || seen.checked;

	if (!known.problem.empty())
	{
		add(What::Refused, known.problem, "");
		known.problem.clear();
	}
	return result;
}

void CertHistory::OnProblem(const std::string& host, const std::string& reason)
{
	// Nothing to compare with if the server never worked.
	if (auto it = m_known.find(host); it != m_known.end())
	{
		it->second.problem = reason.empty() ? "?" : reason;
	}
}

std::vector<CertHistory::Change> CertHistory::GetChanges(const std::string& host) const
{
	const auto it = m_known.find(host);
	return it == m_known.end() ? std::vector<Change>{} : it->second.changes;
}

void CertHistory::Confirm(std::time_t until)
{
	for (auto& [host, known] : m_known)
	{
		for (const Change& change : known.changes)
		{
			if (change.time > until)
			{
				continue;
			}
			switch (change.what)
			{
				case What::Issuer:
					if (known.organizations.size() >= MAX_ISSUERS)
					{
						known.organizations.erase(known.organizations.begin());
					}
					known.organizations.push_back(change.now);
					break;
				case What::Protocol:
					known.protocol = std::min(known.protocol, change.now);
					break;
				case What::Check:
					known.checked = false;
					break;
				case What::Refused:
					break;
			}
		}
		std::erase_if(known.changes, [&](const Change& change) { return change.time <= until; });
	}
}

std::string CertHistory::Save() const
{
	std::string text{FIRST_LINE};
	text += '\n';
	for (const auto& [host, known] : m_known)
	{
		if (HasControlCharacter(host))
		{
			continue;
		}
		text += host + '\t' + std::to_string(static_cast<long long>(known.validUntil)) + '\t' + (known.checked ? '1' : '0') +
			'\t' + known.protocol;
		for (const std::string& organization : known.organizations)
		{
			text += '\t' + organization;
		}
		text += '\n';
	}
	return text;
}

void CertHistory::Load(std::string_view text)
{
	m_known.clear();
	const std::vector<std::string> lines = Split(text, '\n');
	if (lines.front() != FIRST_LINE)
	{
		return; // empty, or written by a later version
	}
	for (size_t i = 1; i < lines.size() && m_known.size() < MAX_SERVERS; ++i)
	{
		std::vector<std::string> fields = Split(lines[i], '\t');
		if (fields.size() < MIN_FIELDS || fields.size() >= MIN_FIELDS + MAX_ISSUERS || fields[0].empty())
		{
			continue;
		}
		Known known;
		known.validUntil = static_cast<std::time_t>(std::strtoll(fields[1].c_str(), nullptr, 10));
		known.checked = fields[2] == "1";
		known.protocol = fields[3];
		known.organizations.assign(fields.begin() + MIN_FIELDS - 1, fields.end());
		m_known.insert_or_assign(fields[0], std::move(known));
	}
}

} // namespace network
