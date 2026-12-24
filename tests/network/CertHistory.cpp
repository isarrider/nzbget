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

#include <string>

#include "daemon/network/CertHistory.h"

using network::CertHistory;
using What = CertHistory::What;

namespace
{

CertHistory::Seen Server(const std::string& organization, const std::string& protocol = "TLSv1.3", bool checked = true,
	std::time_t validUntil = 1000)
{
	return {"news.example.com", organization, protocol, checked, validUntil};
}

} // namespace

BOOST_AUTO_TEST_SUITE(NetworkTest)

BOOST_AUTO_TEST_CASE(CertHistory_NoChange)
{
	CertHistory history;
	BOOST_CHECK(history.Compare(Server("DigiCert Inc"), 1).changes.empty()); // the first time
	BOOST_CHECK(history.Compare(Server("DigiCert Inc"), 2).changes.empty());
	BOOST_CHECK(history.Compare(Server("DigiCert, Inc."), 3).changes.empty()); // only written in another way
	BOOST_CHECK(!history.Compare(Server("DigiCert Inc"), 4).renewed);

	// renewed by the same issuer
	const CertHistory::Result renewed = history.Compare(Server("DigiCert Inc", "TLSv1.3", true, 2000), 5);
	BOOST_CHECK(renewed.changes.empty());
	BOOST_CHECK(renewed.renewed);
	// another machine of the same provider still has the old one
	BOOST_CHECK(!history.Compare(Server("DigiCert Inc"), 6).renewed);
	BOOST_CHECK(!history.Compare(Server("DigiCert Inc", "TLSv1.3", true, 2000), 7).renewed);
}

BOOST_AUTO_TEST_CASE(CertHistory_ChangeStaysUntilConfirmed)
{
	CertHistory history;
	history.Compare(Server("Let's Encrypt"), 1);

	const CertHistory::Result result = history.Compare(Server("Other", "TLSv1.2", false), 10);
	BOOST_REQUIRE_EQUAL(result.changes.size(), 3);
	BOOST_CHECK(result.changes[0].what == What::Issuer);
	BOOST_CHECK_EQUAL(result.changes[0].before, "Let's Encrypt");
	BOOST_CHECK_EQUAL(result.changes[0].now, "Other");
	BOOST_CHECK(result.changes[1].what == What::Protocol);
	BOOST_CHECK_EQUAL(result.changes[1].before, "TLSv1.3");
	BOOST_CHECK(result.changes[2].what == What::Check);

	// reported only once, also if the server is as before again
	BOOST_CHECK(history.Compare(Server("Other", "TLSv1.2", false), 11).changes.empty());
	BOOST_CHECK(history.Compare(Server("Let's Encrypt"), 12).changes.empty());
	BOOST_CHECK_EQUAL(history.GetChanges("news.example.com").size(), 3);

	// not seen by anyone: found again after a restart
	CertHistory restarted;
	restarted.Load(history.Save());
	BOOST_CHECK(restarted.GetChanges("news.example.com").empty());
	BOOST_CHECK_EQUAL(restarted.Compare(Server("Other", "TLSv1.2", false), 13).changes.size(), 3);

	// a change after the dialog was shown is not confirmed with it
	history.Confirm(9);
	BOOST_CHECK_EQUAL(history.GetChanges("news.example.com").size(), 3);
	history.Confirm(10);
	BOOST_CHECK(history.GetChanges("news.example.com").empty());

	// now both issuers are known
	BOOST_CHECK(history.Compare(Server("Other", "TLSv1.2", false), 14).changes.empty());
	BOOST_CHECK(history.Compare(Server("Let's Encrypt", "TLSv1.3", false), 15).changes.empty());
	restarted.Load(history.Save());
	BOOST_CHECK(restarted.Compare(Server("Other", "TLSv1.2", false), 16).changes.empty());
	BOOST_CHECK(restarted.Compare(Server("Let's Encrypt"), 17).changes.empty());
}

BOOST_AUTO_TEST_CASE(CertHistory_RefusedInBetween)
{
	CertHistory history;
	history.OnProblem("news.example.com", "expired"); // never worked before
	BOOST_CHECK(history.Compare(Server("A"), 1).changes.empty());

	history.OnProblem("news.example.com", "expired");
	BOOST_CHECK(history.GetChanges("news.example.com").empty()); // not yet, that is a problem and no change
	const CertHistory::Result result = history.Compare(Server("A"), 2);
	BOOST_REQUIRE_EQUAL(result.changes.size(), 1);
	BOOST_CHECK(result.changes[0].what == What::Refused);
	BOOST_CHECK_EQUAL(result.changes[0].before, "expired");
	BOOST_CHECK(history.Compare(Server("A"), 3).changes.empty());
}

BOOST_AUTO_TEST_CASE(CertHistory_BadFile)
{
	CertHistory history;
	const std::string first = "nzbget news server encryption 1\n";
	for (const std::string& text : {std::string(), std::string("\n\n"), std::string("something else\nhost\t1\t1\tTLSv1.3\tA\n"),
		first, first + "\n", first + "host", first + "host\t1\t1\tTLSv1.3\n", first + "\t1\t1\tTLSv1.3\tA\n",
		first + "host\t1\t1\tTLSv1.3" + std::string(50, '\t') + "\n"})
	{
		history.Load(text);
		BOOST_CHECK_EQUAL(history.Save(), first);
	}
	history.Load(first + "bad\nhost\tx\t1\tTLSv1.3\tA\tB\n");
	BOOST_CHECK_EQUAL(history.Save(), first + "host\t0\t1\tTLSv1.3\tA\tB\n");
}

BOOST_AUTO_TEST_SUITE_END()
