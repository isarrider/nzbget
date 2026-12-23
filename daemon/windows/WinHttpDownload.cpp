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

#include "WinHttpDownload.h"

#include <algorithm>
#include <memory>
#include <type_traits>
#include <vector>

#include <winhttp.h>

namespace
{

// WinHTTP handles are closed when they go out of scope, in reverse order of opening.
struct HandleCloser
{
	void operator()(HINTERNET handle) const { WinHttpCloseHandle(handle); }
};
using Handle = std::unique_ptr<std::remove_pointer_t<HINTERNET>, HandleCloser>;

// Time limits in milliseconds. The download happens at the start of the program, which waits for it.
constexpr int RESOLVE_TIMEOUT = 5000;
constexpr int CONNECT_TIMEOUT = 5000;
constexpr int SEND_TIMEOUT = 5000;
constexpr int RECEIVE_TIMEOUT = 10000;

// Not in the headers of older Windows SDKs.
constexpr DWORD PROTOCOL_TLS1_2 = 0x00000800;
constexpr DWORD PROTOCOL_TLS1_3 = 0x00002000;

// Must be called directly after the failed function: it reads the last error of the thread.
bool Fail(const char* step, std::string& error)
{
	const DWORD code = GetLastError();
	error = std::string(step) + " failed (";
	switch (code)
	{
		case ERROR_WINHTTP_NAME_NOT_RESOLVED:
			error += "server name not found, is there an internet connection?";
			break;
		case ERROR_WINHTTP_CANNOT_CONNECT:
		case ERROR_WINHTTP_CONNECTION_ERROR:
			error += "no connection to the server";
			break;
		case ERROR_WINHTTP_TIMEOUT:
			error += "timeout";
			break;
		case ERROR_WINHTTP_SECURE_FAILURE:
		case ERROR_WINHTTP_SECURE_CHANNEL_ERROR:
			error += "the certificate of the server is not trusted by Windows, or no common encryption";
			break;
		default:
			error += "WinHTTP";
			break;
	}
	error += ", error " + std::to_string(code) + ")";
	return false;
}

// The value of a numeric response header, or -1 if the header is missing.
long long QueryNumber(HINTERNET request, DWORD header)
{
	DWORD value = 0;
	DWORD size = sizeof(value);
	return WinHttpQueryHeaders(request, header | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &value, &size,
							   WINHTTP_NO_HEADER_INDEX)
			   ? static_cast<long long>(value)
			   : -1;
}

} // namespace

bool WinHttpDownload(const std::string& url, size_t maxSize, std::string& content, std::string& error)
{
	content.clear();

	// The address is a constant with ASCII characters only, so the simple conversion is correct.
	const std::wstring wideUrl(url.begin(), url.end());
	URL_COMPONENTS parts{};
	parts.dwStructSize = sizeof(parts);
	// Length -1 asks for pointers into wideUrl instead of copies.
	parts.dwHostNameLength = static_cast<DWORD>(-1);
	parts.dwUrlPathLength = static_cast<DWORD>(-1);
	if (!WinHttpCrackUrl(wideUrl.c_str(), 0, 0, &parts))
	{
		return Fail("reading the address", error);
	}
	const std::wstring host(parts.lpszHostName, parts.dwHostNameLength);
	const std::wstring path(parts.lpszUrlPath, parts.dwUrlPathLength);
	const bool secure = parts.nScheme == INTERNET_SCHEME_HTTPS;

	const Handle session(WinHttpOpen(L"nzbget", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
									 WINHTTP_NO_PROXY_BYPASS, 0));
	if (!session)
	{
		return Fail("starting the download", error);
	}
	WinHttpSetTimeouts(session.get(), RESOLVE_TIMEOUT, CONNECT_TIMEOUT, SEND_TIMEOUT, RECEIVE_TIMEOUT);

	// Windows 7 and 8 use only older TLS versions unless asked. Windows versions without TLS 1.3 refuse the
	// whole value if it is included, therefore the second try.
	DWORD protocols = PROTOCOL_TLS1_2 | PROTOCOL_TLS1_3;
	if (!WinHttpSetOption(session.get(), WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols, sizeof(protocols)))
	{
		protocols = PROTOCOL_TLS1_2;
		WinHttpSetOption(session.get(), WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols, sizeof(protocols));
	}

	const Handle connection(WinHttpConnect(session.get(), host.c_str(), parts.nPort, 0));
	if (!connection)
	{
		return Fail("connecting", error);
	}
	// The checks of the server certificate stay at their defaults: all are on. Redirects from https to http
	// are refused by default too.
	const Handle request(WinHttpOpenRequest(connection.get(), L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER,
											WINHTTP_DEFAULT_ACCEPT_TYPES, secure ? WINHTTP_FLAG_SECURE : 0));
	if (!request)
	{
		return Fail("preparing the request", error);
	}
	if (!WinHttpSendRequest(request.get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
		!WinHttpReceiveResponse(request.get(), nullptr))
	{
		return Fail("the request", error);
	}

	const long long status = QueryNumber(request.get(), WINHTTP_QUERY_STATUS_CODE);
	if (status != HTTP_STATUS_OK)
	{
		error = "the server answered with status " + std::to_string(status);
		return false;
	}
	const long long expectedSize = QueryNumber(request.get(), WINHTTP_QUERY_CONTENT_LENGTH);

	std::vector<char> buffer(size_t{64} * 1024);
	std::string received;
	for (;;)
	{
		DWORD count = 0;
		if (!WinHttpReadData(request.get(), buffer.data(), static_cast<DWORD>(buffer.size()), &count))
		{
			return Fail("receiving the file", error);
		}
		if (count == 0)
		{
			break; // end of the file
		}
		if (received.size() + count > maxSize)
		{
			error = "the file is larger than expected";
			return false;
		}
		received.append(buffer.data(), count);
	}

	// A connection that ends early can look like the end of the file.
	if (expectedSize >= 0 && static_cast<long long>(received.size()) != expectedSize)
	{
		error = "the file is incomplete";
		return false;
	}

	content = std::move(received);
	return true;
}
