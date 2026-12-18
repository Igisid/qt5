# Merge the Cargo-produced Rust staticlib into the CMake-built C++ archive.
#
# Why: CMake's STATIC library target archives only the sources listed in the
# target; adding libqt_core.a with target_link_libraries() does not copy its
# members into libqtrust_qtcore.a.  Consumers of the static distribution must
# receive a single archive that already contains the Rust runtime so that they
# never need to know about Cargo or internal archive names.
#
# Usage (called as a POST_BUILD step of qtrust_qtcore_static):
#   cmake -DARCHIVE=<libqtrust_qtcore.a> \
#         -DEXTRA_ARCHIVE=<libqt_core.a> \
#         -DAR=<archiver> -DTOOL_STYLE=mri|msvc \
#         -DMRI_FILE=<scratch file> -P QTRustMergeStatic.cmake

foreach(_var ARCHIVE EXTRA_ARCHIVE AR TOOL_STYLE MRI_FILE)
    if(NOT DEFINED ${_var} OR "${${_var}}" STREQUAL "")
        message(FATAL_ERROR "QTRustMergeStatic: ${_var} is required")
    endif()
endforeach()

if(NOT EXISTS "${EXTRA_ARCHIVE}")
    message(FATAL_ERROR
        "QTRustMergeStatic: Rust archive not found: ${EXTRA_ARCHIVE}")
endif()

if(TOOL_STYLE STREQUAL "msvc")
    # MSVC's lib.exe accepts several libraries and writes one combined
    # library.  Windows support is prepared but not validated in this tree.
    execute_process(
        COMMAND "${AR}" "/OUT:${ARCHIVE}" "${ARCHIVE}" "${EXTRA_ARCHIVE}"
        RESULT_VARIABLE _merge_result
        OUTPUT_VARIABLE _merge_stdout
        ERROR_VARIABLE _merge_stderr
    )
else()
    # GNU ar / llvm-ar / Apple ar all support MRI scripts.  ADDLIB appends
    # every member of the Rust staticlib to the freshly linked C++ archive.
    file(WRITE "${MRI_FILE}"
        "OPEN ${ARCHIVE}\nADDLIB ${EXTRA_ARCHIVE}\nSAVE\nEND\n")
    execute_process(
        COMMAND "${AR}" -M
        INPUT_FILE "${MRI_FILE}"
        RESULT_VARIABLE _merge_result
        OUTPUT_VARIABLE _merge_stdout
        ERROR_VARIABLE _merge_stderr
    )
endif()

if(NOT _merge_result EQUAL 0)
    message(FATAL_ERROR
        "QTRustMergeStatic: failed to merge ${EXTRA_ARCHIVE} into ${ARCHIVE}\n"
        "${_merge_stdout}\n${_merge_stderr}")
endif()

message(STATUS "QTRustMergeStatic: embedded Rust runtime into ${ARCHIVE}")
