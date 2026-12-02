include_guard(GLOBAL)

function(xxc_windowed_startup_target)
    if (TARGET xxc_win32_windowed_startup)
        return()
    endif()

    set(_root "${PROJECT_SOURCE_DIR}")
    add_library(xxc_win32_windowed_startup OBJECT
        "${_root}/platform/win32/exemain.c"
        "${_root}/platform/win32/tls.c"
        "${_root}/libminicrt/src/crt1.c"
    )
    target_include_directories(xxc_win32_windowed_startup PRIVATE
        "${_root}/libminicrt/include"
        "${_root}/platform"
    )
    target_compile_definitions(xxc_win32_windowed_startup PRIVATE
        _CORECRT_BUILD
        WIN32_LEAN_AND_MEAN
        XXC_WIN32_WINDOWED
    )

    if (XXC_DEMO_USES_SHARED)
        target_compile_definitions(xxc_win32_windowed_startup PRIVATE XXC_USING_SHARED_LIB)
    endif()
    xxc_freestanding_compile_options(xxc_win32_windowed_startup PRIVATE)
endfunction()

function(xxc_add_windowed_demo name)
    xxc_windowed_startup_target()

    set(_srcs)
    foreach(_s IN LISTS ARGN)
        get_filename_component(_ext "${_s}" EXT)
        if (NOT _ext STREQUAL ".rc")
            set_source_files_properties("${PROJECT_SOURCE_DIR}/${_s}" PROPERTIES LANGUAGE C)
        endif()
        list(APPEND _srcs "${PROJECT_SOURCE_DIR}/${_s}")
    endforeach()

    set(_extra)
    if (XXC_DEMO_USES_SHARED)
        list(APPEND _extra $<TARGET_OBJECTS:xxc_ssp>)
    endif()

    add_executable(xxc_demo_${name} WIN32 ${_srcs}
        $<TARGET_OBJECTS:xxc_win32_windowed_startup> ${_extra})
    set_target_properties(xxc_demo_${name} PROPERTIES OUTPUT_NAME ${name})
    target_include_directories(xxc_demo_${name} PRIVATE "${PROJECT_SOURCE_DIR}/examples")
    target_link_libraries(xxc_demo_${name} PRIVATE ${XXC_DEMO_LIB} user32 gdi32 winmm)

    if (XXC_DEMO_USES_SHARED)
        target_compile_definitions(xxc_demo_${name} PRIVATE XXC_USING_SHARED_LIB)
    endif()

    xxc_freestanding_compile_options(xxc_demo_${name} PRIVATE)
    xxc_freestanding_link_options(xxc_demo_${name})

    if (MSVC OR CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
        target_link_options(xxc_demo_${name} PRIVATE
            "LINKER:/ENTRY:WinMainCRTStartup" "LINKER:/SUBSYSTEM:WINDOWS")
    elseif (MINGW OR CMAKE_C_COMPILER_ID STREQUAL "GNU")
        target_link_options(xxc_demo_${name} PRIVATE
            "LINKER:-e,WinMainCRTStartup" "LINKER:--subsystem,windows")
    else()
        target_link_options(xxc_demo_${name} PRIVATE
            "LINKER:/ENTRY:WinMainCRTStartup" "LINKER:/SUBSYSTEM:WINDOWS")
    endif()
endfunction()
