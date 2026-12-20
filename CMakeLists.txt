cmake_minimum_required(VERSION 3.21)
project(Blobset-Tools VERSION 2.1.11.90 LANGUAGES CXX)

if(WIN32)
    enable_language(RC)
    # The exe's version info and icon: windows_assets.rc.in with this project's version filled in.
    string(TIMESTAMP BT_COPYRIGHT_YEAR "%Y")
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/windows_assets.rc.in"
                   "${CMAKE_CURRENT_BINARY_DIR}/windows_assets.rc" @ONLY NEWLINE_STYLE CRLF)
    set(WIN32_EXE_ICON "${CMAKE_CURRENT_BINARY_DIR}/windows_assets.rc")
endif()

# Enforce C++20 standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# MinGW: big objects (the compiled QML of the larger views has more sections than the default COFF limit of 32767,
# so debug builds fail in the assembler with "too many sections").
if(MINGW)
    add_compile_options(-Wa,-mbig-obj)
endif()

# Auto-wire Qt Meta-Object Compiler, Resource Compiler, and UI Compiler
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Find Qt 6.11.2 and required target modules
find_package(Qt6 6.11.2 COMPONENTS
    Core
    Gui
    Qml
    Quick
    QuickControls2
    QuickDialogs2
    Widgets
    Concurrent
    Xml
    Multimedia
    Quick3D
    Network
    REQUIRED)

find_package(OpenMP REQUIRED)

qt_standard_project_setup(REQUIRES 6.11.2)

# Application Executable Mapping - Bundling all C++ Backing Logics & Workers
qt_add_executable(Blobset-Tools
    src/main.cpp
	${WIN32_EXE_ICON}
    
    # Core Structures & Definitions
    src/core/core_defs.h
    src/core/asset_signatures.h
    src/core/package_stream.h
    src/core/utilities.h
    src/core/utilities.cpp
    src/core/blobset_asset_reader.h
    src/core/blobset_asset_reader.cpp
    src/core/blobset_entry_registry.h
    src/core/blobset_entry_registry.cpp
    src/core/creator_support.h
    src/core/creator_support.cpp
    src/core/bsb_file.h
    src/core/bsb_file.cpp
    src/core/bnk_file.h
    src/core/bnk_file.cpp
    src/core/wem_file.h
    src/core/wem_file.cpp
    src/core/blobset_file.h
    src/core/blobset_file.cpp
    src/core/gcm_texture.h
    src/core/gcm_texture.cpp
    src/core/fsb_file.h
    src/core/fsb_file.cpp
    src/core/mini_txpk_file.h
    src/core/mini_txpk_file.cpp
    src/core/m3mp_file.h
    src/core/m3mp_file.cpp
    src/core/rl26_save.h
    src/core/rl26_save.cpp
    src/core/rl26_appearance.h
    src/core/rl26_appearance.cpp
    src/core/rl26_character.h
    src/core/rl26_character.cpp
    src/core/rll4_character.h
    src/core/rll4_character.cpp
    src/core/rl26_kit.h
    src/core/rl26_kit.cpp
    src/core/mesh_file.h
    src/core/mesh_file.cpp
    src/core/pssg_mesh.cpp
    src/core/txpk_file.h
    src/core/txpk_file.cpp
    src/core/x360_texture.h
    src/core/x360_texture.cpp
    src/core/dll_mod_installer.h
    src/core/dll_mod_installer.cpp
    src/core/mod_library.h
    src/core/mod_library.cpp
    src/core/command_line.h
    src/core/command_line.cpp
    src/core/app_paths.h
    src/core/app_paths.cpp
    src/core/update_checker.h
    src/core/update_checker.cpp
    src/core/bigant_database.h
    src/core/bigant_database.cpp
    src/core/bigant_database_rll3.cpp
    src/core/pa_serial.h
    src/core/pa_serial.cpp
    src/core/pa_serial_names.cpp
    src/core/rl26_lists.h
    src/core/rl26_lists.cpp
    src/core/rl26_user_content.h
    src/core/rl26_user_content.cpp
    src/core/wwise_vorbis.h
    src/core/wwise_vorbis.cpp
    src/core/wwise_vorbis_codebooks.inc
    src/core/raw_table_model.h
    src/core/raw_table_model.cpp
    src/core/rll3_lists.h
    src/core/rll3_lists.cpp
    src/core/rll4_lists.h
    src/core/rll4_lists.cpp
    src/core/rll4_save_lists.h
    src/core/rll4_save_lists.cpp
    src/core/rll3_save_lists.h
    src/core/rll3_save_lists.cpp

    # Lua scripts: LuaJIT bytecode <-> Lua (M3MP viewer's LuaEditor.qml)
    src/core/lua_script.h
    src/core/lua_script.cpp
    # The V4 games' flat Lua data (flatluadata.blob.dat + .init.blob.luadata) <-> Lua (FlatLuaEditor.qml)
    src/core/flat_lua_data.h
    src/core/flat_lua_data.cpp
    src/core/gltf_writer.h
    src/core/gltf_writer.cpp
    src/core/player_rating.h
    src/core/player_rating.cpp
    src/core/r25_lists.h
    src/core/r25_lists.cpp
    src/core/rig_file.h
    src/core/rig_file.cpp
    src/core/lua_highlighter.h
    src/core/lua_highlighter.cpp
    src/thirdparty/ljd/ljd.h
    src/thirdparty/ljd/ljd.cpp
    src/thirdparty/ljd/ljd_internal.h
    src/thirdparty/ljd/ast/ast.h
    src/thirdparty/ljd/ast/ast.cpp
    src/thirdparty/ljd/ast/building_blocks.h
    src/thirdparty/ljd/ast/conditionBuilder.h
    src/thirdparty/ljd/ast/function.h
    src/thirdparty/ljd/bytecode/bytecode.h
    src/thirdparty/ljd/bytecode/bytecode.cpp
    src/thirdparty/ljd/bytecode/constants.h
    src/thirdparty/ljd/bytecode/instructions.h
    src/thirdparty/ljd/bytecode/prototype.h
    src/thirdparty/ljd/bytecode/prototype.cpp
    src/thirdparty/ljd/lua/lua.h
    src/thirdparty/ljd/lua/lua.cpp
	
    # Application Orchestrator
    src/core/app_orchestrator.h
    src/core/app_orchestrator.cpp

    # Binary Data Streams & Compression
    src/compression/compression_io.h
    src/compression/compression_io.cpp
    
    # Audio Conversion Logics
    src/audio/audio_decoder.h
    src/audio/audio_decoder.cpp
    src/audio/audio_player.h
    src/audio/audio_player.cpp
    
    # Graphics Processing Layer
    src/graphics/dds_image_provider.h
    src/graphics/dds_image_provider.cpp
    src/graphics/dds_processor.h
    src/graphics/dds_processor.cpp
    
    # Decoupled Multi-Threaded Workers
    src/workers/create_worker.h
    src/workers/create_worker.cpp
    src/workers/extract_worker.h
    src/workers/extract_worker.cpp
    src/workers/file_mapping_worker.h
    src/workers/file_mapping_worker.cpp
    src/workers/name_resolver_worker.h
    src/workers/name_resolver_worker.cpp
    src/workers/restore_worker.h
    src/workers/restore_worker.cpp
    src/core/hash_utility.h
    src/workers/modify_worker.h
    src/workers/modify_worker.cpp
    
    # Context Logic Bridges & Tool Managers
    src/managers/bnk_tool_manager.h
    src/managers/bnk_tool_manager.cpp
    src/managers/bsb_tool_manager.h
    src/managers/bsb_tool_manager.cpp
    src/managers/dds_viewer_bridge.h
    src/managers/dds_viewer_bridge.cpp
    src/managers/fmod_tool_manager.h
    src/managers/fmod_tool_manager.cpp
    src/managers/m3mp_tool_manager.h
    src/managers/m3mp_tool_manager.cpp
    src/managers/mesh_tool_manager.h
    src/managers/mesh_tool_manager.cpp
    src/managers/rl26_appearance_manager.h
    src/managers/rl26_appearance_manager.cpp
    src/managers/rl26_skin_compositor.h
    src/managers/rl26_skin_compositor.cpp
    src/managers/mesh_texture_export.h
    src/managers/mesh_texture_export.cpp
    src/managers/mod_manager.h
    src/managers/mod_manager.cpp
    src/managers/database_manager.h
    src/managers/database_manager.cpp
    src/managers/save_editor_manager.h
    src/managers/save_editor_manager.cpp
    src/managers/rll4_save_editor_manager.h
    src/managers/rll4_save_editor_manager.cpp
    src/managers/rll4_save_fields.inc
    src/managers/rll3_save_editor_manager.h
    src/managers/rll3_save_editor_manager.cpp
    src/managers/rll3_save_fields.inc
    src/managers/rll4_career_editor_manager.h
    src/managers/rll4_career_editor_manager.cpp
    src/managers/rl26_career_editor_manager.h
    src/managers/rl26_career_editor_manager.cpp
    src/managers/rl26_career_names.inc
    src/managers/r25_save_editor_manager.h
    src/managers/r25_save_editor_manager.cpp
    src/managers/r25_save_names.inc
    src/managers/commentary_editor_manager.h
    src/managers/commentary_editor_manager.cpp
    src/managers/dialogue_editor_manager.h
    src/managers/dialogue_editor_manager.cpp
    src/managers/flat_lua_manager.h
    src/managers/flat_lua_manager.cpp
    src/managers/rll4_career_fields.inc
    src/managers/rll3_career_editor_manager.h
    src/managers/rll3_career_editor_manager.cpp
    src/managers/rll3_career_fields.inc
    src/managers/career_match_stats.h
    src/managers/txpk_tool_manager.h
    src/managers/txpk_tool_manager.cpp
    
    # High-Performance UI Models
    src/models/xml_models.h
    src/models/xml_models.cpp
    src/models/tree_model.h
    src/models/tree_model.cpp
    src/models/hex_viewer_model.h
    src/models/hex_viewer_model.cpp
    src/models/file_mapping_editor_model.h
    src/models/file_mapping_editor_model.cpp
    src/models/string_table_model.h
    src/models/string_table_model.cpp
)

set_source_files_properties(qml/BtDarkStyle.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

# luajit-decompiler-v2 (src/thirdparty/ljd) needs char to be unsigned; it's third-party code, so no warnings.
set(BT_LJD_SOURCES
    src/thirdparty/ljd/ljd.cpp
    src/thirdparty/ljd/ast/ast.cpp
    src/thirdparty/ljd/bytecode/bytecode.cpp
    src/thirdparty/ljd/bytecode/prototype.cpp
    src/thirdparty/ljd/lua/lua.cpp)
if(MSVC)
    set_source_files_properties(${BT_LJD_SOURCES} PROPERTIES COMPILE_OPTIONS "/J;/w" SKIP_AUTOGEN ON)
else()
    set_source_files_properties(${BT_LJD_SOURCES} PROPERTIES COMPILE_OPTIONS "-funsigned-char;-w" SKIP_AUTOGEN ON)
endif()


# QML Module Mapping for Qt6 - Bundling all Blobset Dark-Themed Views
qt_add_qml_module(Blobset-Tools
    URI "com.wouldymods.blobset"
    VERSION 1.0
    RESOURCE_PREFIX "/qt/qml"
    RESOURCES
        assets/blobset_tools.ico
        assets/blobset_tools.png
        assets/rll4_save/OriginalPlayers.bin
        assets/rll4_save/NewMaleTeam.tem
        assets/rll4_save/NewFemaleTeam.tem
        assets/rll4_save/Demo_NewTeam.tem
        assets/rll4_save/NewMalePlayer.ply
        assets/rll4_save/NewFemalePlayer.ply
        assets/rll4_save/Demo_NewPlayer.ply
        assets/rll3_save/OriginalPlayers.bin
        assets/rll3_save/NewTeam.tem
        assets/rll3_save/NewPlayer.ply
        assets/blackorchid.png
        assets/editors/appearance_32.png
        assets/editors/available.png
        assets/editors/blue_arrow.png
        assets/editors/career_32.png
        assets/editors/career_settings.png
        assets/editors/comp_ladder.png
        assets/editors/details_32.png
        assets/editors/female.png
        assets/editors/good.png
        assets/editors/green_arrow.png
        assets/editors/injured.png
        assets/editors/jersey_32.png
        assets/editors/light_blue_arrow.png
        assets/editors/lineup_32.png
        assets/editors/male.png
        assets/editors/nsw_camp.png
        assets/editors/orange_arrow.png
        assets/editors/player_contracts.png
        assets/editors/player_selection.png
        assets/editors/player_stats_32.png
        assets/editors/player_status.png
        assets/editors/players_32.png
        assets/editors/qld_camp.png
        assets/editors/raw.png
        assets/editors/raw_database.png
        assets/editors/red_arrow.png
        assets/editors/retired.png
        assets/editors/roster_32.png
        assets/editors/stadium_32.png
        assets/editors/suspended.png
        assets/editors/team_scores.png
        assets/editors/team_selection.png
        assets/editors/teams_32.png
        assets/ext/alpha_32.png
        assets/ext/alpha_checked_32.png
        assets/ext/animset_32.png
        assets/ext/anims_32.png
        assets/ext/bank_32.png
        assets/ext/bmf_32.png
        assets/ext/bnk_32.png
        assets/ext/bsb_32.png
        assets/ext/career_editor_32.png
        assets/ext/check_updates_32.png
        assets/ext/close_32.png
        assets/ext/col_32.png
        assets/ext/commentary_editor_32.png
        assets/ext/compression_32.png
        assets/ext/create_32.png
        assets/ext/database_editor_32.png
        assets/ext/dat_32.png
        assets/ext/dds_32.png
        assets/ext/dialogue_editor_32.png
        assets/ext/extract_32.png
        assets/ext/fev1_32.png
        assets/ext/file_32.png
        assets/ext/file_mapping_32.png
        assets/ext/flip_image_32.png
        assets/ext/folder_32.png
        assets/ext/fsb_32.png
        assets/ext/grid_dark.bmp
        assets/ext/grid_light.bmp
        assets/ext/hjo_32.png
        assets/ext/info_32.png
        assets/ext/loading_32.png
        assets/ext/lua_32.png
        assets/ext/mat_32.png
        assets/ext/m3mp_32.png
        assets/ext/mapping_32.png
        assets/ext/mod_loader_32.png
        assets/ext/mod_manager_32.png
        assets/ext/menu_32.png
        assets/ext/mesh_32.png
        assets/ext/modify_32.png
        assets/ext/obj_32.png
        assets/ext/open_32.png
        assets/ext/png_32.png
        assets/ext/reset_32.png
        assets/ext/restore_backup_32.png
        assets/ext/save_32.png
        assets/ext/save_editor_32.png
        assets/ext/skip_32.png
        assets/ext/steam_32.png
        assets/ext/txpk_32.png
        assets/ext/txpl_32.png
        assets/ext/str_32.png
        assets/ext/txt_32.png
        assets/ext/vfmt_32.png
        assets/ext/wav_32.png
        assets/ext/wem_32.png
        assets/ext/wireframe_32.png
        assets/wouldy_mods.png
        assets/ext/wwise_32.png
    QML_FILES
        qml/main.qml
        qml/BtDarkStyle.qml
        qml/BtToolTip.qml
        qml/BtComboBox.qml
        qml/views/GameSelection.qml
        qml/views/MainForm.qml
        qml/subview_viewers/BNKViewer.qml
        qml/subview_viewers/BSBViewer.qml
        qml/subview_viewers/BSBCreator.qml
        qml/subview_viewers/DDSViewer.qml
        qml/subview_viewers/FileMappingEditor.qml
        qml/subview_viewers/ModManager.qml
        qml/subview_viewers/FMODViewer.qml
        qml/subview_viewers/HexViewer.qml
        qml/subview_viewers/StringEditor.qml
        qml/subview_viewers/CommentaryEditor.qml
        qml/subview_viewers/DialogueEditor.qml
        qml/subview_viewers/DatabaseEditor.qml
        qml/subview_viewers/SaveEditor.qml
        qml/subview_viewers/CareerEditor.qml
        qml/subview_viewers/RawDatabaseView.qml
        qml/subview_viewers/M3MPViewer.qml
        qml/subview_viewers/LuaEditor.qml
        qml/subview_viewers/FlatLuaEditor.qml
        qml/subview_viewers/M3MPCreator.qml
        qml/subview_viewers/MeshViewer.qml
        qml/subview_viewers/AppearanceEditor.qml
        qml/subview_viewers/TXPKCreator.qml
        qml/subview_viewers/TXPKViewer.qml
        qml/subview_viewers/About.qml
)

# Target third-party library header includes
target_include_directories(Blobset-Tools PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/audio"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/compression"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/core"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/graphics"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/managers"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/models"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/workers"
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/ffmpeg"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/directxtex"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/luajit"
)

# Target third-party library bin directories
set(BT_LIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lib")

# LuaJIT 2.1 (compiles the edited Lua scripts back into bytecode, src/core/lua_script.cpp): lib/libluajit.a and
# include/luajit, built by the LuaJIT-2.1 project with tools/luajit/CMakeLists.txt (it copies them here).
if(NOT EXISTS "${BT_LIB_DIR}/libluajit.a" OR NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/include/luajit/lua.h")
    message(FATAL_ERROR "LuaJIT is missing: build the LuaJIT-2.1 project (tools/luajit/CMakeLists.txt in its folder) "
                        "with this kit first - it puts libluajit.a into lib and its headers into include/luajit.")
endif()
target_link_directories(Blobset-Tools PRIVATE
    "${BT_LIB_DIR}"
)

target_compile_definitions(Blobset-Tools PRIVATE
    HAVE_DIRECTXMATH
    # The version shown in the app and compared by the updater: change it in project() above only.
    BT_VERSION="${PROJECT_VERSION}"
    # The File Mapping Editor's Save as Default writes the project's defaults folder (on this machine only).
    BT_SOURCE_DEFAULTS="${CMAKE_CURRENT_SOURCE_DIR}/defaults"
)

# Debug builds: the number-crunching files (texture decoding and compositing, meshes, blobset reading and
# decompression) are still optimised, so the 3D view and texture previews run at about Release speed. The rest
# stays unoptimised for stepping through. (Breakpoints in these files may skip lines or show "optimised out".)
set(BT_HOT_SOURCES
    src/managers/rl26_skin_compositor.cpp
    src/managers/mesh_texture_export.cpp
    src/core/mesh_file.cpp
    src/core/blobset_asset_reader.cpp
    src/core/gcm_texture.cpp
    src/core/x360_texture.cpp
    src/graphics/dds_processor.cpp
    src/graphics/dds_image_provider.cpp
    src/compression/compression_io.cpp
)
set_source_files_properties(${BT_HOT_SOURCES} PROPERTIES COMPILE_OPTIONS "$<$<CONFIG:Debug>:-O2>")

target_link_libraries(Blobset-Tools PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::QuickDialogs2
    Qt6::Widgets
    Qt6::Concurrent
    Qt6::Xml
    Qt6::Multimedia
    Qt6::Quick3D
    Qt6::Network
    OpenMP::OpenMP_CXX
    liblzma
    libzstd
    vgmstream
    # Codecs vgmstream (a static library) is built with: ATRAC9, FSB CELT (two versions) and MPEG.
    # Full paths: their import libraries use MSVC style names (libxxx.lib) that -l doesn't always find.
    "${BT_LIB_DIR}/libatrac9.lib"
    "${BT_LIB_DIR}/libcelt-0061.lib"
    "${BT_LIB_DIR}/libcelt-0110.lib"
    "${BT_LIB_DIR}/libmpg123-0.lib"
    vorbis
    vorbisfile
    "${BT_LIB_DIR}/libvorbisenc.lib"
    avcodec
    avformat
    avutil
    swresample
    DirectXTex
    "${BT_LIB_DIR}/libluajit.a"
)

# The Vortex game extensions (vortex/<game>): next to the exe, where --install-vortex-extensions copies them from.
add_custom_command(TARGET Blobset-Tools POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/vortex" "$<TARGET_FILE_DIR:Blobset-Tools>/vortex"
    COMMENT "Copying the Vortex extensions next to Blobset-Tools.exe"
    VERBATIM)

# The read-only files the exe reads from its own folder (the writable ones live in Documents\Blobset Tools, see
# src/core/app_paths.h): the game list, the game pictures and defaults (the data folder's starting files).
add_custom_command(TARGET Blobset-Tools POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/GameSelectionInfo.xml" "$<TARGET_FILE_DIR:Blobset-Tools>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/changelog.txt" "$<TARGET_FILE_DIR:Blobset-Tools>"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/games" "$<TARGET_FILE_DIR:Blobset-Tools>/assets/games"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/defaults" "$<TARGET_FILE_DIR:Blobset-Tools>/defaults"
    COMMENT "Copying GameSelectionInfo.xml, assets/games and defaults next to Blobset-Tools.exe"
    VERBATIM)

# Copy the third-party DLLs next to the exe after each build (the exe won't start or play audio without them).
file(GLOB BT_RUNTIME_DLLS "${BT_LIB_DIR}/*.dll")
if(BT_RUNTIME_DLLS)
    add_custom_command(TARGET Blobset-Tools POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${BT_RUNTIME_DLLS} "$<TARGET_FILE_DIR:Blobset-Tools>"
        COMMENT "Copying the third-party DLLs from lib next to Blobset-Tools.exe"
        VERBATIM)
endif()

if(WIN32)
    set_target_properties(Blobset-Tools PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

# Keep the Qt runtime next to the exe complete: once Qt's DLLs sit beside Blobset-Tools.exe, Qt only looks for QML
# modules in the local "qml" folder, so every module the QML imports (QtQuick3D for the Mesh Viewer, ...) has to be
# deployed there too. windeployqt scans our qml folder for the imports and copies what's missing after each build.
if(WIN32)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_BINS}")
    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET Blobset-Tools POST_BUILD
            COMMAND "${WINDEPLOYQT_EXECUTABLE}"
                    --qmldir "${CMAKE_CURRENT_SOURCE_DIR}/qml"
                    --no-translations
                    "$<TARGET_FILE:Blobset-Tools>"
            COMMENT "Deploying the Qt runtime and QML modules next to Blobset-Tools.exe"
            VERBATIM)
    else()
        message(WARNING "windeployqt not found: the QML modules next to Blobset-Tools.exe won't be updated.")
    endif()
endif()
