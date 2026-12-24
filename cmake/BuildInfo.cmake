# Writes the header build_info.h with the commit the program is built from, for
# example "#102, 2026-12-24, 4e26e97d":
#  - the last merged pull request, or the name of the branch if the last commit
#    is not a merge
#  - the date and the hash of the commit
# Without git, e.g. in a source package, the text is empty.
#
# It runs before every build, but only writes the file if something has changed.
#
# Usage: cmake -DGIT=<git> -DSOURCE_DIR=<dir> -DOUTPUT=<file> -P BuildInfo.cmake

set(BUILD_INFO "")

function(run_git RESULT)
	execute_process(
		COMMAND ${GIT} ${ARGN}
		WORKING_DIRECTORY ${SOURCE_DIR}
		OUTPUT_VARIABLE OUTPUT_TEXT
		RESULT_VARIABLE FAILED
		OUTPUT_STRIP_TRAILING_WHITESPACE
		ERROR_QUIET
	)
	if(FAILED)
		set(OUTPUT_TEXT "")
	endif()
	set(${RESULT} "${OUTPUT_TEXT}" PARENT_SCOPE)
endfunction()

# ".git" is a file in a worktree. Without this check a source package inside of
# another repository would get the commit of that one.
if(GIT AND EXISTS ${SOURCE_DIR}/.git)
	run_git(COMMIT log -1 --format=%cs,\ %h --abbrev=8)
	run_git(SUBJECT log -1 --format=%s)
	if(COMMIT)
		if(SUBJECT MATCHES "^Merge pull request (#[0-9]+) ")
			set(NAME "${CMAKE_MATCH_1}")
		else()
			run_git(NAME rev-parse --abbrev-ref HEAD)
		endif()
		set(BUILD_INFO "${NAME}, ${COMMIT}")
		# not in the names of our branches, but it would break the header
		string(REGEX REPLACE "[\"\\\\]" "" BUILD_INFO "${BUILD_INFO}")
	endif()
endif()

file(CONFIGURE OUTPUT ${OUTPUT} CONTENT "// Written by cmake/BuildInfo.cmake\n#define BUILD_INFO \"@BUILD_INFO@\"\n" @ONLY)
