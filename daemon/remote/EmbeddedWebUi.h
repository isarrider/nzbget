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

#ifndef EMBEDDEDWEBUI_H
#define EMBEDDEDWEBUI_H

// The web-interface built into the program.
//
// At build time cmake/GenerateEmbeddedWebUi.cmake turns every file of the "webui" folder into a byte array
// (see cmake/webui.cmake, option EMBED_WEBUI). If they are built in, the web-server uses only these copies and
// ignores WebDir, so files on disk can neither be needed nor change the web-interface.
//
// This header is kept free of other project headers: the generated data file includes it without the
// precompiled header.

#include <cstddef>
#include <string>
#include <string_view>

namespace EmbeddedWebUi
{

// One file built into the program.
struct Asset
{
	// Path relative to the web-interface folder with '/' as separator, e.g. "lib/jquery.min.js".
	const char* path;
	// Stored bytes: the gzip stream of the file if gzipped is true, else the file as it is.
	const unsigned char* data;
	// Number of stored bytes in data.
	size_t size;
	// Size of the original file, before compression.
	size_t originalSize;
	// True if data is a gzip stream (the format of HTTP "Content-Encoding: gzip").
	bool gzipped;
	// ETag for HTTP caching: start of the SHA-256 of the original content, without quotes.
	const char* etag;
};

// True if the program was built with the web-interface (EMBED_WEBUI=ON).
bool IsAvailable();

// Finds a file of the web-interface by its path relative to the web-interface folder ("index.html",
// "lib/jquery.min.js"). A leading '/' is ignored. Returns nullptr if there is no such file.
// The configuration template is not one of these files, so it can never be requested over HTTP.
const Asset* FindWebFile(std::string_view path);

// The built-in configuration template, or nullptr if the program was built without it. It is nzbget.conf; on
// Windows with the settings for Windows (cmake/WindowsConfigTemplate.cmake), the same file the setup installs.
const Asset* GetConfigTemplate();

// The built-in root certificates (cacert.pem), or nullptr if the program was built without them. Used on Windows
// if neither the file nor a download is available, see CertBundle.h.
const Asset* GetCertificates();

// Writes the built-in configuration template to a file, replacing its content if it exists.
// Returns false if the program was built without the template or the file cannot be written.
bool WriteConfigTemplate(const char* filename);

// Puts the original content of the file into out: copied, or unpacked if the file is stored gzipped.
// Returns false if a gzipped file cannot be unpacked (corrupt data, or a build without zlib).
bool Unpack(const Asset& asset, std::string& out);

// The generated data (EmbeddedWebUiData.cpp). Not for use outside EmbeddedWebUi.cpp and tests.
namespace Data
{
// Files sorted by path (strcmp order), FILE_COUNT entries; nullptr if the build has none.
extern const Asset* const FILES;
extern const size_t FILE_COUNT;
// The configuration template, or nullptr.
extern const Asset* const CONFIG_TEMPLATE;
// The root certificates, or nullptr.
extern const Asset* const CERTIFICATES;
} // namespace Data

} // namespace EmbeddedWebUi

#endif
