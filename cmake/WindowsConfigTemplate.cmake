# Makes the configuration template for Windows from nzbget.conf.
#
# nzbget.conf has the defaults for Linux-like systems. On Windows other values are needed: the folders use
# '\' and lie below MainDir, unrar/7-Zip and the root certificates are next to nzbget.exe, and options
# without a meaning on Windows are commented out, which hides them from the settings page.
#
# This is the only place with the list of these changes. It is used twice, so both always match:
#   - cmake/webui.cmake builds the result into nzbget.exe (EMBED_WEBUI). The program uses it to create the
#     configuration file at the first start and on the settings page if there is no template file on disk.
#   - platforms/windows/build.ps1 puts the result into the setup as "nzbget.conf.template".
#
# Runs in script mode, on any system:
#   cmake -DSOURCE=nzbget.conf -DOUTPUT=nzbget.conf.template -P cmake/WindowsConfigTemplate.cmake

cmake_minimum_required(VERSION 3.25)

foreach(var SOURCE OUTPUT)
	if(NOT ${var})
		message(FATAL_ERROR "WindowsConfigTemplate.cmake: ${var} is not set")
	endif()
endforeach()

file(READ "${SOURCE}" config)

# Work with "\n" only. A checkout with "core.autocrlf" has "\r\n", and file(WRITE) below adds the "\r" again
# on Windows; without this step the lines would end with "\r\r\n" there.
string(REPLACE "\r\n" "\n" config "${config}")

# Replaces the line "<option>=<any value>" with <line>.
# The line is matched from its start, so the option name in a comment or at the end of a longer option name
# is not touched. An option that is not in nzbget.conf stops the build: it was renamed or removed, and the
# Windows setting would otherwise get lost without anybody noticing.
function(set_line option line)
	# "\n" in front of the text gives the first line a line start to match too.
	set(text "\n${config}")
	string(FIND "${text}" "\n${option}=" start)
	if(start EQUAL -1)
		message(FATAL_ERROR "WindowsConfigTemplate.cmake: option ${option} not found in ${SOURCE}")
	endif()

	# Split at the found line and put the new one in between. string(REGEX REPLACE) is not used, because the
	# values contain '\' and "${...}", which would need several levels of escaping.
	string(SUBSTRING "${text}" 0 ${start} before)
	math(EXPR start "${start} + 1")
	string(SUBSTRING "${text}" ${start} -1 rest)
	string(FIND "${rest}" "\n" lineEnd)
	if(lineEnd EQUAL -1)
		set(after "")
	else()
		string(SUBSTRING "${rest}" ${lineEnd} -1 after)
	endif()

	set(text "${before}\n${line}${after}")
	string(SUBSTRING "${text}" 1 -1 text) # without the "\n" added above
	set(config "${text}" PARENT_SCOPE)
endfunction()

# [[...]] keeps '\' and "${...}" as they are: these are variables of NZBGet, not of CMake.

# Folders. WinConsole::SetupFirstStart replaces MainDir, DestDir and InterDir with folders of the user when
# it creates the configuration file.
set_line(MainDir [[MainDir=${AppDir}\downloads]])
set_line(DestDir [[DestDir=${MainDir}\complete]])
set_line(Category1.DestDir [[Category1.DestDir=${MainDir}\complete]])
set_line(InterDir [[InterDir=${MainDir}\intermediate]])
set_line(ScriptDir [[ScriptDir=${MainDir}\scripts]])
set_line(LogFile [[LogFile=${MainDir}\nzbget.log]])

# The programs and the root certificates, which the setup installs next to nzbget.exe.
set_line(UnrarCmd [[UnrarCmd=${AppDir}\unrar.exe]])
set_line(SevenZipCmd [[SevenZipCmd=${AppDir}\7za.exe]])
set_line(CertStore [[CertStore=${AppDir}\cacert.pem]])
set_line(CertCheck [[CertCheck=yes]])

# No password is asked for connections from this computer, e.g. when the tray icon opens the web-interface.
set_line(AuthorizedIP [[AuthorizedIP=127.0.0.1]])

# Other defaults than on Linux-like systems.
set_line(ParBuffer [[ParBuffer=250]])
set_line(DirectRename [[DirectRename=yes]])
set_line(DirectUnpack [[DirectUnpack=yes]])

# Commented out: hidden on the settings page.
set_line(WebDir [[# WebDir=${AppDir}\webui]])
set_line(LockFile [[# LockFile=]])
set_line(ConfigTemplate [[# ConfigTemplate=${AppDir}\nzbget.conf.template]])
set_line(DaemonUsername [[# DaemonUsername=]])
set_line(UMask [[# UMask=]])

file(WRITE "${OUTPUT}" "${config}")
