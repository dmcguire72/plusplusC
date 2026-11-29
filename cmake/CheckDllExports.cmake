set(_forbidden
    DllMain
    _DllMainCRTStartup
    DllMainCRTStartup
    NtCurrentTeb
    __chkstk
    ___chkstk
    ___chkstk_ms
    __alloca
    __security_cookie
    __security_check_cookie
    __report_gsfailure
    __stack_chk_guard
    __stack_chk_fail
    __xxc_ssp_init
    __xxc_cio_fork_child
    _fltused
    _tls_index
    _tls_start
    _tls_end
)

if (DUMP_TEXT)
    set(_out "${DUMP_TEXT}")
else()
    execute_process(
        COMMAND "${DUMPBIN}" /NOLOGO /EXPORTS "${DLL}"
        OUTPUT_VARIABLE _out
        RESULT_VARIABLE _rc
    )
    if (NOT _rc EQUAL 0)
        message(FATAL_ERROR "dumpbin /EXPORTS failed on ${DLL} (rc=${_rc})")
    endif()
endif()

string(REPLACE "\r" "" _out "${_out}")
string(REGEX MATCHALL "\n[ \t]+[0-9]+[ \t]+[0-9A-Fa-f]+[ \t]+[0-9A-Fa-f]+[ \t]+[^ \t\n]+" _rows "\n${_out}")

set(_names)
foreach(_row IN LISTS _rows)
    string(REGEX REPLACE ".*[ \t]([^ \t\n]+)$" "\\1" _name "${_row}")
    list(APPEND _names "${_name}")
endforeach()

list(LENGTH _names _count)
if (_count EQUAL 0)
    message(FATAL_ERROR "CheckDllExports: found no exports in dumpbin output, parser out of date?")
endif()

set(_bad)
foreach(_sym IN LISTS _forbidden)
    if (_sym IN_LIST _names)
        list(APPEND _bad "${_sym}")
    endif()
endforeach()

if (_bad)
    string(REPLACE ";" "\n    " _bad_txt "${_bad}")
    message(FATAL_ERROR
        "minicrt.dll exports internal private symbols:\n    ${_bad_txt}\n"
        "Fix libminicrt/minicrt.def.")
endif()

message(STATUS "CheckDllExports: ${_count} exports")
