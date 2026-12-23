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

#include <memory>

#include <openssl/bio.h>
#include <openssl/err.h>
#include <openssl/pem.h>
#include <openssl/x509.h>

namespace network::CertBundle
{

bool IsMissing(bool certCheck, const std::string& certStore, const std::string& appDir)
{
	const std::string defaultPath = appDir + PATH_SEPARATOR + "cacert.pem";
	return certCheck && FileSystem::SameFilename(certStore.c_str(), defaultPath.c_str()) &&
		   !FileSystem::FileExists(certStore.c_str()) && !FileSystem::DirectoryExists(certStore.c_str());
}

bool IsValid(std::string_view content)
{
	if (content.empty() || content.size() > MAX_SIZE)
	{
		return false;
	}

	const std::unique_ptr<BIO, decltype(&BIO_free)> bio(BIO_new_mem_buf(content.data(), static_cast<int>(content.size())),
														&BIO_free);
	if (!bio)
	{
		return false;
	}

	ERR_clear_error();
	int count = 0;
	while (X509* certificate = PEM_read_bio_X509(bio.get(), nullptr, nullptr, nullptr))
	{
		X509_free(certificate);
		++count;
	}

	// The loop always ends with an error. "No start line" means that there is no further certificate, which is
	// the normal end of the file. Any other error is a damaged certificate, e.g. in a file that was cut off.
	const unsigned long lastError = ERR_peek_last_error();
	const bool endOfFile = ERR_GET_LIB(lastError) == ERR_LIB_PEM && ERR_GET_REASON(lastError) == PEM_R_NO_START_LINE;
	ERR_clear_error();

	return endOfFile && count >= MIN_CERTIFICATES;
}

bool Install(const std::string& path, const Download& download, std::string& error)
{
	std::string content;
	if (!download(content, error))
	{
		return false;
	}
	if (!IsValid(content))
	{
		error = "the downloaded file is not a list of root certificates";
		return false;
	}

	const std::string tempPath = path + ".new";
	if (!FileSystem::SaveBufferIntoFile(tempPath.c_str(), content.data(), static_cast<int>(content.size())) ||
		!FileSystem::MoveFile(tempPath.c_str(), path.c_str()))
	{
		// Read before the cleanup, which would change it.
		const CString reason = FileSystem::GetLastErrorMessage();
		error = std::string("could not write the file: ") + (reason ? *reason : "unknown error");
		FileSystem::DeleteFile(tempPath.c_str());
		return false;
	}
	return true;
}

} // namespace network::CertBundle
