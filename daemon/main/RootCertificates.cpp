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
#include <optional>
#include <set>
#include <utility>
#include <vector>

#include "AsyncRuntime.h"
#include "CertBundle.h"
#include "CertMonitor.h"
#include "FileSystem.h"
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

// For each step of a connection. Much longer than a server needs to answer. The start of the program waits for the check,
// so a server that is down must not hold it up for long.
constexpr std::chrono::seconds CHECK_TIMEOUT{4};

void SetSource(CertMonitor::Source source, const std::string& content, time_t downloaded, const std::string& file = "")
{
	CertMonitor::Instance().SetRoots({source, downloaded, CertBundle::Describe(content, Util::CurrentTime()), file});
}

#ifndef WIN32
// Reads the root certificates of the system. The first one is the file that the installer of NZBGet puts next to the
// program, the others are the places in the usual distributions, macOS and BSD.
std::string LoadFromSystem(const std::string& appDir, std::string& path)
{
	for (const std::string& candidate : {appDir + "/cacert.pem", std::string("/usr/share/nzbget/cacert.pem"),
		std::string("/etc/ssl/certs/ca-certificates.crt"), std::string("/etc/pki/tls/certs/ca-bundle.crt"),
		std::string("/etc/ssl/ca-bundle.pem"), std::string("/etc/ssl/cert.pem"),
		std::string("/usr/local/share/certs/ca-root-nss.crt")})
	{
		CharBuffer content;
		if (FileSystem::FileExists(candidate.c_str()) &&
			FileSystem::FileSize(candidate.c_str()) <= static_cast<int64>(CertBundle::MAX_SIZE) &&
			FileSystem::LoadFileIntoBuffer(candidate.c_str(), content, false))
		{
			std::string text(static_cast<const char*>(content), static_cast<size_t>(content.Size()));
			if (CertBundle::MakeStore(text))
			{
				path = candidate;
				return text;
			}
		}
	}
	return {};
}
#endif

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

// In QueueDir: a few words about each news server, to notice changes between two starts. Nothing secret, no certificates.
std::mutex g_historyMutex;
std::string g_historyFile; // that was loaded
std::string g_historySaved; // its content

void LoadHistory()
{
	std::lock_guard<std::mutex> lock(g_historyMutex);
	const std::string file = std::string(g_Options->GetQueueDir()) + PATH_SEPARATOR + "newsservers";
	if (file == g_historyFile)
	{
		return; // a reload, everything is still in memory
	}
	g_historyFile = file;
	g_historySaved.clear();
	CharBuffer content;
	if (FileSystem::FileExists(file.c_str()) && FileSystem::FileSize(file.c_str()) <= 1024 * 1024 &&
		FileSystem::LoadFileIntoBuffer(file.c_str(), content, false))
	{
		g_historySaved.assign(static_cast<const char*>(content), static_cast<size_t>(content.Size()));
	}
	CertMonitor::Instance().LoadHistory(g_historySaved);
}

void SaveHistory()
{
	std::lock_guard<std::mutex> lock(g_historyMutex);
	const std::string text = CertMonitor::Instance().SaveHistory();
	if (g_historyFile.empty() || text == g_historySaved)
	{
		return;
	}
	// The old file stays until the new one is complete.
	const std::string temp = g_historyFile + ".new";
	if (FileSystem::SaveBufferIntoFile(temp.c_str(), text.data(), static_cast<int>(text.size())) &&
		FileSystem::MoveFileOver(temp.c_str(), g_historyFile.c_str()))
	{
		g_historySaved = text;
	}
	else
	{
		warn("Could not save %s: %s", g_historyFile.c_str(), *FileSystem::GetLastErrorMessage());
	}
}

// A proxy on the same computer, which does the encryption itself.
bool IsThisComputer(const std::string& host)
{
	return host == "localhost" || host == "::1" || host.starts_with("127.");
}

// Returns true if an encrypted connection was possible, with a certificate that was accepted or does not have to be.
bool CheckServer(const network::nntp::ServerCheck& check, const std::string& name)
{
	const network::nntp::SessionOutcome result =
		g_App.load()->GetComponent<network::nntp::NntpComponent>().TestServer(check);
	// The later phases are reached only after the encryption has started.
	if (result.Ok() || result.phase != network::nntp::Phase::Connect)
	{
		return true;
	}

	const std::string text = result.Describe("news server " + name, check.host);
	if (result.error == network::Error::TlsVerifyFailed)
	{
		// Already remembered with the reason, see TlsTransport.
		const std::optional<CertMonitor::Connection> last = CertMonitor::Instance().GetEncrypted(check.host);
		warn("The certificate of news server %s (%s) was refused, nothing is downloaded from it: %s", name.c_str(),
			check.host.c_str(), last && !last->reason.empty() ? last->reason.c_str() : text.c_str());
	}
	else if (result.error == network::Error::TlsHandshakeFailed)
	{
		CertMonitor::Instance().OnFailed(check.host, "the server does not offer it on port " + std::to_string(check.port));
		warn("News server %s (%s) offers no encrypted connection on port %i, nothing is downloaded from it", name.c_str(),
			check.host.c_str(), check.port);
	}
	else
	{
		// Not reachable: this says nothing about its encryption.
		CertMonitor::Instance().AddEvent(CertMonitor::Kind::Bad, text);
		warn("%s", text.c_str());
	}
	return false;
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
	// The other modes (remote control, checking a signature during an update) must not wait for a download.
	if (!serverMode)
	{
		std::string builtIn = GetBuiltIn();
		SetSource(builtIn.empty() ? CertMonitor::Source::Missing : CertMonitor::Source::BuiltIn, builtIn, 0);
		options.SetCertificates(std::move(builtIn));
		return;
	}

	std::lock_guard<std::mutex> lock(g_downloadMutex);
	if (!g_downloaded.empty())
	{
		options.SetCertificates(g_downloaded);
		SetSource(CertMonitor::Source::Downloaded, g_downloaded, g_downloadTime);
		return;
	}

	info("Downloading root certificates from %s", CertBundle::URL);
	monitor.AddEvent(CertMonitor::Kind::Info, "Downloading root certificates from " + std::string(CertBundle::URL));

	CertBundle::Certificates certificates = CertBundle::Load(&Download, GetBuiltIn());
	if (certificates.downloaded)
	{
		KeepDownloaded(certificates.content);
	}
	else if (!certificates.content.empty())
	{
		warn("Could not download root certificates: %s. Using the copy built into the program", certificates.error.c_str());
		monitor.AddEvent(CertMonitor::Kind::Bad,
			"Download failed: " + certificates.error + ". Using the copy built into the program");
		SetSource(CertMonitor::Source::BuiltIn, certificates.content, 0);
	}
	else
	{
		error("Could not download root certificates: %s. Encrypted connections will fail until \"Download again\" in the "
			"web-interface works, click on the seal in the top bar", certificates.error.c_str());
		monitor.AddEvent(CertMonitor::Kind::Bad, "Download failed: " + certificates.error);
		SetSource(CertMonitor::Source::Missing, "", 0);
	}
	options.SetCertificates(std::move(certificates.content));
#else
	(void)serverMode;
	std::string file;
	std::string content = LoadFromSystem(options.GetAppDir(), file);
	if (content.empty())
	{
		error("Could not find root certificates. Encrypted connections will fail. Please install the package "
			"\"ca-certificates\" of your system");
		monitor.AddEvent(CertMonitor::Kind::Bad, "No root certificates found on this system");
		SetSource(CertMonitor::Source::Missing, "", 0);
	}
	else
	{
		SetSource(CertMonitor::Source::File, content, 0, file);
	}
	options.SetCertificates(std::move(content));
#endif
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
	CertMonitor& monitor = CertMonitor::Instance();
	monitor.ForgetPlain();
	LoadHistory();

	std::set<std::string> hosts;
	for (const auto& server : *g_ServerPool->GetServers())
	{
		if (server->GetActive() && server->GetTls() && !Util::EmptyStr(server->GetHost()))
		{
			hosts.insert(server->GetHost());
		}
	}
	monitor.Watch(std::move(hosts));

	std::vector<std::future<bool>> checks;
	hosts.clear();
	int plain = 0;
	for (const auto& server : *g_ServerPool->GetServers())
	{
		const std::string host = server->GetHost();
		if (!server->GetActive() || host.empty())
		{
			continue;
		}
		if (!server->GetTls())
		{
			if (!IsThisComputer(host))
			{
				++plain;
				monitor.OnPlain(host);
				warn("News server %s (%s) is used without encryption: user name, password and downloads can be read on the "
					"way. Turn on the option \"Encryption\" of this server", server->GetName(), host.c_str());
			}
			continue;
		}
		// Often two servers in the settings have the same address, e.g. with different accounts.
		if (!hosts.insert(host).second)
		{
			continue;
		}

		// Without user name and password: only the encryption is of interest, and a login could go over the limit of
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
			[check = std::move(check), name = std::string(server->GetName())] { return CheckServer(check, name); }));
	}

	int encrypted = 0;
	for (std::future<bool>& check : checks)
	{
		encrypted += check.get() ? 1 : 0;
	}

	const int all = static_cast<int>(checks.size()) + plain;
	if (all > 0)
	{
		const std::string text = "News servers checked: " + std::to_string(encrypted) + " of " + std::to_string(all) +
			" with an encrypted connection";
		info("%s", text.c_str());
		monitor.AddEvent(encrypted == all ? CertMonitor::Kind::Good : CertMonitor::Kind::Bad, text);
	}
	SaveHistory();
}

void ConfirmChanges(time_t until)
{
	CertMonitor::Instance().ConfirmChanges(until);
	SaveHistory();
}

int CountUnsafeServers()
{
	const CertMonitor& monitor = CertMonitor::Instance();
	std::set<std::string> plain;
	std::set<std::string> broken;
	for (const auto& server : *g_ServerPool->GetServers())
	{
		const std::string host = server->GetHost();
		if (!server->GetActive() || host.empty())
		{
			continue;
		}
		if (!server->GetTls())
		{
			if (!IsThisComputer(host))
			{
				plain.insert(host);
			}
			continue;
		}
		const std::optional<CertMonitor::Connection> last = monitor.GetEncrypted(host);
		if (last && (last->verdict == CertMonitor::Verdict::Refused || last->verdict == CertMonitor::Verdict::Failed))
		{
			broken.insert(host);
		}
	}
	return static_cast<int>(plain.size() + broken.size());
}

} // namespace RootCertificates
