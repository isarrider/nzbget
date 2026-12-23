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

#include <functional>
#include <string>
#include <string_view>

// Installs the file with the root certificates (cacert.pem) if it is missing.
//
// NZBGet checks the certificates of news servers and websites against this file (options CertCheck and
// CertStore). The Windows setup puts it next to nzbget.exe. If only nzbget.exe was copied to a computer the
// file is missing, and then every encrypted connection fails.
//
// The download itself is passed in as a function: it cannot use the network code of NZBGet, which needs this
// file to check the certificate of the download server. On Windows it is WinHttpDownload, which uses the
// certificates of Windows. This also allows to test everything else on every system.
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

// True if the file should be downloaded. All of this must be true:
//   - certificates are checked at all (certCheck)
//   - certStore is the default of NZBGet, "cacert.pem" in the program folder. A path chosen by the user is
//     never filled: it may be a store with other certificates on a drive that is not connected right now, and
//     the program must not start to trust other certificates because of that.
//   - there is nothing at that path. An existing file is never replaced, not even an empty one.
bool IsMissing(bool certCheck, const std::string& certStore, const std::string& appDir);

// True if the text is a complete list of certificates: every entry can be read, and there are enough of them.
// This refuses error pages and files cut off in the middle of a certificate.
bool IsValid(std::string_view content);

// Downloads the file, checks it and writes it to path. The file appears there complete or not at all: it is
// written under another name first and then renamed. Returns false and sets error if anything fails.
bool Install(const std::string& path, const Download& download, std::string& error);

} // namespace network::CertBundle

#endif
