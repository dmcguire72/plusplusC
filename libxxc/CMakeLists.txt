if (NOT TARGET xxc)
    set(XXC_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/src/class.ppc
        ${CMAKE_CURRENT_SOURCE_DIR}/src/app.ppc
        ${CMAKE_CURRENT_SOURCE_DIR}/src/argparse.ppc
        ${CMAKE_CURRENT_SOURCE_DIR}/src/stream.ppc
        ${CMAKE_CURRENT_SOURCE_DIR}/src/FileStream.ppc
        ${CMAKE_CURRENT_SOURCE_DIR}/src/FSPath.ppc
        ${CMAKE_CURRENT_SOURCE_DIR}/src/MemoryStream.ppc
        ${CMAKE_CURRENT_SOURCE_DIR}/src/socket.ppc
        ${CMAKE_CURRENT_SOURCE_DIR}/src/Map.ppc
        ${CMAKE_CURRENT_SOURCE_DIR}/src/Runnable.ppc
        ${CMAKE_CURRENT_SOURCE_DIR}/src/Thread.ppc
        ${CMAKE_CURRENT_SOURCE_DIR}/src/Environment.ppc
        ${CMAKE_CURRENT_SOURCE_DIR}/src/ProcessStream.ppc
        ${CMAKE_CURRENT_SOURCE_DIR}/src/Process.ppc
    )

    set(XXC_HTTP_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/src/http.ppc
        ${CMAKE_CURRENT_SOURCE_DIR}/src/HTTPConnection.ppc
        ${CMAKE_CURRENT_SOURCE_DIR}/src/HTTPMessage.ppc
        ${CMAKE_CURRENT_SOURCE_DIR}/src/HTTPServer.ppc
    )

    set_source_files_properties(
        ${XXC_SOURCES}
        ${XXC_HTTP_SOURCES}
        PROPERTIES LANGUAGE C
    )

    add_library(xxc_objects OBJECT ${XXC_SOURCES})
    add_library(xxc_http_objects OBJECT ${XXC_HTTP_SOURCES})

    foreach(tgt xxc_objects xxc_http_objects)
        target_include_directories(${tgt} PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/libminicrt/include>
            $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/platform>
        )

        if (WIN32)
            target_compile_definitions(${tgt} PUBLIC WIN32_LEAN_AND_MEAN)
        endif()

        xxc_freestanding_compile_options(${tgt} PUBLIC)
    endforeach()

    add_library(xxc STATIC
        $<TARGET_OBJECTS:xxc_objects>
        $<TARGET_OBJECTS:xxc_http_objects>
        ${CMAKE_CURRENT_SOURCE_DIR}/include/class.pph
        ${CMAKE_CURRENT_SOURCE_DIR}/include/app.pph
        ${CMAKE_CURRENT_SOURCE_DIR}/include/argparse.pph
        ${CMAKE_CURRENT_SOURCE_DIR}/include/stream.pph
        ${CMAKE_CURRENT_SOURCE_DIR}/include/files.pph
        ${CMAKE_CURRENT_SOURCE_DIR}/include/fs.pph
        ${CMAKE_CURRENT_SOURCE_DIR}/include/mems.pph
        ${CMAKE_CURRENT_SOURCE_DIR}/include/map.pph
        ${CMAKE_CURRENT_SOURCE_DIR}/include/runnable.pph
        ${CMAKE_CURRENT_SOURCE_DIR}/include/thread.pph
        ${CMAKE_CURRENT_SOURCE_DIR}/include/process.pph
        ${CMAKE_CURRENT_SOURCE_DIR}/include/environment.pph
        ${CMAKE_CURRENT_SOURCE_DIR}/include/http.pph
    )

    add_library(xxc::xxc ALIAS xxc)

    add_library(xxc_shared_core SHARED
        $<TARGET_OBJECTS:xxc_objects>
    )

    set_target_properties(xxc_shared_core PROPERTIES
        RUNTIME_OUTPUT_NAME xxc
        LIBRARY_OUTPUT_NAME xxc
        ARCHIVE_OUTPUT_NAME xxc_shared
        WINDOWS_EXPORT_ALL_SYMBOLS ON
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
        LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
        ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
    )

    target_compile_definitions(xxc_shared_core PRIVATE XXC_BUILDING_SHARED_LIB)

    if (WIN32)
        add_library(xxc_ssp OBJECT
            ${CMAKE_SOURCE_DIR}/libminicrt/src/stackprot.c
        )

        set_source_files_properties(
            ${CMAKE_SOURCE_DIR}/libminicrt/src/stackprot.c
            PROPERTIES LANGUAGE C
        )

        target_include_directories(xxc_ssp PRIVATE
            ${CMAKE_SOURCE_DIR}/libminicrt/include
            ${CMAKE_SOURCE_DIR}/platform
        )

        target_compile_definitions(xxc_ssp PRIVATE
            XXC_USING_SHARED_LIB
            _CORECRT_BUILD
        )

        xxc_freestanding_compile_options(xxc_ssp PRIVATE)

        target_sources(xxc_shared_core PRIVATE
            $<TARGET_OBJECTS:xxc_ssp>
        )
    endif()

    add_library(xxc_http SHARED
        $<TARGET_OBJECTS:xxc_http_objects>
        ${CMAKE_CURRENT_SOURCE_DIR}/include/http.pph
    )

    set_target_properties(xxc_http PROPERTIES
        RUNTIME_OUTPUT_NAME xxc_http
        LIBRARY_OUTPUT_NAME xxc_http
        ARCHIVE_OUTPUT_NAME xxc_http
        WINDOWS_EXPORT_ALL_SYMBOLS ON
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
        LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
        ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
    )

    target_compile_definitions(xxc_http PRIVATE XXC_BUILDING_SHARED_LIB)

    add_library(xxc::xxc_http ALIAS xxc_http)

    target_link_libraries(xxc_shared_core PUBLIC minicrt_shared)

    if (WIN32)
        target_link_libraries(xxc_shared_core PUBLIC sys_win32_dll)
    endif()

    target_link_libraries(xxc_http PRIVATE
        xxc_shared_core
        minicrt_shared
    )

    if (WIN32)
        target_sources(xxc_http PRIVATE
            $<TARGET_OBJECTS:xxc_ssp>
        )
        target_link_libraries(xxc_http PRIVATE
            sys_win32_dll
        )
    endif()

    add_library(xxc_shared INTERFACE)

    target_link_libraries(xxc_shared INTERFACE
        xxc_shared_core
        xxc_http
    )

    add_library(xxc::xxc_shared ALIAS xxc_shared)

    target_link_libraries(xxc PUBLIC
        xxc::minicrt
    )

    target_link_libraries(minicrt PUBLIC xxc)

    set(XXC_TARGETS
        xxc
        xxc_shared_core
        xxc_http
    )

    foreach(tgt IN LISTS XXC_TARGETS)
        target_include_directories(${tgt} PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        )

        if (WIN32)
            target_compile_definitions(${tgt} PUBLIC WIN32_LEAN_AND_MEAN)
        endif()

        xxc_freestanding_compile_options(${tgt} PUBLIC)
    endforeach()

    xxc_freestanding_link_options(xxc_shared_core)
    xxc_freestanding_link_options(xxc_http)

    install(TARGETS ${XXC_TARGETS}
        LIBRARY DESTINATION lib COMPONENT libxxc
        ARCHIVE DESTINATION lib COMPONENT libxxc-headers
        RUNTIME DESTINATION bin COMPONENT libxxc
    )

    install(DIRECTORY include/
        DESTINATION include/xxc
        COMPONENT libxxc-headers
    )
endif()