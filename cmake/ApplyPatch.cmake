# Applies a patch to the sources of a dependency, unless it is already applied.
# (The patch step can run again when the project is configured again.)
#
# Usage, in the source directory of the dependency:
#   cmake -DGIT=<git> -DPATCH=<file> -P ApplyPatch.cmake

# --ignore-whitespace: on Windows git may check out the sources with CRLF
execute_process(
	COMMAND ${GIT} apply --check --reverse --ignore-whitespace ${PATCH}
	RESULT_VARIABLE NOT_APPLIED
	OUTPUT_QUIET ERROR_QUIET
)

if(NOT_APPLIED)
	execute_process(
		COMMAND ${GIT} apply --ignore-whitespace --whitespace=nowarn ${PATCH}
		RESULT_VARIABLE FAILED
	)
	if(FAILED)
		message(FATAL_ERROR "Could not apply ${PATCH}")
	endif()
endif()
