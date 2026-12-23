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

#ifndef WINHTTPDOWNLOAD_H
#define WINHTTPDOWNLOAD_H

#include <string>

// Downloads a small file with WinHTTP, the HTTP client that is part of Windows.
//
// It is used only for the file with the root certificates (CertBundle.h), because the network code of NZBGet
// cannot check a certificate without that file. WinHTTP checks it against the certificates of Windows.
//
// Blocks until the file is complete or fails; every step has a time limit, so a computer without internet
// connection does not wait forever. Files larger than maxSize are refused.
// Returns false and sets error if anything fails. content is then empty.
bool WinHttpDownload(const std::string& url, size_t maxSize, std::string& content, std::string& error);

#endif
