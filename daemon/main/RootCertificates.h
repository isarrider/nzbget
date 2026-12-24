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

#include <string>

class Options;

// Gets the root certificates and hands them over to the network code. What they are for and when they are not read from
// the file is described in CertBundle.h; what the web-interface shows about them is kept in CertMonitor.
namespace RootCertificates
{

// At the start and after every reload, before anything uses the network. If the file is missing (possible on Windows
// only, everywhere else the certificates belong to the system), they are downloaded and put into options.
void Load(Options& options, bool serverMode);

// Downloads them again while the program runs; new connections use the new ones. Returns false and sets error if that
// did not work, then the present ones stay in use. Not possible if a file is used or if checking is off.
bool Refresh(std::string& error);

// Connects to all active news servers with encryption, without logging in, and waits until all of them have answered.
// The results are in CertMonitor.
void CheckServers();

} // namespace RootCertificates

#endif
