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

#ifndef ROOTCERTIFICATES_H
#define ROOTCERTIFICATES_H

#include <ctime>
#include <string>

class Options;

// Gets the root certificates and hands them over to the network code. What they are for is
// described in CertBundle.h; what the web-interface shows about them is kept in CertMonitor.
namespace RootCertificates
{

// At the start and after every reload, before anything uses the network. Puts the certificates into options: downloaded
// or built in on Windows, everywhere else from the system.
void Load(Options& options, bool serverMode);

// Downloads them again while the program runs; new connections use the new ones. Returns false and sets error if that
// did not work, then the present ones stay in use. Not possible if a file is used or if checking is off.
bool Refresh(std::string& error);

// Connects to all active news servers, without logging in, and waits until all of them have answered. Warns about every
// server without a protected connection. The results are in CertMonitor. Called at the start and after every reload before
// anything is downloaded, and after the certificates were downloaded again.
// This is an early warning only: the certificate of a server is checked again for every single connection.
void CheckServers();

// A person has seen all changes of the news servers up to this time, see CertHistory.
void ConfirmChanges(time_t until);

// Number of active news servers that have no protected connection: encryption is off or not possible, or the certificate
// was refused.
int CountUnsafeServers();

} // namespace RootCertificates

#endif
