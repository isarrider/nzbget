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

#ifndef VERSIONCHECK_H
#define VERSIONCHECK_H

#include <functional>
#include <optional>
#include <string>

/// Asks GitHub at the start if this fork has a newer version than the running program. The page of the web-interface
/// (updates.js) does the same with more details, but only when it is open.
namespace VersionCheck
{

/// Gets the content of an address. Nothing if there was no answer.
using Fetch = std::function<std::optional<std::string>(const std::string& url)>;

enum class Status
{
	Unknown, // the program was not built from a commit on GitHub, or GitHub does not answer
	Latest,
	Newer // there is a newer version
};

struct Result
{
	Status status{Status::Unknown};
	// Of the newer version:
	std::string build;	  // like Util::BuildInfo(), e.g. "#205, 2026-12-27, 4904abeb"
	std::string download; // page with its nzbget.exe; empty if there is none yet, or not asked for
};

/// "build" is the text from Util::BuildInfo() of the running program. Changes that are only documentation or tests do not
/// count, because the program would be the same.
Result FindNewer(const std::string& build, bool withDownload, const Fetch& fetch);

} // namespace VersionCheck

#endif // VERSIONCHECK_H
