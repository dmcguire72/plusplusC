if (WIN32 AND (MSVC OR CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC"))
    foreach(_xxc_lang C CXX)
        string(REGEX REPLACE "[/-]RTC(su|[1su])" "" CMAKE_${_xxc_lang}_FLAGS_DEBUG "${CMAKE_${_xxc_lang}_FLAGS_DEBUG}")
        string(REGEX REPLACE "[/-]RTC(su|[1su])" "" CMAKE_${_xxc_lang}_FLAGS_RELWITHDEBINFO "${CMAKE_${_xxc_lang}_FLAGS_RELWITHDEBINFO}")
        string(STRIP "${CMAKE_${_xxc_lang}_FLAGS_DEBUG}" CMAKE_${_xxc_lang}_FLAGS_DEBUG)
    endforeach()
endif()

function(xxc_freestanding_compile_options target visibility)
    if (WIN32)
        if (MSVC)
            target_compile_options(${target} ${visibility}
                $<$<NOT:$<CONFIG:Debug>>:/O2>
                $<$<CONFIG:Debug>:/Od>
                /GS-
                /guard:cf-
                /d2CastGuard-
                /Zl
            )
        elseif (CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
            target_compile_options(${target} ${visibility}
                -O3
                -ffreestanding
                -fno-builtin
                -fstack-protector-strong
            )
        endif()
    elseif (LINUX OR XXC_FREEBSD)
        if (CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
            target_compile_options(${target} ${visibility}
                -O3
                -flto
                -ffreestanding
                -fno-builtin
                -fstack-protector-strong
                -ftls-model=initial-exec
            )

            if (CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm64")
                target_compile_options(${target} ${visibility}
                    -mno-outline-atomics
                )
            endif()
        endif()
    endif()
endfunction()

function(xxc_freestanding_link_options target)
    get_target_property(tgt_type ${target} TYPE)
    if (WIN32)
        set(_xxc_gnu_entry "mainCRTStartup")
    else()
        if (CMAKE_SIZEOF_VOID_P EQUAL 4 AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
            set(_xxc_gnu_entry "_start")
        else()
            set(_xxc_gnu_entry "start")
        endif()
    endif()
    if (WIN32)
        target_link_libraries(${target} PRIVATE kernel32 ws2_32 bcrypt)
        if (MSVC OR CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
            target_link_options(${target} PRIVATE
                "LINKER:/NODEFAULTLIB:msvcrt"
                "LINKER:/NODEFAULTLIB:libcmt"
                "LINKER:/NODEFAULTLIB:libcpmt"
                "LINKER:/NODEFAULTLIB:ucrt"
                "LINKER:/NODEFAULTLIB:libucrt"
            )
        endif()

        if (MSVC)
            target_link_options(${target} PRIVATE
                $<$<NOT:$<CONFIG:Debug>>:/OPT:REF>
                $<$<NOT:$<CONFIG:Debug>>:/OPT:ICF>
                /INCREMENTAL:NO
                /IGNORE:4210 # oh no, we arent using microslop's SpEcIaL cRt, who cares
            )
            if (tgt_type STREQUAL "SHARED_LIBRARY")
                target_link_options(${target} PRIVATE /IGNORE:4216)
            endif()
            if (NOT tgt_type STREQUAL "SHARED_LIBRARY")
                target_link_options(${target} PRIVATE /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE)
            endif()
        elseif (CMAKE_C_COMPILER_ID STREQUAL "Clang" AND CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
            target_link_options(${target} PRIVATE
                -O3
                -nostdlib
            )
            if (NOT tgt_type STREQUAL "SHARED_LIBRARY")
                target_link_options(${target} PRIVATE /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE)
            endif()
        elseif (CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
            target_link_options(${target} PRIVATE -O3 -nostdlib)
            if (NOT tgt_type STREQUAL "SHARED_LIBRARY")
                if (MINGW OR CMAKE_C_COMPILER_ID STREQUAL "GNU")
                    target_link_options(${target} PRIVATE
                        "LINKER:-e,${_xxc_gnu_entry}"
                        "LINKER:--subsystem,console"
                    )
                else()
                    target_link_options(${target} PRIVATE
                        "LINKER:/ENTRY:mainCRTStartup"
                        "LINKER:/SUBSYSTEM:CONSOLE"
                    )
                endif()
            endif()
        endif()
    elseif (LINUX OR XXC_FREEBSD)
        if (CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
            target_link_options(${target} PRIVATE
                -O3
                -flto
                -nostdlib
                -fno-builtin
            )

            if (CMAKE_C_COMPILER_ID STREQUAL "GNU")
                target_link_options(${target} PRIVATE -fstack-protector-strong)
            endif()

            set(_xxc_target_uses_shared FALSE)
            get_target_property(_xxc_target_link_libs ${target} LINK_LIBRARIES)
            if (_xxc_target_link_libs)
                foreach(_xxc_lib IN LISTS _xxc_target_link_libs)
                    if (_xxc_lib MATCHES "(_shared|::.*_shared)")
                        set(_xxc_target_uses_shared TRUE)
                        break()
                    endif()
                endforeach()
            endif()

            if (NOT tgt_type STREQUAL "SHARED_LIBRARY" AND NOT _xxc_target_uses_shared)
                if (XXC_STATIC_PIE)
                    target_link_options(${target} PRIVATE -static-pie)
                else()
                    target_link_options(${target} PRIVATE -static -no-pie)
                endif()
            endif()
        endif()
    endif()
endfunction()