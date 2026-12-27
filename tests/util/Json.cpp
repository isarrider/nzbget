/*
 *  This file is part of nzbget. See <https://nzbget.com>.
 *
 *  Copyright (C) 2023-2026 Denis <denis@nzbget.com>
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
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */


#include "nzbget.h"

#include <boost/test/unit_test.hpp>
#include <string>
#include "Json.h"
#include "Util.h"

BOOST_AUTO_TEST_SUITE(UtilTest)

BOOST_AUTO_TEST_CASE(JsonDeserializeTest)
{
	{
		std::string validJSON = "{\"name\": \"John\", \"secondName\": \"Doe\"}";
		std::stringstream is;
		is << validJSON;

		{
			auto res = Json::Deserialize(is);
			BOOST_CHECK(res.has_value());
		}

		{
			auto res = Json::Deserialize(validJSON);
			BOOST_CHECK(res.has_value());
		}

		std::string invalidJSON = "{\"name\": \"John\", \"secondName\":}";

		is.clear();
		is << invalidJSON;

		{
			auto res = Json::Deserialize(is);
			BOOST_CHECK(!res.has_value());
		}

		{
			auto res = Json::Deserialize(invalidJSON);
			BOOST_CHECK(!res.has_value());
		}
	}
}

BOOST_AUTO_TEST_CASE(JsonDecodeTest)
{
    {
        const char* json = "Test \\\"quoted\\\" text";
        const char* expected = "Test \"quoted\" text";
        char* testString = strdup(json);
        WebUtil::JsonDecode(testString);
        BOOST_CHECK(strcmp(testString, expected) == 0);
        free(testString);
    }

    {
        const char* json = "Test \\u0026 ampersand";
        const char* expected = "Test & ampersand";
        char* testString = strdup(json);
        WebUtil::JsonDecode(testString);
        BOOST_CHECK(strcmp(testString, expected) == 0);
        free(testString);
    }


    {
        const char* json = "Test \\u0026 \\u0026 \\u0026";
        const char* expected = "Test & & &";
        char* testString = strdup(json);
        WebUtil::JsonDecode(testString);
        BOOST_CHECK(strcmp(testString, expected) == 0);
        free(testString);
    }

    {
        const char* json = "Test \\\"quote\\\" \\u0026 \\n newline";
        const char* expected = "Test \"quote\" & \n newline";
        char* testString = strdup(json);
        WebUtil::JsonDecode(testString);
        BOOST_CHECK(strcmp(testString, expected) == 0);
        free(testString);
    }
}

// Many programs send everything that is not ASCII as a code, e.g. Python and PHP.
BOOST_AUTO_TEST_CASE(JsonDecodeUnicodeTest)
{
	const auto decode = [](std::string text)
	{
		WebUtil::JsonDecode(text.data());
		return std::string(text.c_str());
	};
	BOOST_CHECK_EQUAL(decode("a\\u0041b"), "aAb");
	BOOST_CHECK_EQUAL(decode("M\\u00fcnchen \\u00DF"), "M\xc3\xbcnchen \xc3\x9f");
	BOOST_CHECK_EQUAL(decode("5 \\u20ac"), "5 \xe2\x82\xac");
	BOOST_CHECK_EQUAL(decode("\\ud83d\\ude00!"), "\xf0\x9f\x98\x80!"); // two codes for one character
	BOOST_CHECK_EQUAL(decode("\\ud83d!"), "?!"); // only one half
	BOOST_CHECK_EQUAL(decode("\\ud83d\\u0041"), "?A");
}

BOOST_AUTO_TEST_CASE(JsonEncodeUnicodeTest)
{
	for (const std::string text : {"M\xc3\xbcnchen", "5 \xe2\x82\xac", "\xf0\x9f\x98\x80", "\xf4\x8f\xbf\xbf", "\xf0\x90\x80\x80"})
	{
		CString encoded = WebUtil::JsonEncode(text.c_str());
		WebUtil::JsonDecode(encoded);
		BOOST_CHECK_EQUAL(std::string(*encoded), text);
	}
	BOOST_CHECK_EQUAL(std::string(*WebUtil::JsonEncode("\xf0\x9f\x98\x80")), "\\ud83d\\ude00");
}

BOOST_AUTO_TEST_SUITE_END()
