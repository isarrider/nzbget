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

#include <filesystem>
#include <fstream>
#include <sstream>

#include <openssl/ec.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/x509.h>

#include "daemon/network/CertBundle.h"

using namespace network;

namespace
{

// One self-signed certificate as PEM text, made once per test run.
const std::string& Certificate()
{
	static const std::string pem = []
	{
		// The long way to make a key, because LibreSSL has no EVP_PKEY_Q_keygen.
		EVP_PKEY* key = nullptr;
		EVP_PKEY_CTX* keyContext = EVP_PKEY_CTX_new_id(EVP_PKEY_EC, nullptr);
		EVP_PKEY_keygen_init(keyContext);
		EVP_PKEY_CTX_set_ec_paramgen_curve_nid(keyContext, NID_X9_62_prime256v1);
		EVP_PKEY_keygen(keyContext, &key);
		EVP_PKEY_CTX_free(keyContext);
		X509* certificate = X509_new();
		ASN1_INTEGER_set(X509_get_serialNumber(certificate), 1);
		X509_gmtime_adj(X509_getm_notBefore(certificate), 0);
		X509_gmtime_adj(X509_getm_notAfter(certificate), 3600);
		X509_set_pubkey(certificate, key);
		X509_sign(certificate, key, EVP_sha256());

		BIO* bio = BIO_new(BIO_s_mem());
		PEM_write_bio_X509(bio, certificate);
		char* data = nullptr;
		const long size = BIO_get_mem_data(bio, &data);
		std::string text(data, static_cast<size_t>(size));
		BIO_free(bio);
		X509_free(certificate);
		EVP_PKEY_free(key);
		return text;
	}();
	return pem;
}

// Looks like the real file: a comment at the start, and a name above each certificate.
std::string Bundle(int count)
{
	std::string text = "##\n## Bundle of CA Root Certificates\n##\n";
	for (int i = 0; i < count; ++i)
	{
		text += "\nRoot " + std::to_string(i) + "\n=======\n" + Certificate();
	}
	return text;
}

std::string ReadFile(const std::filesystem::path& path)
{
	std::ifstream in(path, std::ios::binary);
	std::ostringstream content;
	content << in.rdbuf();
	return content.str();
}

// An empty directory that stands in for the program folder.
struct ProgramFolder
{
	std::filesystem::path dir = std::filesystem::temp_directory_path() / "nzbget-test-certbundle";
	std::filesystem::path file = dir / "cacert.pem";

	ProgramFolder()
	{
		std::filesystem::remove_all(dir);
		std::filesystem::create_directories(dir);
	}
	~ProgramFolder() { std::filesystem::remove_all(dir); }

	size_t FileCount() const
	{
		return static_cast<size_t>(
			std::distance(std::filesystem::directory_iterator(dir), std::filesystem::directory_iterator()));
	}
};

} // namespace

BOOST_AUTO_TEST_SUITE(NetworkTest)

// Downloaded only if certificates are checked, the path is the default one, and nothing is there.
BOOST_AUTO_TEST_CASE(CertBundle_IsMissing)
{
	ProgramFolder folder;
	const std::string dir = folder.dir.string();

	BOOST_CHECK(CertBundle::IsMissing(true, folder.file.string(), dir));

	BOOST_CHECK(!CertBundle::IsMissing(false, folder.file.string(), dir));
	BOOST_CHECK(!CertBundle::IsMissing(true, "", dir));
	// paths chosen by the user
	BOOST_CHECK(!CertBundle::IsMissing(true, (folder.dir / "company.pem").string(), dir));
	BOOST_CHECK(!CertBundle::IsMissing(true, (folder.dir / "certs" / "cacert.pem").string(), dir));

	std::ofstream(folder.file).close(); // an existing file is left alone, even if it is empty
	BOOST_CHECK(!CertBundle::IsMissing(true, folder.file.string(), dir));
	std::filesystem::remove(folder.file);
	std::filesystem::create_directory(folder.file);
	BOOST_CHECK(!CertBundle::IsMissing(true, folder.file.string(), dir));
}

BOOST_AUTO_TEST_CASE(CertBundle_IsValid)
{
	const std::string good = Bundle(CertBundle::MIN_CERTIFICATES);
	BOOST_CHECK(CertBundle::IsValid(good));

	BOOST_CHECK(!CertBundle::IsValid(""));
	BOOST_CHECK(!CertBundle::IsValid("<html><body>Please log in to the hotel WiFi</body></html>"));
	BOOST_CHECK(!CertBundle::IsValid(Bundle(CertBundle::MIN_CERTIFICATES - 1)));
	// cut off in the middle of the last certificate, although enough others are complete
	const std::string more = Bundle(CertBundle::MIN_CERTIFICATES + 1);
	BOOST_CHECK(!CertBundle::IsValid(std::string_view(more).substr(0, more.size() - 100)));
	BOOST_CHECK(!CertBundle::IsValid(good + std::string(CertBundle::MAX_SIZE, '\n')));
}

BOOST_AUTO_TEST_CASE(CertBundle_InstallWritesTheFile)
{
	ProgramFolder folder;
	const std::string good = Bundle(CertBundle::MIN_CERTIFICATES);
	std::string error;

	BOOST_CHECK(CertBundle::Install(
		folder.file.string(), [&](std::string& content, std::string&) { content = good; return true; }, error));
	BOOST_CHECK_EQUAL(error, "");
	BOOST_CHECK(ReadFile(folder.file) == good);
	BOOST_CHECK_EQUAL(folder.FileCount(), 1U); // no temporary file is left
}

// Whatever goes wrong, there is a reason to show and no file, so the next start tries again.
BOOST_AUTO_TEST_CASE(CertBundle_InstallFailures)
{
	ProgramFolder folder;
	std::string error;

	BOOST_CHECK(!CertBundle::Install(
		folder.file.string(), [](std::string&, std::string& reason) { reason = "no connection"; return false; }, error));
	BOOST_CHECK_EQUAL(error, "no connection");

	error.clear();
	BOOST_CHECK(!CertBundle::Install(
		folder.file.string(), [](std::string& content, std::string&) { content = "<html>"; return true; }, error));
	BOOST_CHECK(!error.empty());
	BOOST_CHECK_EQUAL(folder.FileCount(), 0U);

	error.clear();
	BOOST_CHECK(!CertBundle::Install(
		(folder.dir / "missing" / "cacert.pem").string(),
		[](std::string& content, std::string&) { content = Bundle(CertBundle::MIN_CERTIFICATES); return true; }, error));
	BOOST_CHECK(error.starts_with("could not write the file: "));
	BOOST_CHECK_EQUAL(folder.FileCount(), 0U);
}

BOOST_AUTO_TEST_SUITE_END()
