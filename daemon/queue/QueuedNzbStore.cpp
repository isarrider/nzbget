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
#include "QueuedNzbStore.h"
#include "FileSystem.h"
#include "Log.h"
#include "Options.h"

namespace QueuedNzbStore
{

namespace
{
CString StoreDir()
{
	return CString::FormatStr("%s%cnzb", g_Options->GetQueueDir(), PATH_SEPARATOR);
}
}

bool Move(const char* filename, CString& newName)
{
	const CString dir = StoreDir();
	CString errmsg;
	if (!FileSystem::ForceDirectories(dir, errmsg))
	{
		warn("Could not create directory %s: %s. The file %s stays in the incoming directory", *dir, *errmsg, filename);
		return false;
	}

	// The same extension as in NzbDir. Two downloads can have the same file name, e.g. from different subdirectories.
	const char* basename = FileSystem::BaseFileName(filename);
	CString target = CString::FormatStr("%s%c%s.queued", *dir, PATH_SEPARATOR, basename);
	for (int i = 2; FileSystem::FileExists(target) || FileSystem::DirectoryExists(target); i++)
	{
		target.Format("%s%c%s.%i.queued", *dir, PATH_SEPARATOR, basename, i);
	}

	if (!FileSystem::MoveFile(filename, target))
	{
		warn("Could not move file %s to %s: %s. It stays in the incoming directory", filename, *target,
			 *FileSystem::GetLastErrorMessage());
		return false;
	}

	newName = std::move(target);
	return true;
}

bool Contains(const char* filename)
{
	const CString dir = StoreDir();
	const size_t length = strlen(dir);
	return !strncmp(filename, dir, length) && (filename[length] == PATH_SEPARATOR || filename[length] == ALT_PATH_SEPARATOR);
}

} // namespace QueuedNzbStore
