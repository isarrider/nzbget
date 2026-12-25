# Generates the C++ source with the web-interface built into the program (EmbeddedWebUiData.cpp).
#
# Runs in script mode ("cmake -P") as a build step, see cmake/webui.cmake. Plain CMake is used on purpose:
# no host tool has to be compiled first, so the step works the same in native and cross builds
# (musl toolchains, Android, Windows, macOS).
#
# Input variables (passed with -D):
#   SOURCE_DIR       directory with the web-interface files (the "webui" folder)
#   CONFIG_TEMPLATE  configuration template (nzbget.conf), used by the settings page when no template file
#                    is found on disk; empty to leave it out
#   CERTIFICATES     root certificates (cacert.pem), used on Windows if the file is missing next to nzbget.exe
#                    and cannot be downloaded; empty to leave them out. Independent of ENABLED.
#   OUTPUT           path of the generated .cpp file
#   WORK_DIR         directory for intermediate files (the gzip copies)
#   ENABLED          ON to embed the files; OFF writes a table without files, so the program serves the
#                    web-interface from WebDir only, as before
#   COMPRESS         ON to store the files gzip-compressed (needs zlib in the program to unpack them for
#                    clients that do not accept gzip); OFF stores them as they are (builds with DISABLE_GZIP)
#
# Each file becomes a byte array. The table that lists them is sorted by path, so the program finds a file
# by binary search (EmbeddedWebUi::FindWebFile). For every file the generator also records:
#   - the size of the original file, so unpacking can allocate the result in one step
#   - an ETag made from the SHA-256 of the original content, so browser caching works without hashing the
#     file at run time and the tag changes exactly when the file changes.

cmake_minimum_required(VERSION 3.25)

foreach(var SOURCE_DIR OUTPUT WORK_DIR ENABLED COMPRESS)
	if(NOT DEFINED ${var})
		message(FATAL_ERROR "GenerateEmbeddedWebUi.cmake: ${var} is not set")
	endif()
endforeach()

# Number of bytes per line in the generated arrays. Short lines keep the file readable and stay far below
# line length limits of compilers.
set(BYTES_PER_LINE 32)

# Appends the C++ definition of one embedded file to OUT_CODE and its table row to OUT_ROWS.
#   index     running number, used for the array name
#   srcFile   file to embed
#   name      path the program looks the file up by (relative, '/' as separator)
function(embed_file index srcFile name)
	file(SIZE "${srcFile}" originalSize)
	file(SHA256 "${srcFile}" sha)
	string(SUBSTRING "${sha}" 0 16 etag)

	if(COMPRESS)
		# One gzip stream per file, the format browsers accept with "Content-Encoding: gzip".
		set(gzFile "${WORK_DIR}/${index}.gz")
		file(ARCHIVE_CREATE OUTPUT "${gzFile}" PATHS "${srcFile}" FORMAT raw
			COMPRESSION GZip COMPRESSION_LEVEL 9)
		set(dataFile "${gzFile}")
		set(gzipped "true")
	else()
		set(dataFile "${srcFile}")
		set(gzipped "false")
	endif()

	file(SIZE "${dataFile}" dataSize)
	if(dataSize EQUAL 0)
		# An empty array is not valid C++; one zero byte is stored and the recorded size stays 0.
		set(bytes "0x00,")
	else()
		file(READ "${dataFile}" hex HEX)
		if(COMPRESS)
			# Bytes 4-7 of the gzip header hold a timestamp, which libarchive takes from the file. Zeroed
			# ("no time stamp" in RFC 1952), so the same web-interface always gives the same bytes and builds
			# are reproducible. The gzip checksum covers the content only, not the header.
			string(SUBSTRING "${hex}" 0 8 hexHead)
			string(SUBSTRING "${hex}" 16 -1 hexTail)
			set(hex "${hexHead}00000000${hexTail}")
		endif()
		string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${hex}")
		# CMake regular expressions have no {n} repetition, so the pattern for one line is spelled out.
		string(REPEAT "0x[0-9a-f][0-9a-f]," ${BYTES_PER_LINE} lineOfBytes)
		string(REGEX REPLACE "(${lineOfBytes})" "\\1\n\t" bytes "${bytes}")
	endif()

	# Names come from file names in the source tree; quotes and backslashes would break the string literal.
	if(name MATCHES "[\"\\\\]")
		message(FATAL_ERROR "GenerateEmbeddedWebUi.cmake: unsupported character in file name: ${name}")
	endif()

	set(OUT_CODE "${OUT_CODE}// ${name}\nalignas(16) const unsigned char FILE_${index}[] = {\n\t${bytes}\n};\n\n" PARENT_SCOPE)
	set(OUT_ROWS "${OUT_ROWS}\t{\"${name}\", FILE_${index}, ${dataSize}, ${originalSize}, ${gzipped}, \"${etag}\"},\n" PARENT_SCOPE)
endfunction()

file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${WORK_DIR}")

set(OUT_CODE "")
set(OUT_ROWS "")
set(fileCount 0)
set(templateRow "")
set(certificatesRow "")
set(index 0)

# Embeds one file that is not part of the web-interface. Its table row is returned in outRow and not added to
# the table of web files, so such a file is never served over HTTP.
macro(embed_extra_file srcFile name outRow)
	set(rowsBefore "${OUT_ROWS}")
	set(OUT_ROWS "")
	embed_file(${index} "${srcFile}" "${name}")
	math(EXPR index "${index} + 1")
	string(STRIP "${OUT_ROWS}" ${outRow})
	string(REGEX REPLACE ",$" "" ${outRow} "${${outRow}}")
	set(OUT_ROWS "${rowsBefore}")
endmacro()

if(ENABLED)
	file(GLOB_RECURSE webFiles RELATIVE "${SOURCE_DIR}" "${SOURCE_DIR}/*")
	# Hidden files (".DS_Store" and the like) are not part of the web-interface.
	list(FILTER webFiles EXCLUDE REGEX "(^|/)\\.")

	# Only the languages of the list "__LOCALES__", these are the ones that can be selected. The other translations stay in
	# the source tree: upstream changes them often, and every change would be a conflict if they were deleted here.
	file(READ "${SOURCE_DIR}/locales.source.json" texts)
	string(JSON languageCount LENGTH "${texts}" "__LOCALES__")
	math(EXPR lastLanguage "${languageCount} - 1")
	set(languages "")
	foreach(number RANGE ${lastLanguage})
		string(JSON language MEMBER "${texts}" "__LOCALES__" ${number})
		list(APPEND languages "${language}")
	endforeach()
	foreach(name IN LISTS webFiles)
		if(name MATCHES "^_locales/([^/]+)/" AND NOT CMAKE_MATCH_1 IN_LIST languages)
			list(REMOVE_ITEM webFiles "${name}")
		endif()
	endforeach()

	# Sorted by byte value: the program relies on this order for its binary search.
	list(SORT webFiles COMPARE STRING CASE SENSITIVE)

	foreach(name IN LISTS webFiles)
		embed_file(${index} "${SOURCE_DIR}/${name}" "${name}")
		math(EXPR index "${index} + 1")
	endforeach()
	set(fileCount ${index})

	if(CONFIG_TEMPLATE)
		embed_extra_file("${CONFIG_TEMPLATE}" "nzbget.conf" templateRow)
	endif()
endif()
if(CERTIFICATES)
	embed_extra_file("${CERTIFICATES}" "cacert.pem" certificatesRow)
endif()

set(content "// Generated by cmake/GenerateEmbeddedWebUi.cmake from the \"webui\" folder - do not edit.\n")
string(APPEND content "// Built with EMBED_WEBUI=${ENABLED}, compression: ${COMPRESS}, files: ${fileCount}.\n\n")
string(APPEND content "#include \"EmbeddedWebUi.h\"\n\n")
string(APPEND content "namespace EmbeddedWebUi::Data\n{\nnamespace\n{\n\n${OUT_CODE}")

if(fileCount GREATER 0)
	string(APPEND content "const Asset FILE_TABLE[] = {\n${OUT_ROWS}};\n\n")
endif()
if(templateRow)
	string(APPEND content "const Asset CONFIG_TEMPLATE_ASSET = ${templateRow};\n\n")
endif()
if(certificatesRow)
	string(APPEND content "const Asset CERTIFICATES_ASSET = ${certificatesRow};\n\n")
endif()

string(APPEND content "} // namespace\n\n")
if(fileCount GREATER 0)
	string(APPEND content "const Asset* const FILES = FILE_TABLE;\nconst size_t FILE_COUNT = ${fileCount};\n")
else()
	string(APPEND content "const Asset* const FILES = nullptr;\nconst size_t FILE_COUNT = 0;\n")
endif()
if(templateRow)
	string(APPEND content "const Asset* const CONFIG_TEMPLATE = &CONFIG_TEMPLATE_ASSET;\n")
else()
	string(APPEND content "const Asset* const CONFIG_TEMPLATE = nullptr;\n")
endif()
if(certificatesRow)
	string(APPEND content "const Asset* const CERTIFICATES = &CERTIFICATES_ASSET;\n")
else()
	string(APPEND content "const Asset* const CERTIFICATES = nullptr;\n")
endif()
string(APPEND content "\n} // namespace EmbeddedWebUi::Data\n")

# Written only when the content changed, so an unchanged web-interface does not trigger a recompile.
set(tmpOutput "${OUTPUT}.new")
file(WRITE "${tmpOutput}" "${content}")
file(COPY_FILE "${tmpOutput}" "${OUTPUT}" ONLY_IF_DIFFERENT)
file(REMOVE "${tmpOutput}")
