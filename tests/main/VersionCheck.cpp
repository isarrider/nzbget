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

#include <map>
#include <string>
#include <vector>

#include "daemon/main/VersionCheck.h"

namespace
{

constexpr const char* OLD_BUILD = "#204, 2026-12-27, 7f0ad9f5";
const std::string REPOSITORY = "https://api.github.com/repos/isarrider/nzbget";

// A GitHub with these answers. Everything else gets no answer.
struct GitHub
{
	std::map<std::string, std::string> answers;
	std::vector<std::string> questions;

	void Compare(int newer)
	{
		answers["/compare/7f0ad9f5...develop?per_page=1&page=2"] = "{\"ahead_by\": " + std::to_string(newer) + ", \"behind_by\": 0}";
	}

	void Commits(const std::string& commits) { answers["/commits?sha=develop&per_page=3"] = "[" + commits + "]"; }

	static std::string Commit(const std::string& sha, const std::string& message)
	{
		return "{\"sha\": \"" + sha + "\", \"commit\": {\"message\": \"" + message +
			"\", \"committer\": {\"date\": \"2026-12-27T12:00:00Z\"}}}";
	}

	void Files(const std::string& sha, const std::string& file)
	{
		answers["/commits/" + sha] = "{\"files\": [{\"filename\": \"FORK.md\"}, {\"filename\": \"" + file + "\"}]}";
	}

	void Exe(const std::string& sha)
	{
		answers["/actions/workflows/windows.yml/runs?branch=develop&status=success&per_page=1"] =
			"{\"workflow_runs\": [{\"head_sha\": \"" + sha + "\", \"html_url\": \"https://github.com/run/1\"}]}";
	}

	VersionCheck::Result FindNewer(const std::string& build = OLD_BUILD, bool withDownload = false)
	{
		return VersionCheck::FindNewer(build, withDownload, [this](const std::string& url) -> std::optional<std::string>
		{
			questions.push_back(url);
			BOOST_REQUIRE(url.starts_with(REPOSITORY));
			const auto answer = answers.find(url.substr(REPOSITORY.size()));
			return answer == answers.end() ? std::nullopt : std::optional(answer->second);
		});
	}
};

using VersionCheck::Status;

GitHub WithNewVersion()
{
	GitHub gitHub;
	gitHub.Compare(3);
	gitHub.Commits(GitHub::Commit("cccccccccccc", "Merge pull request #206 from isarrider/docs/fork") + "," +
		GitHub::Commit("bbbbbbbbbbbb", "Fix it") + "," +
		GitHub::Commit("4904abeb1234", "Merge pull request #205 from isarrider/bugfix/x\\n\\nTitle"));
	gitHub.Files("cccccccccccc", "docs/api/API.md");
	gitHub.Files("4904abeb1234", "daemon/main/nzbget.cpp");
	return gitHub;
}

} // namespace

BOOST_AUTO_TEST_SUITE(VersionCheckTest)

BOOST_AUTO_TEST_CASE(NewerVersionIsTheLastChangeOfTheProgram)
{
	GitHub gitHub = WithNewVersion();
	const auto newer = gitHub.FindNewer();
	BOOST_CHECK(newer.status == Status::Newer);
	BOOST_CHECK_EQUAL(newer.build, "#205, 2026-12-27, 4904abeb"); // #206 is only documentation
	BOOST_CHECK_EQUAL(newer.download, "");
	BOOST_CHECK_EQUAL(gitHub.questions.size(), 4);
}

BOOST_AUTO_TEST_CASE(DownloadIsOnlyShownIfItHasTheNewVersion)
{
	GitHub gitHub = WithNewVersion();
	gitHub.Exe("4904abeb1234");
	BOOST_CHECK_EQUAL(gitHub.FindNewer(OLD_BUILD, true).download, "https://github.com/run/1");
	gitHub.Exe("cccccccccccc"); // built later, so it has the change too
	BOOST_CHECK_EQUAL(gitHub.FindNewer(OLD_BUILD, true).download, "https://github.com/run/1");
	gitHub.Exe("7f0ad9f51234");
	BOOST_CHECK_EQUAL(gitHub.FindNewer(OLD_BUILD, true).download, "");
}

BOOST_AUTO_TEST_CASE(LatestIfThereIsNoNewerVersion)
{
	GitHub gitHub;
	gitHub.Compare(0);
	BOOST_CHECK(gitHub.FindNewer().status == Status::Latest);
	BOOST_CHECK_EQUAL(gitHub.questions.size(), 1);

	gitHub = WithNewVersion();
	gitHub.Files("4904abeb1234", "tests/main/main.cmake"); // the program would be the same
	BOOST_CHECK(gitHub.FindNewer().status == Status::Latest);
}

BOOST_AUTO_TEST_CASE(UnknownWithoutAnAnswer)
{
	GitHub gitHub;
	BOOST_CHECK(gitHub.FindNewer().status == Status::Unknown);

	gitHub = WithNewVersion();
	gitHub.answers["/commits/cccccccccccc"] = "<html>Service unavailable</html>";
	BOOST_CHECK(gitHub.FindNewer().status == Status::Unknown);

	gitHub = WithNewVersion();
	gitHub.answers["/commits?sha=develop&per_page=3"] = "{\"message\": \"API rate limit exceeded\"}";
	BOOST_CHECK(gitHub.FindNewer().status == Status::Unknown);
}

BOOST_AUTO_TEST_CASE(NothingIsAskedWithoutACommit)
{
	GitHub gitHub;
	BOOST_CHECK(gitHub.FindNewer("").status == Status::Unknown);
	BOOST_CHECK(gitHub.FindNewer("my-branch").status == Status::Unknown);
	BOOST_CHECK(gitHub.questions.empty());
}

BOOST_AUTO_TEST_SUITE_END()
