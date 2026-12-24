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

#include "CertBundle.h"
#include "FileSystem.h"
#include "Util.h"

#include <algorithm>
#include <utility>

#include <openssl/bio.h>
#include <openssl/err.h>
#include <openssl/pem.h>
#include <openssl/x509.h>

namespace network::CertBundle
{

namespace
{

// Calls use for every certificate in the text. Returns their number, or -1 if one of them is damaged.
template <typename Use> int ForEachCertificate(std::string_view content, Use use)
{
	const std::unique_ptr<BIO, decltype(&BIO_free)> bio(
		BIO_new_mem_buf(content.data(), static_cast<int>(content.size())), &BIO_free);
	if (!bio)
	{
		return -1;
	}

	ERR_clear_error();
	int count = 0;
	while (X509* certificate = PEM_read_bio_X509(bio.get(), nullptr, nullptr, nullptr))
	{
		use(certificate);
		X509_free(certificate);
		++count;
	}

	// The loop always ends with an error. "No start line" means that there is no further certificate, which is
	// the normal end of the text. Any other error is a damaged certificate, e.g. in a file that was cut off.
	const unsigned long lastError = ERR_peek_last_error();
	const bool endOfText = ERR_GET_LIB(lastError) == ERR_LIB_PEM && ERR_GET_REASON(lastError) == PEM_R_NO_START_LINE;
	ERR_clear_error();

	return endOfText ? count : -1;
}

} // namespace

bool IsMissing(bool certCheck, const std::string& certStore, const std::string& appDir)
{
	const std::string defaultPath = appDir + PATH_SEPARATOR + "cacert.pem";
	return certCheck && FileSystem::SameFilename(certStore.c_str(), defaultPath.c_str()) &&
		   !FileSystem::FileExists(certStore.c_str()) && !FileSystem::DirectoryExists(certStore.c_str());
}

bool IsValid(std::string_view content)
{
	return !content.empty() && content.size() <= MAX_SIZE && ForEachCertificate(content, [](X509*) {}) >= MIN_CERTIFICATES;
}

std::time_t ToTime(const ASN1_TIME* time)
{
	tm parts{};
	return time && ASN1_TIME_to_tm(time, &parts) == 1 ? Util::Timegm(&parts) : 0;
}

Facts Describe(std::string_view content, std::time_t now)
{
	Facts facts;
	if (content.size() > MAX_SIZE)
	{
		return facts;
	}
	facts.count = std::max(0, ForEachCertificate(content, [&](X509* certificate)
		{ facts.expired += ToTime(X509_get0_notAfter(certificate)) < now ? 1 : 0; }));

	// The curl project writes the date at the top: "## Certificate data from Mozilla as of: Tue Dec  2 04:12:02 2026 GMT"
	constexpr std::string_view INTRO = "from Mozilla as of: ";
	const size_t start = content.substr(0, 1000).find(INTRO);
	if (start != std::string_view::npos)
	{
		const std::string date(content.substr(start + INTRO.size(), 24));
		char month[4] = "";
		tm parts{};
		if (sscanf(date.c_str(), "%*3s %3s %2d %2d:%2d:%2d %4d", month, &parts.tm_mday, &parts.tm_hour, &parts.tm_min,
				   &parts.tm_sec, &parts.tm_year) == 6)
		{
			const size_t index = std::string_view("JanFebMarAprMayJunJulAugSepOctNovDec").find(month);
			if (index != std::string_view::npos && index % 3 == 0 && parts.tm_year >= 2000)
			{
				parts.tm_mon = static_cast<int>(index / 3);
				parts.tm_year -= 1900;
				facts.issued = Util::Timegm(&parts);
			}
		}
	}
	return facts;
}

Certificates Load(const Download& download, std::string builtIn)
{
	Certificates result;
	if (!download(result.content, result.error))
	{
		result.content = std::move(builtIn);
	}
	else if (!IsValid(result.content))
	{
		result.error = "the downloaded file is not a list of root certificates";
		result.content = std::move(builtIn);
	}
	else
	{
		result.downloaded = true;
	}
	return result;
}

std::shared_ptr<X509_STORE> MakeStore(std::string_view content)
{
	std::shared_ptr<X509_STORE> store(X509_STORE_new(), &X509_STORE_free);
	// The store takes its own reference to each certificate.
	const int count =
		store ? ForEachCertificate(content, [&](X509* certificate) { X509_STORE_add_cert(store.get(), certificate); }) : -1;
	return count > 0 ? store : nullptr;
}

} // namespace network::CertBundle
