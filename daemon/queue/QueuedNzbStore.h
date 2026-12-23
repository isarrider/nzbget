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

#ifndef QUEUEDNZBSTORE_H
#define QUEUEDNZBSTORE_H

#include "NString.h"

// The folder "nzb" in QueueDir: with NzbDirKeepQueued=no, nzb-files are moved there as soon as they are queued, so the
// incoming directory is empty again. HistoryCoordinator deletes them after a successful download. After a failed or
// skipped one they are still needed for "Download again" and for the automatic download of a duplicate, and are deleted
// when the download leaves the history.
namespace QueuedNzbStore
{

// Moves the file into the store, under a name that does not exist there yet, and returns the new path in newName.
// If it fails, a warning is printed, the file is still at its old place, and newName is not changed.
bool Move(const char* filename, CString& newName);

// Is this the path of a file in the store?
bool Contains(const char* filename);

} // namespace QueuedNzbStore

#endif
