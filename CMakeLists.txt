cmake_minimum_required(VERSION 3.25)

project(plusplusc
    VERSION 0.1.0
    DESCRIPTION "++C"
    LANGUAGES C
)

set(CMAKE_MSVC_RUNTIME_LIBRARY "")

if (CMAKE_SYSTEM_NAME STREQUAL "FreeBSD")
    set(XXC_FREEBSD ON)
endif()

if (NOT (WIN32 OR LINUX OR XXC_FREEBSD))
    message(FATAL_ERROR "++C only supports Linux, FreeBSD and Windows targets (got: ${CMAKE_SYSTEM_NAME})")
endif()

if(WIN32)
    enable_language(RC)
endif()

if (CMAKE_C_COMPILER_ID STREQUAL "MSVC")
    string(TOLOWER "${CMAKE_C_COMPILER_ARCHITECTURE_ID};${CMAKE_GENERATOR_PLATFORM};${CMAKE_SYSTEM_PROCESSOR}" _xxc_arch_probe)
    if (_xxc_arch_probe MATCHES "arm64")
        set(XXC_MSVC_ARCH arm64)
    elseif (_xxc_arch_probe MATCHES "x64|amd64|x86_64")
        set(XXC_MSVC_ARCH x64)
    else()
        set(XXC_MSVC_ARCH x86)
    endif()
    if (XXC_MSVC_ARCH STREQUAL "x64" OR XXC_MSVC_ARCH STREQUAL "x86")
        enable_language(ASM_MASM)
    elseif (XXC_MSVC_ARCH STREQUAL "arm64")
        if (CMAKE_VERSION VERSION_LESS 3.26)
            message(FATAL_ERROR "++C: building for ARM64 with cl.exe needs CMake >= 3.26 (ASM_MARMASM)")
        endif()
        enable_language(ASM_MARMASM)
    endif()
else()
    enable_language(ASM)
endif()

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(XXC_LEAK_TRACE "Track allocations: report leaks at exit, catch double/invalid free, overflows and writes to freed memory (see libminicrt/include/leak.h)" OFF)
option(XXC_BUILD_TEST "Build the ++C test executable" ${PROJECT_IS_TOP_LEVEL})
option(XXC_BUILD_DEMO "Build the ++C demo executable" ${PROJECT_IS_TOP_LEVEL})
option(XXC_STATIC_PIE "Link static executables as -static-pie (self-relocating) instead of -static -no-pie" ON)
option(XXC_TESTS_USES_SHARED "Link the tests against the shared minicrt/xxc libraries when available" OFF)
option(XXC_DEMO_USES_SHARED "Link the demo against the shared minicrt/xxc libraries when available" OFF)
option(XXC_DEVEL "Enable warnings for headers" ${PROJECT_IS_TOP_LEVEL})

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/CompileOptions.cmake")

if (XXC_DEVEL)
    add_compile_definitions(XXC_DEVEL=1)
endif()

if (XXC_LEAK_TRACE)
    add_compile_definitions(XXC_LEAK_TRACE=1)
endif()

add_subdirectory(platform)
add_subdirectory(libminicrt)
add_subdirectory(libxxc)

if (TARGET sys_win32)
    set(XXC_EXEC_CRT0 $<TARGET_OBJECTS:sys_win32>)
elseif (TARGET minicrt_crt0)
    set(XXC_EXEC_CRT0 $<TARGET_OBJECTS:minicrt_crt0>)
else()
    set(XXC_EXEC_CRT0)
endif()

if (WIN32 AND (XXC_TESTS_USES_SHARED OR XXC_DEMO_USES_SHARED))
    set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/libminicrt/src/crt1.c" PROPERTIES LANGUAGE C)
    add_library(xxc_exec_startup OBJECT "${CMAKE_CURRENT_SOURCE_DIR}/libminicrt/src/crt1.c")
    target_link_libraries(xxc_exec_startup PRIVATE xxc::xxc_shared)
    target_compile_definitions(xxc_exec_startup PRIVATE XXC_USING_SHARED_LIB)
    xxc_freestanding_compile_options(xxc_exec_startup PRIVATE)
    set(XXC_EXEC_STARTUP $<TARGET_OBJECTS:xxc_exec_startup> $<TARGET_OBJECTS:xxc_ssp>)
else()
    set(XXC_EXEC_STARTUP)
endif()

if (XXC_BUILD_TEST)
    add_custom_target(check)

    function(xxc_add_test name source)
        set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/${source}" PROPERTIES LANGUAGE C)
        add_executable(xxc_${name} "${CMAKE_CURRENT_SOURCE_DIR}/${source}" ${XXC_EXEC_STARTUP} ${XXC_EXEC_CRT0})
        set_target_properties(xxc_${name} PROPERTIES OUTPUT_NAME ${name})

        set(XXC_TEST_LIB xxc::xxc)
        if (XXC_TESTS_USES_SHARED)
            if (NOT TARGET xxc::xxc_shared)
                message(FATAL_ERROR "XXC_TESTS_USES_SHARED requires the shared xxc target to exist")
            endif()
            set(XXC_TEST_LIB xxc::xxc_shared)
        endif()

        if (XXC_TESTS_USES_SHARED)
            target_compile_definitions(xxc_${name} PRIVATE XXC_USING_SHARED_LIB)
        endif()

        if (CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
            target_compile_options(xxc_${name} PRIVATE
                -Wno-literal-range
                -Wno-format
            )
        endif()

        target_link_libraries(xxc_${name} PRIVATE ${XXC_TEST_LIB})
        if (XXC_TESTS_USES_SHARED)
            set_target_properties(xxc_${name} PROPERTIES
                BUILD_RPATH "${CMAKE_BINARY_DIR}"
                INSTALL_RPATH "$ORIGIN"
            )
        endif()
        xxc_freestanding_compile_options(xxc_${name} PRIVATE)
        xxc_freestanding_link_options(xxc_${name})
        add_custom_target(run_${name} COMMAND xxc_${name} DEPENDS xxc_${name} USES_TERMINAL)
        add_dependencies(check run_${name})
    endfunction()

    xxc_add_test(test         test/test.ppc)
    xxc_add_test(leak_test    test/leak.ppc)
    xxc_add_test(leak_trace_test test/leak_trace.ppc)
    xxc_add_test(alloc_mt_test test/alloc_mt.ppc)
    xxc_add_test(initfini_test test/initfini.ppc)
    xxc_add_test(stackframe_test test/stackframe.ppc)

    if (XXC_TESTS_USES_SHARED AND (LINUX OR XXC_FREEBSD))
        foreach(_n a b)
            set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/test/shfini_${_n}.c" PROPERTIES LANGUAGE C)
            add_library(shfini_${_n} SHARED "${CMAKE_CURRENT_SOURCE_DIR}/test/shfini_${_n}.c")
            target_compile_definitions(shfini_${_n} PRIVATE XXC_USING_SHARED_LIB)
            target_link_libraries(shfini_${_n} PRIVATE xxc::xxc_shared)
            set_target_properties(shfini_${_n} PROPERTIES BUILD_RPATH "${CMAKE_BINARY_DIR}" INSTALL_RPATH "$ORIGIN")
            xxc_freestanding_compile_options(shfini_${_n} PRIVATE)
            xxc_freestanding_link_options(shfini_${_n})
        endforeach()
        target_link_libraries(shfini_b PUBLIC shfini_a)

        xxc_add_test(shfini_test test/shfini.ppc)
        target_link_libraries(xxc_shfini_test PRIVATE shfini_b)
        add_custom_target(check_shfini
            COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:xxc_shfini_test>
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/CheckShfini.cmake"
            DEPENDS xxc_shfini_test USES_TERMINAL)
        add_dependencies(check check_shfini)
    endif()

    xxc_add_test(class_test test/clsx.ppc)
    if (XXC_TESTS_USES_SHARED AND (LINUX OR XXC_FREEBSD))
        set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/test/clsmod.c" PROPERTIES LANGUAGE C)
        add_library(clsmod SHARED "${CMAKE_CURRENT_SOURCE_DIR}/test/clsmod.c")
        target_compile_definitions(clsmod PRIVATE XXC_USING_SHARED_LIB)
        target_link_libraries(clsmod PRIVATE xxc::xxc_shared)
        set_target_properties(clsmod PROPERTIES BUILD_RPATH "${CMAKE_BINARY_DIR}" INSTALL_RPATH "$ORIGIN")
        xxc_freestanding_compile_options(clsmod PRIVATE)
        xxc_freestanding_link_options(clsmod)
        target_link_libraries(xxc_class_test PRIVATE clsmod)
        add_custom_target(check_class_test
            COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:xxc_class_test>
                    "-DLIBS=$<TARGET_FILE:xxc_shared>|$<TARGET_FILE:minicrt_shared>|$<TARGET_FILE:clsmod>"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/CheckClassExports.cmake"
            DEPENDS xxc_class_test USES_TERMINAL VERBATIM)
        add_dependencies(check check_class_test)
    else()
        target_sources(xxc_class_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/test/clsmod.c")
    endif()
endif()

if (XXC_BUILD_DEMO)
    set(XXC_DEMO_LIB xxc::xxc)
    if (XXC_DEMO_USES_SHARED)
        if (NOT TARGET xxc::xxc_shared)
            message(FATAL_ERROR "XXC_DEMO_USES_SHARED requires the shared xxc target to exist")
        endif()
        set(XXC_DEMO_LIB xxc::xxc_shared)
    endif()

    function(xxc_add_demo name source)
        set(_xxc_demo_source "${CMAKE_CURRENT_SOURCE_DIR}/${source}")

        set_source_files_properties("${_xxc_demo_source}" PROPERTIES LANGUAGE C)

        add_executable(
            xxc_demo_${name}
            "${_xxc_demo_source}"
            ${XXC_EXEC_STARTUP}
            ${XXC_EXEC_CRT0}
        )
        set_target_properties(xxc_demo_${name} PROPERTIES
            OUTPUT_NAME ${name}
        )

        if (XXC_DEMO_USES_SHARED)
            target_compile_definitions(xxc_demo_${name} PRIVATE XXC_USING_SHARED_LIB)
            set_target_properties(xxc_demo_${name} PROPERTIES
                BUILD_RPATH "${CMAKE_BINARY_DIR}"
                INSTALL_RPATH "$ORIGIN"
            )
        endif()

        target_link_libraries(xxc_demo_${name} PRIVATE ${XXC_DEMO_LIB})
        xxc_freestanding_compile_options(xxc_demo_${name} PRIVATE)
        xxc_freestanding_link_options(xxc_demo_${name})
    endfunction()

    if (WIN32)
        include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/WindowedDemo.cmake")
        xxc_add_windowed_demo(gemrush 
            examples/game-demo.ppc examples/gemrush/platform/win32/gemrush.rc
            examples/extra/win32/display.ppc examples/extra/display-base.ppc
            examples/gemrush/platform/platform-base.ppc examples/gemrush/platform/win32/platform.ppc
            examples/gemrush/engine/gemrush.ppc examples/gemrush/engine/entities/Entity.ppc examples/gemrush/engine/entities/Player.ppc
            examples/gemrush/engine/entities/Gem.ppc examples/gemrush/engine/entities/GoldBar.ppc examples/gemrush/engine/entities/Fireball.ppc
        )
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            target_compile_definitions(xxc_demo_gemrush PRIVATE XXC_NO_RTTI_CHECKED_CAST)
        endif()
        xxc_add_windowed_demo(bmp      
            examples/bmp-demo.ppc      
            examples/extra/win32/display.ppc examples/extra/display-base.ppc
        )
    endif()

    xxc_add_demo(app            examples/app-demo.ppc)
    xxc_add_demo(socket         examples/socket-demo.ppc)
    xxc_add_demo(http           examples/http-demo.ppc)
    xxc_add_demo(hello          examples/hello-world.ppc)
    xxc_add_demo(echo           examples/echo.ppc)
    xxc_add_demo(echo-simple    examples/echo-simple.ppc)
    xxc_add_demo(cat            examples/cat.ppc)
endif()

set(CPACK_GENERATOR "DEB")
set(CPACK_DEB_COMPONENT_INSTALL ON)
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "plusplusc")
set(CPACK_PACKAGE_NAME "plusplusc")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_DEBIAN_LIBXXC_PACKAGE_NAME "libxxc")
set(CPACK_DEBIAN_LIBXXC-HEADERS_PACKAGE_NAME "libxxc-headers")
set(CPACK_DEBIAN_LIBXXC-HEADERS_PACKAGE_DEPENDS "libxxc (= ${PROJECT_VERSION})")
include(CPack)