# The editor's side of VPX plugin hosting (VpxHost), and the plugins built with the editor.
#
# colorizing_qt_v2_vpx is the only target that sees the plugin SDK: its header has no SDK
# types. Like the SDK it is C++20, as the whole editor is now.

add_library(colorizing_qt_v2_vpx STATIC
    EditorApi.cpp
    EditorApi.h
    EditorApiHost.h
    PupHost.cpp
    PupHost.h
    VpxHost.cpp
    VpxHost.h
)
target_include_directories(colorizing_qt_v2_vpx PUBLIC "${PROJECT_SOURCE_DIR}/app")
target_link_libraries(colorizing_qt_v2_vpx PUBLIC Qt6::Core Qt6::Gui PRIVATE colorizing_qt_v2_core)
colorizing_qt_v2_enable_warnings(colorizing_qt_v2_vpx)

# colorizing_qt_v2_copy_media_runtime(<target>): on Windows, the ffmpeg DLLs beside the target's
# executable, where VPX's decoder in vpxhost::media opens them (under VPX's names, as
# build-media-libs.sh names them). Elsewhere the executable links them. Defined before anything
# returns, so that every executable can call it.
function(colorizing_qt_v2_copy_media_runtime target)
    get_property(media_prefix GLOBAL PROPERTY COLORIZINGDMD_VPX_MEDIA_PREFIX)
    if(WIN32 AND media_prefix)
        set(patterns)
        foreach(lib avcodec avformat avutil swresample swscale)
            list(APPEND patterns "${media_prefix}/bin/${lib}*.dll")
        endforeach()
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" "-DPATTERNS=$<JOIN:${patterns},$<COMMA>>"
                    "-DDESTINATION=$<TARGET_FILE_DIR:${target}>"
                    -P "${PROJECT_SOURCE_DIR}/app/vpx/CopyLibraries.cmake"
            VERBATIM)
    endif()
endfunction()

set(vpx_libvpxhost_dir "")
set(vpx_vpinball_dir "")
if(COLORIZINGDMD_LIBVPXHOST_DIR)
    get_filename_component(vpx_libvpxhost_dir "${COLORIZINGDMD_LIBVPXHOST_DIR}" ABSOLUTE
        BASE_DIR "${PROJECT_SOURCE_DIR}")
endif()
if(COLORIZINGDMD_VPINBALL_DIR)
    get_filename_component(vpx_vpinball_dir "${COLORIZINGDMD_VPINBALL_DIR}" ABSOLUTE
        BASE_DIR "${PROJECT_SOURCE_DIR}")
endif()

if(NOT vpx_libvpxhost_dir OR NOT vpx_vpinball_dir)
    if(vpx_libvpxhost_dir OR vpx_vpinball_dir)
        message(FATAL_ERROR
            "VPX plugin hosting needs both COLORIZINGDMD_LIBVPXHOST_DIR and "
            "COLORIZINGDMD_VPINBALL_DIR.")
    endif()
    if(COLORIZINGDMD_DMDUTIL_PREFIX)
        message(FATAL_ERROR
            "DMD output goes through VPX's DMDUtil plugin: COLORIZINGDMD_DMDUTIL_PREFIX needs "
            "COLORIZINGDMD_LIBVPXHOST_DIR and COLORIZINGDMD_VPINBALL_DIR as well.")
    endif()
    message(STATUS "VPX plugins: off (no COLORIZINGDMD_LIBVPXHOST_DIR / COLORIZINGDMD_VPINBALL_DIR)")
    return()
endif()

if(NOT EXISTS "${vpx_libvpxhost_dir}/include/vpxhost/PluginBus.h")
    message(FATAL_ERROR "No libvpxhost in '${vpx_libvpxhost_dir}'.")
endif()
set(VPXHOST_VPINBALL_DIR "${vpx_vpinball_dir}" CACHE PATH "" FORCE)
set(VPXHOST_BUILD_TESTS OFF CACHE BOOL "" FORCE)

# Video for VPX's PUP plugin: since vpinball bc03310 PUP does not decode video itself, it asks
# the host for a MediaAPI (plugins/MediaPlugin.h) and calls VPXPluginAPI::UpdateTextureFromFrame
# for every frame. libvpxhost's vpxhost::media answers with VPX's own decoder, on the ffmpeg of
# the media libraries (packaging/build-media-libs.sh), which the editor then links (Windows:
# opens beside the executable).
set(COLORIZINGDMD_MEDIA_PREFIX "" CACHE PATH
    "Media libraries from packaging/build-media-libs.sh; empty builds without PuP")
set(vpx_media_prefix "")
if(COLORIZINGDMD_MEDIA_PREFIX)
    get_filename_component(vpx_media_prefix "${COLORIZINGDMD_MEDIA_PREFIX}" ABSOLUTE)
    if(NOT EXISTS "${vpx_vpinball_dir}/plugins/plugins/MediaPlugin.h")
        message(FATAL_ERROR "The vpinball checkout '${vpx_vpinball_dir}' has no MediaPlugin.h: "
            "PUP needs vpinball bc03310 or later with libvpxhost's vpxhost::media.")
    endif()
    set(VPXHOST_BUILD_MEDIA ON CACHE BOOL "" FORCE)
    set(VPXHOST_FFMPEG_INCLUDE_DIR "${vpx_media_prefix}/include" CACHE PATH "" FORCE)
    set(VPXHOST_FFMPEG_LIBRARY_DIR "${vpx_media_prefix}/lib" CACHE PATH "" FORCE)
else()
    set(VPXHOST_BUILD_MEDIA OFF CACHE BOOL "" FORCE)
endif()

add_subdirectory("${vpx_libvpxhost_dir}" "${CMAKE_BINARY_DIR}/libvpxhost" EXCLUDE_FROM_ALL)
set(vpxhost_targets vpxhost)
if(vpx_media_prefix)
    list(APPEND vpxhost_targets vpxhost_media)
endif()
foreach(vpxhost_target ${vpxhost_targets})
    set_target_properties(${vpxhost_target} PROPERTIES COMPILE_WARNING_AS_ERROR OFF)
    if(MSVC)
        target_compile_options(${vpxhost_target} PRIVATE /w)
    else()
        target_compile_options(${vpxhost_target} PRIVATE -w)
    endif()
endforeach()
# Its include folders (and the plugin SDK's) are third-party headers here.
get_target_property(vpxhost_include_dirs vpxhost INTERFACE_INCLUDE_DIRECTORIES)
set_property(TARGET vpxhost APPEND PROPERTY
    INTERFACE_SYSTEM_INCLUDE_DIRECTORIES ${vpxhost_include_dirs})

set_target_properties(colorizing_qt_v2_vpx PROPERTIES CXX_STANDARD 20)
target_sources(colorizing_qt_v2_vpx PRIVATE TextureImage.cpp TextureImage.h)
target_link_libraries(colorizing_qt_v2_vpx PRIVATE vpxhost::vpxhost)
target_compile_definitions(colorizing_qt_v2_vpx PRIVATE COLORIZINGDMD_HAS_VPX_PLUGINS)
if(vpx_media_prefix)
    target_link_libraries(colorizing_qt_v2_vpx PRIVATE vpxhost::media)
    target_compile_definitions(colorizing_qt_v2_vpx PRIVATE COLORIZINGDMD_HAS_VPXHOST_MEDIA)
    set_property(GLOBAL PROPERTY COLORIZINGDMD_VPX_MEDIA_PREFIX "${vpx_media_prefix}")
    message(STATUS "Video for plugins: vpxhost::media on ffmpeg from ${vpx_media_prefix}")
endif()
# The editor API for plugins (plugin-api/ColorizingDMDPlugin.h, a C header on top of the SDK's
# MsgPlugin.h). Public, so that tests can call it as a plugin does.
target_include_directories(colorizing_qt_v2_vpx SYSTEM PUBLIC "${vpx_vpinball_dir}/plugins")
target_include_directories(colorizing_qt_v2_vpx PUBLIC "${PROJECT_SOURCE_DIR}/plugin-api")
target_compile_definitions(colorizing_qt_v2_vpx PUBLIC COLORIZINGDMD_HAS_EDITOR_PLUGIN_API)
message(STATUS "VPX plugins: libvpxhost from ${vpx_libvpxhost_dir}, SDK from ${vpx_vpinball_dir}")

# Plugins built here go into <build>/vpx-plugins/<name>/ with their plugin.cfg, as VPX ships
# them; a development build finds them there, and the packaging scripts copy the folder.
set(vpx_plugin_dir "${CMAKE_BINARY_DIR}/vpx-plugins")
target_compile_definitions(colorizing_qt_v2_vpx PRIVATE
    COLORIZINGDMD_BUILD_VPX_PLUGIN_DIR="${vpx_plugin_dir}")

if(NOT COLORIZINGDMD_DMDUTIL_PREFIX)
    message(STATUS "DMD output: off (no COLORIZINGDMD_DMDUTIL_PREFIX)")
    return()
endif()

# The DMDUtil plugin, from the vpinball checkout, linked with the staged libdmdutil.
get_filename_component(dmdutil_prefix "${COLORIZINGDMD_DMDUTIL_PREFIX}" ABSOLUTE)
find_library(COLORIZINGDMD_DMDUTIL_LIBRARY NAMES dmdutil dmdutil64
    PATHS "${dmdutil_prefix}/lib" NO_DEFAULT_PATH)
if(NOT COLORIZINGDMD_DMDUTIL_LIBRARY OR NOT EXISTS "${dmdutil_prefix}/include/DMDUtil/DMD.h")
    message(FATAL_ERROR
        "No libdmdutil in '${dmdutil_prefix}': stage it with packaging/build-libdmdutil.sh, "
        "or leave COLORIZINGDMD_DMDUTIL_PREFIX empty to build without DMD output.")
endif()
set(dmdutil_plugin_source "${vpx_vpinball_dir}/plugins/dmdutil")
if(NOT EXISTS "${dmdutil_plugin_source}/DMDUtilPlugin.cpp")
    message(FATAL_ERROR "No DMDUtil plugin in '${dmdutil_plugin_source}'.")
endif()

add_library(DMDUtilPlugin MODULE "${dmdutil_plugin_source}/DMDUtilPlugin.cpp")
# Third-party code: its warnings are not this project's to fix.
set_target_properties(DMDUtilPlugin PROPERTIES
    CXX_STANDARD 20 PREFIX "" COMPILE_WARNING_AS_ERROR OFF)
if(MSVC)
    target_compile_options(DMDUtilPlugin PRIVATE /w)
else()
    target_compile_options(DMDUtilPlugin PRIVATE -w)
endif()
# third-party/include for PinMAME's plugin header (pinmame/PinMAMEPlugin.h, which CI fetches).
target_include_directories(DMDUtilPlugin PRIVATE
    "${vpx_vpinball_dir}/plugins"
    "${dmdutil_prefix}/include"
    "${vpx_vpinball_dir}/third-party/include"
)
target_link_libraries(DMDUtilPlugin PRIVATE "${COLORIZINGDMD_DMDUTIL_LIBRARY}")
# The names plugin.cfg gives the library.
if(WIN32)
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        set_target_properties(DMDUtilPlugin PROPERTIES OUTPUT_NAME plugin-dmdutil64)
    else()
        set_target_properties(DMDUtilPlugin PROPERTIES OUTPUT_NAME plugin-dmdutil)
    endif()
else()
    set_target_properties(DMDUtilPlugin PROPERTIES OUTPUT_NAME plugin-dmdutil)
endif()
if(APPLE)
    # libdmdutil and the libraries it loads lie beside the plugin. They name each other by
    # @rpath; dyld also searches the rpaths of the image that loaded them, this one.
    set_target_properties(DMDUtilPlugin PROPERTIES
        SUFFIX ".dylib"
        BUILD_WITH_INSTALL_RPATH ON
        INSTALL_RPATH "@loader_path")
elseif(UNIX)
    set_target_properties(DMDUtilPlugin PROPERTIES
        BUILD_WITH_INSTALL_RPATH ON
        INSTALL_RPATH "$ORIGIN")
endif()

# The plugin's folder: plugin.cfg, the plugin, libdmdutil and its libraries. On Windows the
# plugin loader adds the folder to the DLL search path while it loads the plugin.
set(dmdutil_plugin_dir "${vpx_plugin_dir}/dmdutil")
set(dmdutil_runtime_libraries
    "${dmdutil_prefix}/lib/*.dylib" "${dmdutil_prefix}/lib/*.so*" "${dmdutil_prefix}/lib/*.dll")
add_custom_command(TARGET DMDUtilPlugin POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${dmdutil_plugin_dir}"
    COMMAND "${CMAKE_COMMAND}" -E copy "${dmdutil_plugin_source}/plugin.cfg"
            "${dmdutil_plugin_dir}/plugin.cfg"
    COMMAND "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:DMDUtilPlugin>" "${dmdutil_plugin_dir}/"
    COMMAND "${CMAKE_COMMAND}" "-DPATTERNS=$<JOIN:${dmdutil_runtime_libraries},$<COMMA>>"
            "-DDESTINATION=${dmdutil_plugin_dir}" -P "${CMAKE_CURRENT_SOURCE_DIR}/CopyLibraries.cmake"
    VERBATIM
)
# Built with the editor, so a build always has it.
add_dependencies(colorizing_qt_v2_vpx DMDUtilPlugin)
message(STATUS "DMD output: DMDUtil plugin with libdmdutil from ${dmdutil_prefix}")

# ---- VPX's PUP plugin (Pin Up Player), for the PuP tester ----------------------------------
# Built from the vpinball checkout against what packaging/build-media-libs.sh installs (SDL3,
# SDL3_image, SDL3_ttf, libpupdmd), into <build>/vpx-plugins/pup with its plugin.cfg and the
# media libraries. The plugin's videos are decoded by the host (vpxhost::media, above); the
# ffmpeg in the plugin's folder serves the editor's movie clip import.
if(NOT vpx_media_prefix)
    message(STATUS "PuP: off (no COLORIZINGDMD_MEDIA_PREFIX)")
    return()
endif()
set(media_prefix "${vpx_media_prefix}")
if(NOT EXISTS "${media_prefix}/include/SDL3/SDL.h" OR
   NOT EXISTS "${media_prefix}/include/libavformat/avformat.h" OR
   NOT EXISTS "${media_prefix}/include/pupdmd.h")
    message(FATAL_ERROR
        "No media libraries in '${media_prefix}': build them with "
        "packaging/build-media-libs.sh, or leave COLORIZINGDMD_MEDIA_PREFIX empty.")
endif()
set(pup_plugin_source "${vpx_vpinball_dir}/plugins/pup")
if(NOT EXISTS "${pup_plugin_source}/PUPPlugin.cpp")
    message(FATAL_ERROR "No PUP plugin in '${pup_plugin_source}'.")
endif()

file(GLOB pup_plugin_sources "${pup_plugin_source}/*.cpp")
add_library(PUPPlugin MODULE
    ${pup_plugin_sources}
    "${pup_plugin_source}/DMDOverlay/DMDOverlay.cpp"
    "${vpx_vpinball_dir}/plugins/nixie/NixieLayoutFile.cpp"
    "${vpx_vpinball_dir}/plugins/plugins/B2SPluginEventStream.cpp"
    "${vpx_vpinball_dir}/plugins/plugins/ResURIResolver.cpp"
)
# Third-party code: its warnings are not this project's to fix.
set_target_properties(PUPPlugin PROPERTIES
    CXX_STANDARD 20 PREFIX "" COMPILE_WARNING_AS_ERROR OFF)
if(MSVC)
    target_compile_options(PUPPlugin PRIVATE /w)
else()
    target_compile_options(PUPPlugin PRIVATE -w)
endif()
# The media prefix first: the vpinball checkout's third-party/include may hold other versions
# of the same headers (a tree vpinball's own build staged). From there only RSJparser and
# unordered_dense.
target_include_directories(PUPPlugin PRIVATE
    "${media_prefix}/include"
    "${vpx_vpinball_dir}/plugins"
    "${pup_plugin_source}"
    "${vpx_vpinball_dir}/third-party/include"
)
find_library(pup_sdl3 NAMES SDL3 PATHS "${media_prefix}/lib" NO_DEFAULT_PATH REQUIRED)
find_library(pup_sdl3_image NAMES SDL3_image PATHS "${media_prefix}/lib" NO_DEFAULT_PATH REQUIRED)
find_library(pup_sdl3_ttf NAMES SDL3_ttf PATHS "${media_prefix}/lib" NO_DEFAULT_PATH REQUIRED)
find_library(pup_pupdmd NAMES pupdmd pupdmd64 PATHS "${media_prefix}/lib" NO_DEFAULT_PATH
    REQUIRED)
target_link_libraries(PUPPlugin PRIVATE ${pup_sdl3} ${pup_sdl3_image} ${pup_sdl3_ttf} ${pup_pupdmd})
if(WIN32)
    set_target_properties(PUPPlugin PROPERTIES OUTPUT_NAME plugin-pup64)
else()
    set_target_properties(PUPPlugin PROPERTIES OUTPUT_NAME plugin-pup)
endif()
if(APPLE)
    set_target_properties(PUPPlugin PROPERTIES
        SUFFIX ".dylib"
        BUILD_WITH_INSTALL_RPATH ON
        INSTALL_RPATH "@loader_path")
elseif(UNIX)
    set_target_properties(PUPPlugin PROPERTIES
        BUILD_WITH_INSTALL_RPATH ON
        INSTALL_RPATH "$ORIGIN")
endif()

# The plugin's folder: plugin.cfg, the plugin, the media libraries and libpupdmd.
set(pup_plugin_dir "${vpx_plugin_dir}/pup")
set(pup_runtime_libraries
    "${media_prefix}/lib/*.dylib" "${media_prefix}/lib/*.so*" "${media_prefix}/bin/*.dll")
add_custom_command(TARGET PUPPlugin POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${pup_plugin_dir}"
    COMMAND "${CMAKE_COMMAND}" -E copy "${pup_plugin_source}/plugin.cfg" "${pup_plugin_dir}/plugin.cfg"
    COMMAND "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:PUPPlugin>" "${pup_plugin_dir}/"
    COMMAND "${CMAKE_COMMAND}" "-DPATTERNS=$<JOIN:${pup_runtime_libraries},$<COMMA>>"
            "-DDESTINATION=${pup_plugin_dir}" -P "${CMAKE_CURRENT_SOURCE_DIR}/CopyLibraries.cmake"
    VERBATIM
)
add_dependencies(colorizing_qt_v2_vpx PUPPlugin)
message(STATUS "PuP: PUP plugin with media libraries from ${media_prefix}")
