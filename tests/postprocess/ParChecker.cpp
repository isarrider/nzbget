/*
 *  This file is part of nzbget. See <https://nzbget.com>.
 *
 *  Copyright (C) 2015-2016 Andrey Prygunkov <hugbug@users.sourceforge.net>
 *  Copyright (C) 2024-2026 Denis <denis@nzbget.com>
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
#include "Options.h"
#include "ParChecker.h"
#include "FileSystem.h"

BOOST_AUTO_TEST_SUITE(PostprocessTest)

static const fs::path CURR_DIR = fs::current_path();
static const fs::path TEST_DATA_DIR = CURR_DIR / "parchecker";

class ParCheckerMock : public ParChecker
{
public:
	explicit ParCheckerMock(const fs::path& workingDir, const fs::path& dataDir = TEST_DATA_DIR);
	void Execute();
	/// "testfile.dat" is made of articles with this size. Those with an "x" in "articles" have failed, there are zeros in the file.
	void SetArticles(int size, const std::string& articles);
	const std::vector<std::string>& GetMessages() const { return m_messages; }
	void CorruptFile(const char* filename, int offset);
	uint64 GetObservedBlockSize() const { return m_observedBlockSize; }
	/// Called when more repair files are needed. Returns true if some are on the way.
	void SetOnRequest(std::function<bool()> onRequest) { m_onRequest = std::move(onRequest); }
	/// The folder of a duplicate in the history.
	void SetDupeDir(const fs::path& dupeDir) { m_dupeDir = dupeDir; }
	~ParCheckerMock() override
	{
		fs::remove_all(m_workingDir);
	}

protected:
	void PrintMessage(Message::EKind, const char* format, ...) override
	{
		char text[1024];
		va_list args;
		va_start(args, format);
		vsnprintf(text, sizeof(text), format, args);
		va_end(args);
		std::lock_guard guard(m_messagesMutex); // the files are checked by several threads
		m_messages.emplace_back(text);
	}
	bool RequestMorePars(int blockNeeded, int* blockFound) override
	{
		m_observedBlockSize = GetBlockSize();
		return m_onRequest && m_onRequest();
	}
	EFileStatus FindFileCrc(const char* filename, uint32* crc, SegmentList* segments) override;
	void RequestDupeSources(DupeSourceList* dupeSourceList) override
	{
		if (!m_dupeDir.empty())
		{
			dupeSourceList->emplace_back(1, m_dupeDir.string().c_str());
		}
	}

private:
	uint32 CalcFileCrc(const char* filename);
	const fs::path& m_workingDir;
	SegmentList m_segments;
	std::mutex m_messagesMutex;
	std::vector<std::string> m_messages;
	uint64 m_observedBlockSize = 0;
	std::function<bool()> m_onRequest;
	fs::path m_dupeDir;
};

ParCheckerMock::ParCheckerMock(const fs::path& workingDir, const fs::path& dataDir) : m_workingDir(workingDir)
{
	SetDestDir(m_workingDir.string().c_str());
	fs::remove_all(m_workingDir);
	fs::copy(dataDir, m_workingDir);
}

void ParCheckerMock::Execute()
{
	ParChecker::Execute();
}

void ParCheckerMock::CorruptFile(const char* filename, int offset)
{
	const fs::path fullfilename =m_workingDir / filename;

	FILE* file = fopen(fullfilename.string().c_str(), FOPEN_RBP);
	BOOST_REQUIRE(file != nullptr);

	fseek(file, offset, SEEK_SET);
	char b = 0;
	int written = fwrite(&b, 1, 1, file);
	BOOST_REQUIRE(written == 1);

	fclose(file);
}

void ParCheckerMock::SetArticles(int size, const std::string& articles)
{
	std::fstream file(m_workingDir / "testfile.dat", std::ios::in | std::ios::out | std::ios::binary);
	int64 offset = 0;
	for (const char article : articles)
	{
		std::vector<char> data(size);
		file.seekg(offset);
		file.read(data.data(), size);
		data.resize(static_cast<size_t>(file.gcount()));
		file.clear();
		if (article == 'x')
		{
			m_segments.emplace_back(false, 0, 0, 0);
			std::fill(data.begin(), data.end(), '\0');
			file.seekp(offset);
			file.write(data.data(), data.size());
		}
		else
		{
			Crc32 crc;
			crc.Append(reinterpret_cast<uchar*>(data.data()), static_cast<int>(data.size()));
			m_segments.emplace_back(true, offset, static_cast<int>(data.size()), crc.Finish());
		}
		offset += data.size();
	}
}

ParCheckerMock::EFileStatus ParCheckerMock::FindFileCrc(const char* filename, uint32* crc, SegmentList* segments)
{
	if (!m_segments.empty() && !strcmp(filename, "testfile.dat"))
	{
		*segments = m_segments;
		return ParChecker::fsPartial;
	}
	const fs::path crcFileName = m_workingDir / "crc.txt";
	std::ifstream sm(crcFileName.string().c_str());
	std::string smfilename, smcrc;
	while (!sm.eof())
	{
		sm >> smfilename >> smcrc;
		if (smfilename == filename)
		{
			*crc = strtoul(smcrc.c_str(), nullptr, 16);
			const fs::path file = m_workingDir / filename;
			uint32 realCrc = CalcFileCrc(file.string().c_str());
			return *crc == realCrc ? ParChecker::fsSuccess : ParChecker::fsUnknown;
		}
	}
	return ParChecker::fsUnknown;
}

uint32 ParCheckerMock::CalcFileCrc(const char* filename)
{
	FILE* infile = fopen(filename, FOPEN_RB);
	BOOST_REQUIRE(infile);

	CharBuffer buffer(1024 * 64);
	Crc32 downloadCrc;

	int cnt = buffer.Size();
	while (cnt == buffer.Size())
	{
		cnt = (int)fread(buffer, 1, buffer.Size(), infile);
		downloadCrc.Append((uchar*)(char*)buffer, cnt);
	}

	fclose(infile);

	return downloadCrc.Finish();
}

BOOST_AUTO_TEST_CASE(RepairNoNeedTest)
{
	Options::CmdOptList cmdOpts;
	cmdOpts.push_back("ParRepair=no");
	Options options(&cmdOpts, nullptr);

	const fs::path testFile = CURR_DIR / "RepairNoNeedTest";
	ParCheckerMock parChecker(testFile);
	parChecker.Execute();

	BOOST_CHECK_EQUAL(parChecker.GetStatus(), ParChecker::psRepairNotNeeded);
	BOOST_CHECK_EQUAL(parChecker.GetParFull(), true);
}

BOOST_AUTO_TEST_CASE(RepairPossibleTest)
{
	Options::CmdOptList cmdOpts;
	cmdOpts.push_back("ParRepair=no");
	Options options(&cmdOpts, nullptr);

	const fs::path testFile = CURR_DIR / "RepairPossibleTest";
	ParCheckerMock parChecker(testFile);
	parChecker.CorruptFile("testfile.dat", 20000);
	parChecker.Execute();

	BOOST_CHECK_EQUAL(parChecker.GetStatus(), ParChecker::psRepairPossible);
	BOOST_CHECK_EQUAL(parChecker.GetParFull(), true);
}

BOOST_AUTO_TEST_CASE(RepairSuccessfulTest)
{
	Options::CmdOptList cmdOpts;
	cmdOpts.push_back("ParRepair=yes");
	Options options(&cmdOpts, nullptr);

	const fs::path testFile = CURR_DIR / "RepairSuccessfulTest";
	ParCheckerMock parChecker(testFile);
	
	parChecker.CorruptFile("testfile.dat", 20000);
	parChecker.Execute();

	BOOST_CHECK_EQUAL(parChecker.GetStatus(), ParChecker::psRepaired);
	BOOST_CHECK_EQUAL(parChecker.GetParFull(), true);
}

BOOST_AUTO_TEST_CASE(RepairFailedTest)
{
	Options::CmdOptList cmdOpts;
	cmdOpts.push_back("ParRepair=no");
	Options options(&cmdOpts, nullptr);

	const fs::path testFile = CURR_DIR / "RepairSuccessfulTest";
	ParCheckerMock parChecker(testFile);
	parChecker.CorruptFile("testfile.dat", 20000);
	parChecker.CorruptFile("testfile.dat", 30000);
	parChecker.CorruptFile("testfile.dat", 40000);
	parChecker.CorruptFile("testfile.dat", 50000);
	parChecker.CorruptFile("testfile.dat", 60000);
	parChecker.CorruptFile("testfile.dat", 70000);
	parChecker.CorruptFile("testfile.dat", 80000);
	parChecker.Execute();

	BOOST_CHECK_EQUAL(parChecker.GetStatus(), ParChecker::psFailed);
	BOOST_CHECK_EQUAL(parChecker.GetParFull(), true);
}

// The repair files are still being downloaded when they are needed.
BOOST_AUTO_TEST_CASE(RepairFileComesLaterTest)
{
	Options::CmdOptList cmdOpts;
	cmdOpts.push_back("ParRepair=yes");
	Options options(&cmdOpts, nullptr);

	const fs::path workingDir = CURR_DIR / "RepairFileComesLaterTest";
	ParCheckerMock parChecker(workingDir);
	parChecker.CorruptFile("testfile.dat", 20000);
	fs::create_directory(workingDir / "later");
	for (const char* name : {"testfile.vol00+1.PAR2", "testfile.vol01+2.PAR2", "testfile.vol03+3.PAR2"})
	{
		fs::rename(workingDir / name, workingDir / "later" / name);
	}

	int requests = 0;
	std::thread download;
	parChecker.SetOnRequest([&]
	{
		if (++requests == 1)
		{
			download = std::thread([&]
			{
				std::this_thread::sleep_for(std::chrono::milliseconds(50));
				const fs::path file = workingDir / "testfile.vol00+1.PAR2";
				fs::rename(workingDir / "later/testfile.vol00+1.PAR2", file);
				parChecker.AddParFile(file.string().c_str());
			});
		}
		return true;
	});
	parChecker.Execute();
	if (download.joinable())
	{
		download.join();
	}

	BOOST_CHECK_EQUAL(requests, 1);
	BOOST_CHECK_EQUAL(parChecker.GetStatus(), ParChecker::psRepaired);
}

// The only repair file is deleted from the queue at the same moment as the par-check requests it. Without a new look at the
// queue the par-check would wait forever.
BOOST_AUTO_TEST_CASE(RepairFileIsDeletedDuringTheRequestTest)
{
	Options::CmdOptList cmdOpts;
	cmdOpts.push_back("ParRepair=yes");
	Options options(&cmdOpts, nullptr);

	const fs::path workingDir = CURR_DIR / "RepairFileIsDeletedDuringTheRequestTest";
	ParCheckerMock parChecker(workingDir);
	parChecker.CorruptFile("testfile.dat", 20000);
	for (const char* name : {"testfile.vol00+1.PAR2", "testfile.vol01+2.PAR2", "testfile.vol03+3.PAR2"})
	{
		fs::remove(workingDir / name);
	}

	int requests = 0;
	parChecker.SetOnRequest([&]
	{
		parChecker.QueueChanged();
		return ++requests == 1;
	});
	parChecker.Execute();

	BOOST_CHECK_EQUAL(requests, 2);
	BOOST_CHECK_EQUAL(parChecker.GetStatus(), ParChecker::psFailed);
}

// The data is there, but the file has another name. With "ParScan=extended" the par-check has to look into all files.
BOOST_AUTO_TEST_CASE(DataInFileWithOtherNameTest)
{
	Options::CmdOptList cmdOpts;
	cmdOpts.push_back("ParRepair=yes");
	cmdOpts.push_back("ParQuick=no");
	cmdOpts.push_back("ParScan=extended");
	Options options(&cmdOpts, nullptr);

	const fs::path workingDir = CURR_DIR / "DataInFileWithOtherNameTest";
	ParCheckerMock parChecker(workingDir);
	parChecker.CorruptFile("testfile.dat", 20000); // the par-rename does not find a damaged one
	fs::rename(workingDir / "testfile.dat", workingDir / "abc.01");
	parChecker.Execute();

	BOOST_CHECK_EQUAL(parChecker.GetStatus(), ParChecker::psRepaired);
	BOOST_CHECK(fs::exists(workingDir / "testfile.dat"));
}

// The missing data is in the files of a duplicate. These belong to another download, so they have to stay as they are.
BOOST_AUTO_TEST_CASE(FilesOfDuplicateStayTest)
{
	Options::CmdOptList cmdOpts;
	cmdOpts.push_back("ParRepair=yes");
	cmdOpts.push_back("ParQuick=no");
	cmdOpts.push_back("ParScan=dupe");
	Options options(&cmdOpts, nullptr);

	const fs::path dupeDir = CURR_DIR / "FilesOfDuplicateStayTestDupe";
	const fs::path dupeFile = dupeDir / "other.dat";
	for (const bool complete : {true, false})
	{
		const fs::path workingDir = CURR_DIR / "FilesOfDuplicateStayTest";
		ParCheckerMock parChecker(workingDir);
		fs::remove_all(dupeDir);
		fs::create_directory(dupeDir);
		fs::copy_file(TEST_DATA_DIR / "testfile.dat", dupeFile);
		if (!complete)
		{
			fs::resize_file(dupeFile, 100000);
		}
		const auto size = fs::file_size(dupeFile);
		for (int offset = 10000; offset < 90000; offset += 5000)
		{
			parChecker.CorruptFile("testfile.dat", offset); // more than the par2 files can repair
		}
		parChecker.SetDupeDir(dupeDir);
		parChecker.Execute();

		BOOST_CHECK_EQUAL(parChecker.GetStatus(), ParChecker::psRepaired);
		BOOST_CHECK_EQUAL(fs::file_size(workingDir / "testfile.dat"), fs::file_size(TEST_DATA_DIR / "testfile.dat"));
		BOOST_TEST_CONTEXT("complete: " << complete)
		{
			BOOST_CHECK(fs::exists(dupeFile) && fs::file_size(dupeFile) == size);
		}
	}
	fs::remove_all(dupeDir);
}

// "ParScan=dupe" also has to look into the other files of the download itself.
BOOST_AUTO_TEST_CASE(DupeScanInOwnFolderTest)
{
	Options::CmdOptList cmdOpts;
	cmdOpts.push_back("ParRepair=yes");
	cmdOpts.push_back("ParQuick=no");
	cmdOpts.push_back("ParScan=dupe");
	Options options(&cmdOpts, nullptr);

	const fs::path workingDir = CURR_DIR / "DupeScanInOwnFolderTest";
	ParCheckerMock parChecker(workingDir);
	fs::copy_file(workingDir / "testfile.dat", workingDir / "abc.01");
	for (int offset = 10000; offset < 90000; offset += 5000)
	{
		parChecker.CorruptFile("testfile.dat", offset);
	}
	parChecker.Execute();

	BOOST_CHECK_EQUAL(parChecker.GetStatus(), ParChecker::psRepaired);
}

BOOST_AUTO_TEST_CASE(QuickVerificationRepairNotNeededTest)
{
	Options::CmdOptList cmdOpts;
	cmdOpts.push_back("ParRepair=no");
	Options options(&cmdOpts, nullptr);

	const fs::path testFile = CURR_DIR / "QuickVerificationRepairNotNeededTest";
	ParCheckerMock parChecker(testFile);
	parChecker.SetParQuick(true);
	parChecker.Execute();

	BOOST_CHECK_EQUAL(parChecker.GetStatus(), ParChecker::psRepairNotNeeded);
	BOOST_CHECK_EQUAL(parChecker.GetParFull(), false);
}

BOOST_AUTO_TEST_CASE(QuickVerificationRepairSuccessfulTest)
{
	Options::CmdOptList cmdOpts;
	cmdOpts.push_back("ParRepair=yes");
	Options options(&cmdOpts, nullptr);

	const fs::path testFile = CURR_DIR / "QuickVerificationRepairSuccessfulTest";
	ParCheckerMock parChecker(testFile);
	parChecker.SetParQuick(true);
	parChecker.CorruptFile("testfile.dat", 20000);
	parChecker.Execute();

	BOOST_CHECK_EQUAL(parChecker.GetStatus(), ParChecker::psRepaired);
	BOOST_CHECK_EQUAL(parChecker.GetParFull(), false);
}

// The good blocks are known from the articles. If the calculation is wrong, the whole file is read again, which can take minutes.
BOOST_AUTO_TEST_CASE(QuickVerificationOfDamagedFileTest)
{
	Options::CmdOptList cmdOpts;
	cmdOpts.push_back("ParRepair=no");
	Options options(&cmdOpts, nullptr);

	const int fileSize = static_cast<int>(fs::file_size(TEST_DATA_DIR / "testfile.dat"));
	for (const int size : {12000, 11111, 5232, 5231, 5233, 3000, 701})
	{
		for (const std::string pattern : {".x..x.x...x", "x.", "..x", "...x....", "x.x..x....."})
		{
			std::string articles;
			for (int i = 0; i * size < fileSize; i++)
			{
				articles += pattern[i % pattern.size()];
			}

			const fs::path workingDir = CURR_DIR / "QuickVerificationOfDamagedFileTest";
			ParCheckerMock parChecker(workingDir);
			parChecker.SetParQuick(true);
			parChecker.SetArticles(size, articles);
			parChecker.Execute();

			const auto contains = [&](const char* text)
			{
				return std::any_of(parChecker.GetMessages().begin(), parChecker.GetMessages().end(),
					[text](const std::string& message) { return message.find(text) != std::string::npos; });
			};
			BOOST_TEST_CONTEXT(size << " bytes, " << articles)
			{
				BOOST_CHECK(contains("Quickly verified damaged file testfile.dat"));
				BOOST_CHECK(!contains("Quick verification failed"));
			}
		}
	}
}

BOOST_AUTO_TEST_CASE(QuickFullVerificationRepairSuccessfulTest)
{
	Options::CmdOptList cmdOpts;
	cmdOpts.push_back("ParRepair=yes");
	Options options(&cmdOpts, nullptr);

	const fs::path testFile = CURR_DIR / "QuickFullVerificationRepairSuccessfulTest";
	ParCheckerMock parChecker(testFile);
	parChecker.SetParQuick(true);
	parChecker.CorruptFile("testfile.dat", 20000);
	parChecker.CorruptFile("testfile.nfo", 100);
	parChecker.Execute();

	// All files were damaged, the full verification was performed

	BOOST_CHECK_EQUAL(parChecker.GetStatus(), ParChecker::psRepaired);
	BOOST_CHECK_EQUAL(parChecker.GetParFull(), true);
}

BOOST_AUTO_TEST_CASE(ParIgnoreExtDatTest)
{
	Options::CmdOptList cmdOpts;
	cmdOpts.push_back("ParRepair=yes");

	ParChecker::EStatus expectedStatus;

	cmdOpts.push_back("ExtCleanupDisk=.dat");
	expectedStatus = ParChecker::psFailed;

	Options options(&cmdOpts, nullptr);

	const fs::path testFile = CURR_DIR / "ParIgnoreExtDatTest";
	ParCheckerMock parChecker(testFile);
	parChecker.CorruptFile("testfile.dat", 20000);
	parChecker.CorruptFile("testfile.dat", 30000);
	parChecker.CorruptFile("testfile.dat", 40000);
	parChecker.CorruptFile("testfile.dat", 50000);
	parChecker.CorruptFile("testfile.dat", 60000);
	parChecker.CorruptFile("testfile.dat", 70000);
	parChecker.CorruptFile("testfile.dat", 80000);

	parChecker.Execute();

	BOOST_CHECK_EQUAL(parChecker.GetStatus(), expectedStatus);
}

BOOST_AUTO_TEST_CASE(ExtCleanupDiskDatTest)
{
	Options::CmdOptList cmdOpts;
	cmdOpts.push_back("ParRepair=yes");

	ParChecker::EStatus expectedStatus;

	cmdOpts.push_back("ExtCleanupDisk=.dat");
	expectedStatus = ParChecker::psFailed;

	Options options(&cmdOpts, nullptr);

	const fs::path testFile = CURR_DIR / "ExtCleanupDiskDatTest";
	ParCheckerMock parChecker(testFile);
	parChecker.CorruptFile("testfile.dat", 20000);
	parChecker.CorruptFile("testfile.dat", 30000);
	parChecker.CorruptFile("testfile.dat", 40000);
	parChecker.CorruptFile("testfile.dat", 50000);
	parChecker.CorruptFile("testfile.dat", 60000);
	parChecker.CorruptFile("testfile.dat", 70000);
	parChecker.CorruptFile("testfile.dat", 80000);

	parChecker.Execute();

	BOOST_CHECK_EQUAL(parChecker.GetStatus(), expectedStatus);
}

BOOST_AUTO_TEST_CASE(ParCheckerGetBlockSizeTest)
{
	Options::CmdOptList cmdOpts;
	cmdOpts.push_back("ParRepair=no");
	Options options(&cmdOpts, nullptr);

	const fs::path testFile = CURR_DIR / "ParCheckerGetBlockSizeTest";
	ParCheckerMock parChecker(testFile);
	BOOST_CHECK_EQUAL(parChecker.GetBlockSize(), 0u);

	parChecker.CorruptFile("testfile.dat", 20000);
	parChecker.CorruptFile("testfile.dat", 30000);
	parChecker.CorruptFile("testfile.dat", 40000);
	parChecker.CorruptFile("testfile.dat", 50000);
	parChecker.CorruptFile("testfile.dat", 60000);
	parChecker.CorruptFile("testfile.dat", 70000);
	parChecker.CorruptFile("testfile.dat", 80000);
	parChecker.Execute();

	BOOST_CHECK_EQUAL(parChecker.GetStatus(), ParChecker::psFailed);
	BOOST_CHECK_EQUAL(parChecker.GetObservedBlockSize(), 636u);
	BOOST_CHECK_EQUAL(parChecker.GetBlockSize(), 0u);
}

BOOST_AUTO_TEST_CASE(RepairPlanTest)
{
	constexpr int64_t MB = 1024 * 1024;

	// 21 missing blocks of 700,000 bytes, 47 buffers
	RepairPlan plan = RepairPlan::Calc(700000, 21, 380, 250 * MB);
	BOOST_CHECK_EQUAL(plan.passes, 1);
	BOOST_CHECK_EQUAL(plan.memory, 700000 * 47);
	BOOST_CHECK_EQUAL(plan.memoryForBestPlan, plan.memory);

	plan = RepairPlan::Calc(700000, 21, 380, 16 * MB);
	BOOST_CHECK_EQUAL(plan.passes, 2);
	BOOST_CHECK(plan.memory <= 16 * MB);
	BOOST_CHECK_EQUAL(plan.bestPasses, 1);
	BOOST_CHECK_EQUAL(RepairPlan::Calc(700000, 21, 380, plan.memoryForBestPlan).passes, 1);

	// larger blocks than the library handles at once
	plan = RepairPlan::Calc(100 * MB, 1, 3, 100000 * MB);
	BOOST_CHECK_EQUAL(plan.passes, 4);
	BOOST_CHECK_EQUAL(plan.bestPasses, 4);

	BOOST_CHECK_EQUAL(RepairPlan::Calc(700000, 0, 380, 16 * MB).passes, 0);
	BOOST_CHECK_EQUAL(RepairPlan::Calc(0, 0, 0, 0).passes, 0);
	BOOST_CHECK_EQUAL(RepairPlan::Calc(700000, 21, 380, 1).passes, 0);
}

// The original has a block that is all zeros, and in the damaged file the last
// blocks are missing, they are zeros too. The checksum of the empty block then
// matches at every byte. The hash of a whole block (1 MB) was computed each time,
// so this test would take more than an hour without the patch of par2cmdline-turbo.
BOOST_AUTO_TEST_CASE(EmptyBlocksTest)
{
	Options::CmdOptList cmdOpts;
	cmdOpts.push_back("ParRepair=no");
	cmdOpts.push_back("ParScan=extended");
	Options options(&cmdOpts, nullptr);

	const fs::path testDir = CURR_DIR / "EmptyBlocksTest";
	ParCheckerMock parChecker(testDir, CURR_DIR / "parcheckerZeros");

	// The same data as in the par2-file: 8 blocks of 1 MB, the third one is empty
	const size_t blockSize = 1024 * 1024;
	std::string data(blockSize * 8, '\0');
	uint32 random = 1098;
	for (size_t i = 0; i < data.size(); ++i)
	{
		random = random * 1664525 + 1013904223;
		if (i / blockSize != 2) data[i] = static_cast<char>(random >> 24);
	}

	// Only the first four and a half blocks were downloaded
	const size_t loaded = blockSize * 4 + blockSize / 2;
	std::fill(data.begin() + loaded, data.end(), '\0');
	{
		std::ofstream file(testDir / "data.bin", std::ios::binary);
		file.write(data.data(), data.size());
	}

	const auto start = std::chrono::steady_clock::now();
	parChecker.Execute();
	const auto time = std::chrono::steady_clock::now() - start;

	BOOST_CHECK_EQUAL(parChecker.GetStatus(), ParChecker::psFailed);
	BOOST_CHECK(time < std::chrono::minutes(1));
}

BOOST_AUTO_TEST_SUITE_END()
