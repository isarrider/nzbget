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

#include <memory>
#include <string>
#include <utility>

#include "TestSupport.h"
#include "daemon/network/CertMonitor.h"

using namespace network;

namespace
{

using CertPtr = std::unique_ptr<X509, decltype(&X509_free)>;

CertPtr MakeCertificate(const std::string& organization, const std::string& name)
{
	CertPtr certificate(X509_new(), &X509_free);
	X509_NAME* issuer = X509_NAME_new();
	const auto add = [&](const char* field, const std::string& value)
	{
		if (!value.empty())
		{
			X509_NAME_add_entry_by_txt(issuer, field, MBSTRING_UTF8,
				reinterpret_cast<const unsigned char*>(value.data()), static_cast<int>(value.size()), -1, 0);
		}
	};
	add("O", organization);
	add("CN", name);
	X509_set_issuer_name(certificate.get(), issuer); // makes a copy
	X509_NAME_free(issuer);
	// beyond 2038
	ASN1_TIME_set_string(X509_getm_notAfter(certificate.get()), "20991231235959Z");
	return certificate;
}

} // namespace

BOOST_AUTO_TEST_SUITE(NetworkTest)

BOOST_AUTO_TEST_CASE(CertMonitor_RefusedCertificate)
{
	CertMonitor monitor;
	const std::pair<std::pair<const char*, const char*>, const char*> names[] = {
		{{"Let's Encrypt", "R12"}, "Let's Encrypt R12"},
		{{"DigiCert Inc", "DigiCert TLS RSA SHA256 2020 CA1"}, "DigiCert TLS RSA SHA256 2020 CA1"},
		{{"", "localhost"}, "localhost"},
		{{"Company", ""}, "Company"},
		{{"", ""}, ""},
		{{"", "two\nlines\x7f"}, "twolines"},
	};
	for (const auto& [name, expected] : names)
	{
		const CertPtr certificate = MakeCertificate(name.first, name.second);
		monitor.OnRefused("news.example.com", certificate.get(), "certificate has expired");
		const CertMonitor::State state = monitor.GetState();
		BOOST_REQUIRE_EQUAL(state.connections.size(), 1);
		BOOST_CHECK_EQUAL(state.connections[0].issuer, expected);
		BOOST_CHECK_EQUAL(state.connections[0].validUntil, 4102444799);
		BOOST_CHECK(state.connections[0].verdict == CertMonitor::Verdict::Refused);
	}

	// without a certificate
	monitor.OnRefused("news.example.com", nullptr, "no certificate");
	BOOST_CHECK_EQUAL(monitor.GetState().connections[0].validUntil, 0);
}

// A news server is connected many times. Only a change goes to the log.
BOOST_AUTO_TEST_CASE(CertMonitor_LogsOnlyChanges)
{
	CertMonitor monitor;
	for (int i = 0; i < 5; ++i)
	{
		monitor.OnRefused("a", nullptr, "expired");
		monitor.OnRefused("b", nullptr, "expired");
	}
	BOOST_CHECK_EQUAL(monitor.GetState().events.size(), 2);
	monitor.OnRefused("a", nullptr, "hostname mismatch");
	BOOST_REQUIRE_EQUAL(monitor.GetState().events.size(), 3);
	BOOST_CHECK_EQUAL(monitor.GetState().events.back().text, "a: refused, hostname mismatch");
	BOOST_CHECK(monitor.GetState().events.back().kind == CertMonitor::Kind::Bad);
}

BOOST_AUTO_TEST_CASE(CertMonitor_ServerWithoutEncryption)
{
	CertMonitor monitor;
	monitor.OnPlain("a");
	monitor.OnFailed("b", "not offered");
	BOOST_CHECK(!monitor.GetEncrypted("a")); // there was no encrypted connection
	BOOST_CHECK(monitor.GetEncrypted("b")->verdict == CertMonitor::Verdict::Failed);
	BOOST_CHECK(!monitor.GetEncrypted("c"));

	// the same host with and without encryption
	monitor.OnRefused("a", nullptr, "expired");
	BOOST_CHECK_EQUAL(monitor.GetState().connections.size(), 3);
	BOOST_CHECK(monitor.GetEncrypted("a")->verdict == CertMonitor::Verdict::Refused);

	monitor.ForgetPlain();
	const CertMonitor::State state = monitor.GetState();
	BOOST_REQUIRE_EQUAL(state.connections.size(), 2);
	BOOST_CHECK(state.connections[0].verdict == CertMonitor::Verdict::Failed);
	BOOST_CHECK(state.connections[1].verdict == CertMonitor::Verdict::Refused);
	BOOST_CHECK_EQUAL(state.events.size(), 3);
	for (const CertMonitor::Event& event : state.events)
	{
		BOOST_CHECK(event.kind == CertMonitor::Kind::Bad);
	}
}

BOOST_AUTO_TEST_CASE(CertMonitor_ListsHaveALimit)
{
	CertMonitor monitor;
	for (size_t i = 0; i < CertMonitor::MAX_EVENTS + 10; ++i)
	{
		monitor.OnRefused("host" + std::to_string(i), nullptr, "expired");
	}
	const CertMonitor::State state = monitor.GetState();
	BOOST_CHECK_EQUAL(state.connections.size(), CertMonitor::MAX_CONNECTIONS);
	BOOST_CHECK_EQUAL(state.events.size(), CertMonitor::MAX_EVENTS);
	BOOST_CHECK_EQUAL(state.connections.back().host, "host" + std::to_string(CertMonitor::MAX_EVENTS + 9));
}

BOOST_AUTO_TEST_SUITE_END()
