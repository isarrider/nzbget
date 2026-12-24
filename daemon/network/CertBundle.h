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

#ifndef CERTBUNDLE_H
#define CERTBUNDLE_H

#include <ctime>
#include <functional>
#include <string>
#include <string_view>

#include <openssl/x509.h>

#include <memory>

// The root certificates, with which NZBGet checks the certificates of news servers and websites (option CertCheck).
//
// On Windows they are downloaded at every start and kept in memory only: nothing is written to disk, and no file is read,
// so nobody can exchange them there. If the download fails, e.g. because the computer starts before its network is
// ready, a copy built into the program is used. Other systems have the certificates already, see RootCertificates.cpp.
//
// The download itself is passed in as a function: it cannot use the network code of NZBGet, which needs the
// certificates to check the download server. On Windows it is WinHttpDownload, which uses the certificates of
// Windows. This also allows to test everything else on every system.
namespace network::CertBundle
{

// The certificates of Mozilla in the format needed here, published by the curl project. The Windows build
// takes the file for the setup from the same address (platforms/windows/build.ps1).
inline constexpr const char* URL = "https://curl.se/ca/cacert.pem";

// The file has about 220 KB. The limit only stops a wrong answer from filling the memory.
inline constexpr size_t MAX_SIZE = size_t{4} * 1024 * 1024;

// The file has more than 100 certificates. Fewer than this is not the file of Mozilla.
inline constexpr int MIN_CERTIFICATES = 50;

// Gets the file from the network. Returns false and sets error if that is not possible.
using Download = std::function<bool(std::string& content, std::string& error)>;

// True if the text is a complete list of certificates: every entry can be read, and there are enough of them.
// This refuses error pages and files cut off in the middle of a certificate.
bool IsValid(std::string_view content);

// What the panel behind the seal in the web-interface shows about the list.
struct Facts
{
	int count = 0;			// number of certificates, 0 if the list cannot be read
	int expired = 0;		// how many of them are expired
	std::time_t issued = 0; // when Mozilla published the list; 0 if the file does not tell
};
Facts Describe(std::string_view content, std::time_t now);

// Converts the time in a certificate. Returns 0 if it cannot be read.
std::time_t ToTime(const ASN1_TIME* time);

struct Certificates
{
	// The certificates as text, the content of cacert.pem. Empty if there are none at all.
	std::string content;
	// True if content was downloaded, false if it is the built-in copy.
	bool downloaded = false;
	// Why the download was not used. Empty if it was.
	std::string error;
};

// Downloads the certificates. If that fails, or if the result is not a valid list, takes the built-in copy.
// builtIn may be empty: programs not built by platforms/windows/build.ps1 have no copy.
Certificates Load(const Download& download, std::string builtIn);

// Makes the store for OpenSSL from the text. Returns nullptr if it contains no certificate.
std::shared_ptr<X509_STORE> MakeStore(std::string_view content);

} // namespace network::CertBundle

#endif
