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

#include "VersionCheck.h"

#include "Json.h"
#include "Log.h"
#include "Util.h"

#include <algorithm>
#include <array>
#include <exception>
#include <string_view>

namespace VersionCheck
{

namespace
{

constexpr const char* REPOSITORY = "https://api.github.com/repos/isarrider/nzbget";
constexpr const char* BRANCH = "develop";
constexpr int64_t MAX_COMMITS = 50; // the newest ones, in one answer
constexpr int MAX_LOOKUPS = 10;		// GitHub allows only 60 questions per hour
constexpr size_t SHORT_COMMIT = 8;	// as in cmake/BuildInfo.cmake

// The same rule as in webui/updates.js: everything that is not known here counts as a part of the program.
bool IsPartOfProgram(const std::string& filename)
{
	const bool inMainFolder = filename.find('/') == std::string::npos;
	return !(inMainFolder && (filename.ends_with(".md") || filename.starts_with("."))) &&
		std::ranges::none_of(std::array{"docs/", "tests/", "docker/", ".github/"},
			[&filename](const char* folder) { return filename.starts_with(folder); });
}

// Throws an exception if the answer is not JSON or has another content than expected, see FindNewer.
Json::JsonValue Get(const Fetch& fetch, const std::string& path)
{
	const std::optional<std::string> answer = fetch(std::string(REPOSITORY) + path);
	std::optional<Json::JsonValue> json = answer ? Json::Deserialize(std::string_view(*answer)) : std::nullopt;
	if (!json)
	{
		throw std::runtime_error("no answer");
	}
	return std::move(*json);
}

std::string Text(const Json::JsonValue& value)
{
	return std::string(value.as_string());
}

bool ChangesProgram(const Fetch& fetch, const std::string& sha)
{
	const Json::JsonValue commit = Get(fetch, "/commits/" + sha);
	const Json::JsonArray& files = commit.at("files").as_array();
	return std::ranges::any_of(files, [](const Json::JsonValue& file) { return IsPartOfProgram(Text(file.at("filename"))); });
}

// GitHub gives the time in UTC, the date in Util::BuildInfo() is the one where the change was merged.
std::string LocalDate(const std::string& time)
{
	tm parts{};
	if (sscanf(time.c_str(), "%4d-%2d-%2dT%2d:%2d:%2dZ", &parts.tm_year, &parts.tm_mon, &parts.tm_mday, &parts.tm_hour,
			   &parts.tm_min, &parts.tm_sec) != 6)
	{
		return time;
	}
	parts.tm_year -= 1900;
	parts.tm_mon--;
	const time_t seconds = Util::Timegm(&parts);
	tm local{};
#ifdef WIN32
	localtime_s(&local, &seconds);
#else
	localtime_r(&seconds, &local);
#endif
	char date[16];
	strftime(date, sizeof(date), "%Y-%m-%d", &local);
	return date;
}

// Page with the newest nzbget.exe that GitHub has built, if it has the change at "position" of the list.
std::string FindDownload(const Fetch& fetch, const Json::JsonArray& commits, size_t position)
{
	const Json::JsonValue answer =
		Get(fetch, std::string("/actions/workflows/windows.yml/runs?branch=") + BRANCH + "&status=success&per_page=1");
	const Json::JsonArray& runs = answer.at("workflow_runs").as_array();
	if (runs.empty())
	{
		return "";
	}
	const std::string builtFrom = Text(runs[0].at("head_sha"));
	for (size_t i = 0; i <= position; ++i) // the newest one is the first in the list
	{
		if (Text(commits[i].at("sha")) == builtFrom)
		{
			return Text(runs[0].at("html_url"));
		}
	}
	return "";
}

std::optional<Version> Find(const std::string& commit, bool withDownload, const Fetch& fetch)
{
	// The first page also has all changed files. The second one does not have them, but the same numbers.
	const Json::JsonValue comparison = Get(fetch, "/compare/" + commit + "..." + BRANCH + "?per_page=1&page=2");
	const int64_t newer = comparison.at("ahead_by").to_number<int64_t>();
	if (newer <= 0)
	{
		return std::nullopt;
	}

	const Json::JsonValue answer = Get(fetch, std::string("/commits?sha=") + BRANCH + "&per_page=" +
		std::to_string(std::min(newer, MAX_COMMITS)));
	const Json::JsonArray& commits = answer.as_array();
	int lookups = 0;
	for (size_t i = 0; i < commits.size() && lookups < MAX_LOOKUPS; ++i)
	{
		// Each change of the fork is a pull request, its number is in the text of the merge.
		constexpr std::string_view MERGE = "Merge pull request ";
		const std::string message = Text(commits[i].at("commit").at("message"));
		if (!message.starts_with(MERGE))
		{
			continue;
		}
		const std::string number = message.substr(MERGE.size(), message.find(' ', MERGE.size()) - MERGE.size()); // "#205"
		const std::string sha = Text(commits[i].at("sha"));
		++lookups;
		if (ChangesProgram(fetch, sha))
		{
			const std::string date = LocalDate(Text(commits[i].at("commit").at("committer").at("date")));
			return Version{number + ", " + date + ", " + sha.substr(0, SHORT_COMMIT),
				withDownload ? FindDownload(fetch, commits, i) : ""};
		}
	}
	return std::nullopt;
}

} // namespace

std::optional<Version> FindNewer(const std::string& build, bool withDownload, const Fetch& fetch)
{
	constexpr std::string_view SEPARATOR = ", ";
	const size_t last = build.rfind(SEPARATOR);
	const std::string commit = last == std::string::npos ? "" : build.substr(last + SEPARATOR.size());
	if (commit.size() < 7 || commit.find_first_not_of("0123456789abcdef") != std::string::npos)
	{
		return std::nullopt; // built without git
	}
	try
	{
		return Find(commit, withDownload, fetch);
	}
	catch (const std::exception& e)
	{
		// also if the commit is not on GitHub, because somebody has built it on the own computer
		detail("Could not check for a newer version: %s", e.what());
		return std::nullopt;
	}
}

} // namespace VersionCheck
