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

#include "RootCertificates.h"

#include <algorithm>
#include <chrono>
#include <future>
#include <mutex>
#include <set>
#include <utility>
#include <vector>

#include "AsyncRuntime.h"
#include "CertBundle.h"
#include "CertMonitor.h"
#include "Log.h"
#include "NetworkComponent.h"
#include "NntpComponent.h"
#include "Options.h"
#include "ServerPool.h"
#include "TlsSocket.h"
#include "Util.h"
#ifdef WIN32
#include "EmbeddedWebUi.h"
#include "WinHttpDownload.h"
#endif

namespace RootCertificates
{

namespace
{

using network::CertMonitor;
namespace CertBundle = network::CertBundle;

// The downloaded certificates. Kept until the program ends: a reload after changed settings creates everything else
// again, but must not download them once more. Empty after a failed download, so a reload tries again.
std::mutex g_downloadMutex;
std::string g_downloaded;
time_t g_downloadTime = 0;

// Longer than a server needs to answer, shorter than a person wants to wait for the button.
constexpr std::chrono::seconds CHECK_TIMEOUT{10};

void SetSource(CertMonitor::Source source, const std::string& content, time_t downloaded)
{
	CertMonitor::Instance().SetRoots({source, downloaded, CertBundle::Describe(content, Util::CurrentTime())});
}

bool Download(std::string& content, std::string& error)
{
#ifdef WIN32
	return WinHttpDownload(CertBundle::URL, CertBundle::MAX_SIZE, content, error);
#else
	error = "only possible on Windows";
	return false;
#endif
}

std::string GetBuiltIn()
{
	std::string content;
#ifdef WIN32
	if (const EmbeddedWebUi::Asset* asset = EmbeddedWebUi::GetCertificates())
	{
		EmbeddedWebUi::Unpack(*asset, content);
	}
#endif
	return content;
}

// Call with g_downloadMutex locked.
void KeepDownloaded(const std::string& content)
{
	g_downloaded = content;
	g_downloadTime = Util::CurrentTime();
	SetSource(CertMonitor::Source::Downloaded, content, g_downloadTime);

	info("Root certificates downloaded, they are kept in memory");
	CertMonitor::Instance().AddEvent(CertMonitor::Kind::Good,
		"Downloaded: " + std::to_string(content.size() / 1024) + " KB, " +
		std::to_string(CertMonitor::Instance().GetRoots().facts.count) + " certificates");
}

} // namespace

void Load(Options& options, bool serverMode)
{
	CertMonitor& monitor = CertMonitor::Instance();
	if (!options.GetCertCheck())
	{
		SetSource(CertMonitor::Source::Off, "", 0);
		return;
	}

#ifdef WIN32
	// Only for the running server: the other modes (remote control, checking a signature during an update) must
	// not wait for a download.
	const std::string certStore = options.GetCertStore();
	if (serverMode && CertBundle::IsMissing(true, certStore, options.GetAppDir()))
	{
		std::lock_guard<std::mutex> lock(g_downloadMutex);
		if (!g_downloaded.empty())
		{
			options.SetCertificates(g_downloaded);
			SetSource(CertMonitor::Source::Downloaded, g_downloaded, g_downloadTime);
			return;
		}

		info("%s not found, downloading root certificates from %s", certStore.c_str(), CertBundle::URL);
		monitor.AddEvent(CertMonitor::Kind::Info, "cacert.pem not found, downloading from " + std::string(CertBundle::URL));

		CertBundle::Certificates certificates = CertBundle::Load(&Download, GetBuiltIn());
		if (certificates.downloaded)
		{
			KeepDownloaded(certificates.content);
		}
		else if (!certificates.content.empty())
		{
			warn("Could not download root certificates: %s. Using the copy built into the program",
				 certificates.error.c_str());
			monitor.AddEvent(CertMonitor::Kind::Bad,
				"Download failed: " + certificates.error + ". Using the copy built into the program");
			SetSource(CertMonitor::Source::BuiltIn, certificates.content, 0);
		}
		else
		{
			error("Could not download root certificates: %s. Encrypted connections will fail. Please save %s as %s",
				  certificates.error.c_str(), CertBundle::URL, certStore.c_str());
			monitor.AddEvent(CertMonitor::Kind::Bad, "Download failed: " + certificates.error);
			SetSource(CertMonitor::Source::Missing, "", 0);
		}
		options.SetCertificates(std::move(certificates.content));
		return;
	}
#else
	(void)serverMode;
	(void)monitor;
#endif

	SetSource(CertMonitor::Source::File, "", 0);
}

bool Refresh(std::string& error)
{
	CertMonitor& monitor = CertMonitor::Instance();
	// Two clicks at the same time: the second one waits and then downloads again, that does no harm.
	std::lock_guard<std::mutex> lock(g_downloadMutex);

	const CertMonitor::Source source = monitor.GetRoots().source;
	if (source == CertMonitor::Source::File || source == CertMonitor::Source::Off)
	{
		error = "The certificates are not downloaded by NZBGet";
		return false;
	}

	const CertBundle::Certificates certificates = CertBundle::Load(&Download, "");
	std::shared_ptr<X509_STORE> store = CertBundle::MakeStore(certificates.content);
	if (!certificates.downloaded || !store)
	{
		error = certificates.error;
		warn("Could not download root certificates: %s", error.c_str());
		monitor.AddEvent(CertMonitor::Kind::Bad, "Download failed: " + error);
		return false;
	}

	KeepDownloaded(certificates.content);
	TlsSocket::SetCertStore(store);
	g_App.load()->GetComponent<network::NetworkComponent>().SetCertStore(std::move(store));
	return true;
}

void CheckServers()
{
	std::vector<std::future<void>> checks;
	std::set<std::string> hosts;
	for (const auto& server : *g_ServerPool->GetServers())
	{
		const std::string host = server->GetHost();
		// Often two servers in the settings have the same address, e.g. with different accounts.
		if (!server->GetActive() || !server->GetTls() || host.empty() || !hosts.insert(host).second)
		{
			continue;
		}

		// Without user name and password: only the certificate is of interest, and a login could go over the limit of
		// connections of the account. The answer of the server after the encryption has started does not matter.
		network::nntp::ServerCheck check{
			.host = host,
			.cipher = server->GetCipher(),
			.timeout = CHECK_TIMEOUT,
			.dialTimeout = CHECK_TIMEOUT,
			.port = server->GetPort(),
			.verification = static_cast<network::CertVerification>(server->GetCertVerificationLevel()),
			.tls = true};
		// One thread each: a server that does not answer must not hold up the others.
		checks.push_back(std::async(std::launch::async,
			[check = std::move(check)]
			{
				const network::nntp::SessionOutcome result =
					g_App.load()->GetComponent<network::nntp::NntpComponent>().TestServer(check);
				// A refused certificate is already in the log, see TlsTransport.
				if (result.phase == network::nntp::Phase::Connect && !result.Ok() &&
					result.error != network::Error::TlsVerifyFailed)
				{
					CertMonitor::Instance().AddEvent(CertMonitor::Kind::Bad,
						result.Describe("server", check.host));
				}
			}));
	}
	for (std::future<void>& check : checks)
	{
		check.get();
	}
	CertMonitor::Instance().AddEvent(CertMonitor::Kind::Info,
		checks.empty() ? "No active news server uses encryption" : "Servers checked: " + std::to_string(checks.size()));
}

} // namespace RootCertificates
