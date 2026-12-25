cmake_minimum_required(VERSION 3.20)
project(cm0102-mac VERSION 0.8.16 LANGUAGES C)

set(CMAKE_C_STANDARD 11)

find_package(SDL2 REQUIRED)

# The secure connection of online play (0.7.0 slice 5, src/recomp_rt/win/secure.c): mbedTLS 3.6, the LTS branch
# (Apache-2.0), built from its release with the settings of src/recomp_rt/win/tls_config.h. For a build with
# no download, unpack the release and pass -DFETCHCONTENT_SOURCE_DIR_MBEDTLS=<its folder>.
include(FetchContent)
set(ENABLE_PROGRAMS OFF CACHE BOOL "Build the Mbed TLS programs" FORCE)
set(ENABLE_TESTING OFF CACHE BOOL "Build the Mbed TLS tests" FORCE)
set(MBEDTLS_FATAL_WARNINGS OFF CACHE BOOL "Mbed TLS warnings stop the build" FORCE)
set(USE_SHARED_MBEDTLS_LIBRARY OFF CACHE BOOL "Build a shared Mbed TLS" FORCE)
set(MBEDTLS_USER_CONFIG_FILE "${CMAKE_SOURCE_DIR}/src/recomp_rt/win/tls_config.h" CACHE FILEPATH
    "Mbed TLS settings of Bosman Edition" FORCE)
# DOWNLOAD_EXTRACT_TIMESTAMP exists from CMake 3.24; the Linux build's container (Ubuntu 22.04) has 3.22, which
# takes the option as part of URL_HASH and stops.
set(MBEDTLS_FETCH_EXTRA "")
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.24)
    set(MBEDTLS_FETCH_EXTRA DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
endif()
FetchContent_Declare(mbedtls
    URL https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-3.6.7/mbedtls-3.6.7.tar.bz2
    URL_HASH SHA256=a7e8bcbec0e6f761b4af24f25677626b35f762f68eef79c08677a363212d11f6
    ${MBEDTLS_FETCH_EXTRA})
FetchContent_MakeAvailable(mbedtls)

# The update file signatures (game updates spec, Q658): Monocypher 4.0.3 (BSD-2-Clause or CC0), for standard Ed25519
# (src/optional/monocypher-ed25519.c), because mbedTLS 3.6 has no Ed25519. For a build with no download, unpack the
# release and pass -DFETCHCONTENT_SOURCE_DIR_MONOCYPHER=<its folder>.
FetchContent_Declare(monocypher
    URL https://github.com/LoupVaillant/Monocypher/releases/download/4.0.3/monocypher-4.0.3.tar.gz
    URL_HASH SHA256=8cc9bc341a66249016db9bd70e9142d8d0aef9945973744b1ac05dbc55d8ee66
    ${MBEDTLS_FETCH_EXTRA})
FetchContent_MakeAvailable(monocypher)
add_library(update_sig STATIC src/recomp_rt/win/update_sig.c
    "${monocypher_SOURCE_DIR}/src/monocypher.c" "${monocypher_SOURCE_DIR}/src/optional/monocypher-ed25519.c")
target_include_directories(update_sig PUBLIC src/recomp_rt/win
    "${monocypher_SOURCE_DIR}/src" "${monocypher_SOURCE_DIR}/src/optional")
# The check tool of the update files (tools/release/update_files.py check): the game's own check on the files of
# the site. A cross build cannot run it.
if(NOT CMAKE_CROSSCOMPILING)
    add_executable(update_sig_tool tools/release/update_sig_tool.c)
    target_link_libraries(update_sig_tool PRIVATE update_sig)
endif()

add_executable(cm0102
    src/main.c
    src/demo.c
    src/si/display.c
    src/si/os_compat.c
    src/si/sound.c
    src/si/input.c
    src/si/rgn_loader.c
    src/si/gui_utils.c
    src/si/gui_glyphs.c
    src/si/gui_font.c
    src/si/gui_text.c
    src/si/guio.c
    src/si/area.c
    src/si/scrman.c
    src/si/screen_stack.c
    src/si/scrman_input.c
    src/si/langlib.c
    src/si/gui_menu.c
    src/si/progress_box.c
    src/si/utils.c
    src/si/date.c
    src/si/exe_image.c
    src/si/random.c
    src/cm3/background.c
    src/cm3/menubar.c
    src/cm3/file_screens.c
    src/cm3/setup.c
    src/cm3/database.c
    src/cm3/database_links.c
    src/cm3/key_index.c
    src/cm3/key_ids_table.c
    src/cm3/key_nation.c
)

target_include_directories(cm0102 PRIVATE include ${SDL2_INCLUDE_DIRS})
target_link_libraries(cm0102 PRIVATE ${SDL2_LIBRARIES} mbedtls)

# Runs functions of the port for the differential test in tests/diff.
add_executable(port_driver
    tests/diff/port_driver.c
    tests/diff/port_scene.c
    tests/diff/port_stack.c
    tests/diff/port_helpers.c
    tests/diff/port_start.c
    tests/diff/port_leagues.c
    tests/diff/port_progress.c
    tests/diff/port_scroll.c
    tests/diff/port_select.c
    tests/diff/port_dates.c
    tests/diff/port_entry.c
    tests/diff/port_database.c
    src/si/display.c
    src/si/rgn_loader.c
    src/si/gui_utils.c
    src/si/gui_glyphs.c
    src/si/gui_font.c
    src/si/gui_text.c
    src/si/os_compat.c
    src/si/guio.c
    src/si/input.c
    src/si/area.c
    src/si/scrman.c
    src/si/screen_stack.c
    src/si/scrman_input.c
    src/si/langlib.c
    src/si/gui_menu.c
    src/si/progress_box.c
    src/si/utils.c
    src/si/date.c
    src/si/exe_image.c
    src/si/random.c
    src/cm3/background.c
    src/cm3/menubar.c
    src/cm3/file_screens.c
    src/cm3/setup.c
    src/cm3/database.c
    src/cm3/database_links.c
    src/cm3/key_index.c
    src/cm3/key_ids_table.c
    src/cm3/key_nation.c
)
target_include_directories(port_driver PRIVATE include ${SDL2_INCLUDE_DIRS})
target_link_libraries(port_driver PRIVATE ${SDL2_LIBRARIES} mbedtls)

# The recompiled original (docs/specs/2026-10-14-recompile-spec.md). tools/recomp translates the
# player's own cm0102.exe into C in the build folder; that C is a build product and stays out of git.
# By default the first cm0102.exe in a folder above the repo (a git worktree sits deeper).
set(CM0102_EXE_DEFAULT "${CMAKE_SOURCE_DIR}/../cm0102.exe")
set(dir "${CMAKE_SOURCE_DIR}")
foreach(level RANGE 6)
    get_filename_component(dir "${dir}" DIRECTORY)
    if(EXISTS "${dir}/cm0102.exe")
        set(CM0102_EXE_DEFAULT "${dir}/cm0102.exe")
        break()
    endif()
endforeach()
set(CM0102_EXE "${CM0102_EXE_DEFAULT}" CACHE FILEPATH "The player's cm0102.exe")

# The schema file of Bosman Editor (tools/schema/make_schema.c, GLOSSARY.md "Schema file"): made from the record
# tables of the hand port's database.c, with the hand port's code. The build writes build/schema.json. The shipped
# copy is packaging/schema.json, which the release puts in the game folder of each download: the test schema_file
# fails when it differs from the tables, and the target schema_update writes it. schema_version: the file keeps the
# promises of the released versions (tests/schema/released). schema_database: the data sets of the game folder read
# through the schema, against the hand port's loader (skips without them). A cross build cannot run the tool.
if(NOT CMAKE_CROSSCOMPILING)
    get_target_property(MAKE_SCHEMA_SOURCES port_driver SOURCES)
    list(FILTER MAKE_SCHEMA_SOURCES EXCLUDE REGEX "^tests/")
    add_executable(make_schema tools/schema/make_schema.c ${MAKE_SCHEMA_SOURCES})
    target_include_directories(make_schema PRIVATE include ${SDL2_INCLUDE_DIRS})
    target_link_libraries(make_schema PRIVATE ${SDL2_LIBRARIES} mbedtls)
    # needed_names (editor slice G8) reads names from the player's cm0102.exe: without it the build writes no
    # schema.json and schema_file checks all but needed_names.
    if(EXISTS "${CM0102_EXE}")
        add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/schema.json"
            COMMAND make_schema --exe "${CM0102_EXE}" --out "${CMAKE_BINARY_DIR}/schema.json"
            DEPENDS make_schema
            COMMENT "Writing schema.json"
            VERBATIM)
        add_custom_target(schema ALL DEPENDS "${CMAKE_BINARY_DIR}/schema.json")
    endif()
    add_custom_target(schema_update
        COMMAND make_schema --exe "${CM0102_EXE}" --out "${CMAKE_SOURCE_DIR}/packaging/schema.json"
        COMMENT "Writing packaging/schema.json: review the diff, it is a one-way door for released apps"
        VERBATIM)
    enable_testing()
    add_test(NAME schema_layouts COMMAND make_schema --self-test)
    if(EXISTS "${CM0102_EXE}")
        add_test(NAME schema_file COMMAND make_schema --exe "${CM0102_EXE}"
            --check "${CMAKE_SOURCE_DIR}/packaging/schema.json")
    else()
        add_test(NAME schema_file COMMAND make_schema --check "${CMAKE_SOURCE_DIR}/packaging/schema.json")
    endif()
    add_test(NAME schema_version COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/schema/version_check.py")
    # The release step that runs the editor tests on the schema file (Q652), with a made-up editor folder.
    add_test(NAME schema_editor_check COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/schema/editor_check_test.py")
endif()

if(APPLE)
    set_target_properties(cm0102 PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_BUNDLE_NAME "Championship Manager 01/02"
        MACOSX_BUNDLE_GUI_IDENTIFIER "uk.co.sigames.cm0102"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    )
endif()

# Game updates U2: the update check test in the Windows build too, for tests/update/update_check_run.py under wine.
if(WIN32)
    add_executable(update_check_test tests/update/test_update_check.c src/recomp_rt/win/update_check.c
        src/recomp_rt/win/lobby_http.c src/recomp_rt/win/secure.c src/recomp_rt/host/net_win32.c
        src/recomp_rt/host/win32.c)
    target_include_directories(update_check_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_link_libraries(update_check_test PRIVATE update_sig mbedtls ws2_32 iphlpapi crypt32)
    target_link_options(update_check_test PRIVATE -static)     # no libwinpthread-1.dll next to it, as the game
endif()

# The league rows of the format check of a format file (Bosman Editor G4): tools/seasons/make_format_table.py
# --shapes-c makes them from the rules table at build time, for the game and the tests (season_format_check.h).
file(GLOB FORMAT_SHAPES_INPUTS CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/docs/research/rules-0.6.0/*.tsv"
    "${CMAKE_SOURCE_DIR}/tools/seasons/*.py" "${CMAKE_SOURCE_DIR}/tools/seasons/*.tsv"
    "${CMAKE_SOURCE_DIR}/tools/seasons/cup_formats/*" "${CMAKE_SOURCE_DIR}/tools/recomp/*.py"
    "${CMAKE_SOURCE_DIR}/docs/research/2026-12-01-format-items.tsv"
    "${CMAKE_SOURCE_DIR}/docs/research/2026-11-13-league-meetings.tsv")
add_custom_command(
    OUTPUT "${CMAKE_BINARY_DIR}/seasons/season_format_shapes.c"
    COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_format_table.py"
        --shapes-c "${CMAKE_BINARY_DIR}/seasons/season_format_shapes.c"
    DEPENDS ${FORMAT_SHAPES_INPUTS}
    COMMENT "Making the league rows of the format check"
    VERBATIM)

# Test of the settings file reader of the recompiled game: ctest, or build and run options_test.
if(NOT WIN32)
    enable_testing()
    add_executable(options_test tests/options/test_options.c src/recomp_rt/win/options.c
        src/recomp_rt/host/posix.c)
    target_include_directories(options_test PRIVATE src/recomp_rt/win)
    add_test(NAME options COMMAND options_test)
    # The option descriptions: one source for the Options box, settings.txt and the site (options_doc.c).
    add_executable(options_doc tests/options/options_doc.c src/recomp_rt/win/options.c src/recomp_rt/win/help_font.c
        src/recomp_rt/host/posix.c)
    target_include_directories(options_doc PRIVATE src/recomp_rt/win)
    add_test(NAME options_doc COMMAND options_doc --check "${CMAKE_SOURCE_DIR}/site/index.html")
    add_executable(help_font_test tests/options/test_help_font.c src/recomp_rt/win/help_font.c)
    target_include_directories(help_font_test PRIVATE src/recomp_rt/win)
    add_test(NAME help_font COMMAND help_font_test)
    # Game updates U1: the update file signatures with a test key pair made in the test (never the real key), and
    # the writer and check tool of the update files (tools/release/update_files.py) on a test site.
    add_executable(update_sig_test tests/update/test_update_sig.c)
    target_link_libraries(update_sig_test PRIVATE update_sig)
    add_test(NAME update_sig COMMAND update_sig_test)
    add_test(NAME update_files COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/update/test_update_files.py"
        --sign-test "$<TARGET_FILE:update_sig_test>" --verify-tool "$<TARGET_FILE:update_sig_tool>")
    # update_sparkle: the same with Sparkle's own sign_update (tools/release/get_sparkle.sh); skipped without it.
    add_test(NAME update_sparkle COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/update/test_update_files.py"
        --sign-test "$<TARGET_FILE:update_sig_test>" --verify-tool "$<TARGET_FILE:update_sig_tool>" --sparkle-only)
    set_tests_properties(update_sparkle PROPERTIES SKIP_RETURN_CODE 77)
    # Game updates U2: the update check (update_check.c) on its own, then against a local test site with files signed
    # by a test key (tests/update/update_site.py): a good file, a bad signature, a changed file, no signature, the
    # wrong form, a timeout, no network and the kept copy of the day.
    find_package(Threads REQUIRED)
    add_executable(update_check_test tests/update/test_update_check.c src/recomp_rt/win/update_check.c
        src/recomp_rt/win/lobby_http.c src/recomp_rt/win/secure.c src/recomp_rt/host/net_posix.c
        src/recomp_rt/host/posix.c)
    target_include_directories(update_check_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_link_libraries(update_check_test PRIVATE update_sig mbedtls Threads::Threads)
    add_test(NAME update_check COMMAND update_check_test)
    add_test(NAME update_check_site COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/update/update_check_run.py"
        --sign-test "$<TARGET_FILE:update_sig_test>" --check-test "$<TARGET_FILE:update_check_test>")
    # Game updates U4: the parts of Update now on Windows with no Windows call (update_install.c): the download
    # address, SHA-256, the mark of a started update and the texts.
    add_executable(update_install_test tests/update/test_update_install.c src/recomp_rt/win/update_install.c
        src/recomp_rt/win/update_check.c src/recomp_rt/win/lobby_http.c src/recomp_rt/win/secure.c
        src/recomp_rt/host/net_posix.c src/recomp_rt/host/posix.c)
    target_include_directories(update_install_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_link_libraries(update_install_test PRIVATE update_sig mbedtls Threads::Threads)
    add_test(NAME update_install COMMAND update_install_test)
    # Game updates U3: Sparkle in the Mac app (tools/mac/add_sparkle.sh) and check 11 of tools/mac/check_package.py, on a
    # small app: the release keys, a test build that the release check fails, and make_release.sh refusing a test build.
    if(APPLE)
        add_test(NAME update_mac_bundle COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/update/update_mac_bundle.py")
    endif()
    # 0.8.0 slice 18: the pure logic of the screen fixes (text size, rating bands, assist and GD texts, layouts).
    add_executable(screen_text_test tests/screens/test_screen_text.c src/recomp_rt/win/screen_text.c)
    target_include_directories(screen_text_test PRIVATE src/recomp_rt/win)
    add_test(NAME screen_text COMMAND screen_text_test)
    add_executable(table_places_test tests/screens/test_table_places.c src/recomp_rt/win/table_places_zones.c)
    target_include_directories(table_places_test PRIVATE src/recomp_rt/win)
    add_test(NAME table_places COMMAND table_places_test)
    # The N key of issue 209: which button of the screen it presses (0.8.0).
    add_executable(news_key_test tests/news_key/test_news_key.c src/recomp_rt/win/news_key.c)
    target_include_directories(news_key_test PRIVATE src/recomp_rt/win)
    add_test(NAME news_key COMMAND news_key_test)
    # The Turkish suffix table, casing and byte slots.
    add_executable(turkish_text_test tests/turkish/test_turkish_text.c src/recomp_rt/win/turkish_text.c
        src/recomp_rt/win/turkish_name.c src/recomp_rt/win/turkish_screen.c)
    target_include_directories(turkish_text_test PRIVATE src/recomp_rt/win)
    add_test(NAME turkish_text COMMAND turkish_text_test)
    add_executable(turkish_report_test tests/turkish/test_turkish_report.c src/recomp_rt/win/turkish_report_text.c
        src/recomp_rt/win/seasons_zip.c src/recomp_rt/host/posix.c src/recomp_rt/win/turkish_text.c src/recomp_rt/win/turkish_name.c)
    target_include_directories(turkish_report_test PRIVATE src/recomp_rt/win)
    add_test(NAME turkish_report COMMAND turkish_report_test)
    # Every key of data/turkish/text.tsv is an English text of the game's language.ldb.
    get_filename_component(TURKISH_GAME "${CM0102_EXE}" DIRECTORY)
    if(RECOMP_PYTHON AND EXISTS "${TURKISH_GAME}/Data/language.ldb")
        add_test(NAME turkish_keys COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tests/turkish/test_keys.py"
            "${TURKISH_GAME}/Data/language.ldb")
    endif()
    # The rule options and their save part (0.8.0 slice 5).
    add_executable(rules_test tests/rules/test_rules.c src/recomp_rt/win/rules.c src/recomp_rt/win/save_part.c
        src/recomp_rt/win/options.c src/recomp_rt/host/posix.c)
    target_include_directories(rules_test PRIVATE src/recomp_rt/win)
    add_test(NAME rules COMMAND rules_test)
    # The save parts of Bosman Editor (spec slice 2): the schema mark of every save and the edited part.
    add_executable(editor_parts_test tests/schema/test_editor_parts.c src/recomp_rt/win/editor_parts.c
        src/recomp_rt/win/save_part.c src/recomp_rt/host/posix.c)
    target_include_directories(editor_parts_test PRIVATE src/recomp_rt/win)
    target_compile_definitions(editor_parts_test PRIVATE CM0102_VERSION="${PROJECT_VERSION}")
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/editor-parts-test")
    add_test(NAME editor_parts COMMAND editor_parts_test "${CMAKE_BINARY_DIR}/editor-parts-test")
    # The manager rule options (0.8.0 slice 8).
    add_executable(manager_options_test tests/rules/test_manager_options.c src/recomp_rt/win/manager_options.c
        tests/native/native_off.c)
    target_include_directories(manager_options_test PRIVATE src/recomp_rt/win src/recomp_rt include)
    add_test(NAME manager_options COMMAND manager_options_test)
    # Clean sheets and the last scout ratings: the rows and their save part (0.8.0 slice 21).
    add_executable(player_log_test tests/rules/test_player_log.c src/recomp_rt/win/player_log.c
        src/recomp_rt/win/save_part.c src/recomp_rt/host/posix.c)
    target_include_directories(player_log_test PRIVATE src/recomp_rt/win)
    add_test(NAME player_log COMMAND player_log_test "${CMAKE_BINARY_DIR}/player-log-test.sav")
    # Researched style marks and their save part (issue 289 slice 1). The real database is checked when it is there.
    add_executable(style_marks_test tests/rules/test_style_marks.c src/recomp_rt/win/style_marks.c
        src/recomp_rt/win/save_part.c src/recomp_rt/host/posix.c)
    target_include_directories(style_marks_test PRIVATE src/recomp_rt/win)
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/style-marks-test/set")
    get_filename_component(STYLE_MARKS_GAME_DIR "${CM0102_EXE}" DIRECTORY)
    add_test(NAME style_marks COMMAND style_marks_test "${CMAKE_BINARY_DIR}/style-marks-test" "${STYLE_MARKS_GAME_DIR}/Data")
    # The rule of the manager style fix (issue 289 slice 2).
    add_executable(style_fix_test tests/rules/test_style_fix.c src/recomp_rt/win/style_fix_rule.c)
    target_include_directories(style_fix_test PRIVATE src/recomp_rt/win)
    add_test(NAME style_fix COMMAND style_fix_test)
    # The sums of the transfer, contract and loan rule options (0.8.0 slices 26 and 27).
    add_executable(rule_transfers_test tests/rules/test_transfers_loans.c src/recomp_rt/win/rule_loan_text.c)
    target_include_directories(rule_transfers_test PRIVATE src/recomp_rt/win)
    add_test(NAME rule_transfers COMMAND rule_transfers_test)
    # Load every player (0.8.0 slice 9): the copy order of the trim and the spare rows.
    add_executable(load_all_test tests/rules/test_load_all.c src/recomp_rt/win/load_all.c)
    target_include_directories(load_all_test PRIVATE src/recomp_rt/win src/recomp_rt src)
    add_test(NAME load_all COMMAND load_all_test)
    # No unprotected contracts and hidden private bids (0.8.0 slice 6).
    add_executable(contracts_bids_test tests/rules/test_contracts_bids.c src/recomp_rt/win/no_unprotected.c
        src/recomp_rt/win/private_bids.c)
    target_include_directories(contracts_bids_test PRIVATE src/recomp_rt/win src/recomp_rt include)
    add_test(NAME contracts_bids COMMAND contracts_bids_test)
    # The rule options of the match engine (0.8.0 slices 11 and 29).
    add_executable(match_rules_test tests/match_rules/test_match_rules.c src/recomp_rt/win/creativity_marking.c
        src/recomp_rt/win/fitness_keepers.c)
    target_include_directories(match_rules_test PRIVATE src/recomp_rt/win src/recomp_rt include)
    add_test(NAME match_rules COMMAND match_rules_test)
    # A club in season up to its last match after its nation's end (issue 225, original-faults group close_season).
    add_executable(close_season_test tests/rules/test_close_season.c src/recomp_rt/win/close_season_rule.c)
    target_include_directories(close_season_test PRIVATE src/recomp_rt/win)
    add_test(NAME close_season COMMAND close_season_test)
    # No foreign player limits (0.8.0 slice 7): the calls it acts on.
    add_executable(foreign_limits_test tests/rules/test_foreign_limits.c)
    target_include_directories(foreign_limits_test PRIVATE src/recomp_rt/win)
    add_test(NAME foreign_limits COMMAND foreign_limits_test)
    # No work permits (0.8.0 slice 25): the calls that keep the list of permits.
    add_executable(work_permits_test tests/rules/test_work_permits.c)
    target_include_directories(work_permits_test PRIVATE src/recomp_rt/win)
    add_test(NAME work_permits COMMAND work_permits_test)
    add_executable(dbfolders_test tests/dbfolders/test_dbfolders.c src/recomp_rt/win/dbfolders.c
        src/recomp_rt/win/turkish_text.c src/recomp_rt/host/posix.c)
    target_include_directories(dbfolders_test PRIVATE src/recomp_rt/win)
    add_test(NAME dbfolders COMMAND dbfolders_test)
    add_executable(file_tools_test tests/files/test_file_tools.c src/recomp_rt/win/file_tools.c
        src/recomp_rt/win/dbfolders.c src/recomp_rt/win/turkish_text.c src/recomp_rt/host/posix.c)
    target_include_directories(file_tools_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME file_tools COMMAND file_tools_test)
    # The Windows setup and uninstaller keep the player's files under the install folder (setup_files.c).
    add_executable(setup_files_test tests/files/test_setup_files.c src/recomp_rt/win/setup_files.c
        src/recomp_rt/host/posix.c)
    target_include_directories(setup_files_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME setup_files COMMAND setup_files_test)
    # The Open folder buttons (0.6.1 item 5): host_open_folder starts the file manager with the folder.
    add_executable(host_folder_test tests/host/test_open_folder.c src/recomp_rt/host/posix.c)
    add_test(NAME host_folder COMMAND host_folder_test)
    add_executable(folder_names_test tests/host/test_folder_names.c src/recomp_rt/win/folder_names.c src/recomp_rt/host/posix.c)
    add_test(NAME folder_names COMMAND folder_names_test)
    # Season databases in the download (0.6.0 slice 14): zip reader, SHA-256, recognition, first pick.
    add_executable(seasons_db_test tests/seasons/test_seasons_db.c src/recomp_rt/win/seasons_db.c
        src/recomp_rt/win/seasons_zip.c src/recomp_rt/win/seasons_table.c src/recomp_rt/win/dbfolders.c
        src/recomp_rt/win/turkish_text.c src/recomp_rt/host/posix.c)
    target_include_directories(seasons_db_test PRIVATE src/recomp_rt/win tests/seasons)
    target_compile_definitions(seasons_db_test PRIVATE
        SIGNATURES_TSV="${CMAKE_SOURCE_DIR}/docs/research/rules-0.6.0/databases-signatures.tsv"
        MANIFEST_DIR="${CMAKE_SOURCE_DIR}/tools/clean_files")
    add_test(NAME seasons_db COMMAND seasons_db_test)
    # The heap of the recompiled game: the join of the free blocks at the end of the arena (decision O121).
    add_executable(heap_test tests/recomp/test_heap.c src/recomp_rt/heap.c)
    target_include_directories(heap_test PRIVATE src/recomp_rt)
    add_test(NAME heap COMMAND heap_test)
    # Fork branching of test runs (RECOMP_FORK, brief H3): seeds, paths, the folder copy and the new opens.
    # The shape notes of the format-row check across a save and its load (a leg that loads a checkpoint).
    add_executable(season_shape_save_test tests/seasons/test_season_shape_save.c src/recomp_rt/win/season_shape.c
        src/recomp_rt/host/posix.c)
    target_include_directories(season_shape_save_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME season_shape_save COMMAND season_shape_save_test)
    add_executable(fork_plan_test tests/fork/test_fork_plan.c src/recomp_rt/win/fork_plan.c)
    target_include_directories(fork_plan_test PRIVATE src/recomp_rt/win)
    add_test(NAME fork_plan COMMAND fork_plan_test)
    # The game's sockets (0.7.0 slice 2): WinSock behaviour on the host's sockets over 127.0.0.1.
    add_executable(net_core_test tests/net/test_net_core.c src/recomp_rt/win/net_core.c
        src/recomp_rt/host/net_posix.c)
    target_include_directories(net_core_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME net_core COMMAND net_core_test)
    # Network screens in widescreen mode (0.7.0 item 212): the inverse of the widescreen scale is exact.
    add_executable(net_scale_test tests/net/test_net_scale.c src/recomp_rt/win/display_scale.c)
    target_include_directories(net_scale_test PRIVATE src/recomp_rt/win)
    add_test(NAME net_scale COMMAND net_scale_test)
    # Online games in the game list (0.7.0 slice 4): lobby HTTP rules, JSON, game list rows, join check.
    find_package(Threads REQUIRED)
    add_executable(lobby_test tests/net/test_lobby.c src/recomp_rt/win/lobby_http.c src/recomp_rt/win/lobby.c
        src/recomp_rt/win/lobby_rows.c src/recomp_rt/win/net_core.c src/recomp_rt/win/secure.c
        src/recomp_rt/host/net_posix.c src/recomp_rt/win/turkish_text.c)
    target_include_directories(lobby_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_link_libraries(lobby_test PRIVATE Threads::Threads mbedtls)
    add_test(NAME lobby COMMAND lobby_test)
    # Joins through the relay (0.7.0 slice 5): WebSocket frames, the socket pair, a fake relay with a host and a
    # human manager over the game's sockets, and the secure connection against a local TLS server.
    add_executable(relay_test tests/net/test_relay.c src/recomp_rt/win/relay.c src/recomp_rt/win/websocket.c
        src/recomp_rt/win/secure.c src/recomp_rt/win/lobby_http.c src/recomp_rt/win/net_core.c
        src/recomp_rt/host/net_posix.c)
    target_include_directories(relay_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_link_libraries(relay_test PRIVATE Threads::Threads mbedtls)
    add_test(NAME relay COMMAND relay_test)
    add_test(NAME relay_tls COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/net/tls_check.py" $<TARGET_FILE:relay_test>)
    set_tests_properties(relay_tls PROPERTIES SKIP_RETURN_CODE 77)
    # Clear errors, connection test and ping (0.7.0 slice 7): control packets, failure reasons, texts, the test.
    add_executable(net_errors_test tests/net/test_net_errors.c src/recomp_rt/win/net_errors.c
        src/recomp_rt/win/net_test.c src/recomp_rt/win/lobby_http.c src/recomp_rt/win/lobby.c
        src/recomp_rt/win/lobby_rows.c src/recomp_rt/win/net_core.c src/recomp_rt/win/secure.c
        src/recomp_rt/host/net_posix.c src/recomp_rt/win/turkish_text.c)
    target_include_directories(net_errors_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_link_libraries(net_errors_test PRIVATE Threads::Threads mbedtls)
    add_test(NAME net_errors COMMAND net_errors_test)
    add_executable(invite_test tests/net/test_invite.c src/recomp_rt/win/invite.c src/recomp_rt/win/lobby_rows.c
        src/recomp_rt/win/lobby_http.c src/recomp_rt/win/lobby.c src/recomp_rt/win/secure.c src/recomp_rt/host/net_posix.c src/recomp_rt/win/turkish_text.c)
    target_include_directories(invite_test PRIVATE src/recomp_rt src/recomp_rt/win)
    target_link_libraries(invite_test PRIVATE Threads::Threads mbedtls)
    add_test(NAME invite COMMAND invite_test)
    add_executable(link_test tests/net/test_link.c src/recomp_rt/host/link.c src/recomp_rt/host/posix.c)
    target_include_directories(link_test PRIVATE src/recomp_rt)
    add_test(NAME link COMMAND link_test)
    add_executable(link_pass_test tests/net/test_link_pass.c src/recomp_rt/host/link_pass.c)
    target_include_directories(link_pass_test PRIVATE src/recomp_rt)
    target_link_libraries(link_pass_test PRIVATE Threads::Threads)
    add_test(NAME link_pass COMMAND link_pass_test)
    # The zone of the heap for the player search (0.6.1, playersearch.c).
    add_executable(heap_big_test tests/recomp/test_heap_big.c src/recomp_rt/heap.c)
    target_include_directories(heap_big_test PRIVATE src/recomp_rt)
    add_test(NAME heap_big COMMAND heap_big_test)

    add_executable(heap_zone_test tests/recomp/test_heap_zone.c src/recomp_rt/heap.c)
    target_include_directories(heap_zone_test PRIVATE src/recomp_rt)
    add_test(NAME heap_zone COMMAND heap_zone_test)
    # Item 153 (0.6.2): the same-save runs that hold for the base game only (smoke_run.py, BASE_GAME_RUNS).
    add_test(NAME same_save_base_game COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/smoke/base_game_runs_check.py")
    add_test(NAME same_save_rules_pair_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/smoke/rules_pair_table_check.py")
    add_test(NAME seasons_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_db_table.py" --check)
    # The real players list (0.8.0 slice 31): the committed list alone, no private data.
    add_test(NAME real_players_list COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/real_players/check_list.py")
    add_test(NAME season_credits COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/check_credits.py")
    # The site and the README announce no plans.
    add_test(NAME site_roadmap COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/site/roadmap_check.py")
    # Issue 266 (0.8.4): the season zips are a section of their own in the Windows setup. Needs makensis.
    find_program(CM0102_TEST_MAKENSIS makensis)
    if(CM0102_TEST_MAKENSIS)
        add_test(NAME installer_sections COMMAND python3 -I
            "${CMAKE_SOURCE_DIR}/tests/packaging/installer_sections_check.py" "${CM0102_TEST_MAKENSIS}")
    endif()
    # The fault page (site/status.html): a fixture register in, the expected status.json out, no private column
    # leaks, the sweep summary, and the committed page matches the register: tests/site/dashboard_test.py.
    add_test(NAME site_dashboard COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/site/dashboard_test.py")
    # Right ages and dates in every season (0.6.0 slice 11b): the C table matches the date shift tables.
    add_test(NAME season_dates_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_dates_table.py" --check)
    # Open item 233 (0.7.2): the year fix table matches docs/research/history-years/wrong-rows.tsv.
    add_test(NAME season_history_years_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_history_years_table.py" --check)
    # International competitions (0.6.0 slice 27): the C table of the editions matches the rules table, and
    # the editions and the rules of the code sites.
    add_test(NAME season_intl_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_intl.py" --check)
    add_executable(season_intl_test tests/seasons/test_season_intl.c src/recomp_rt/win/season_intl_rules.c
        src/recomp_rt/win/season_intl_table.c src/recomp_rt/win/season_nl_table.c)
    target_include_directories(season_intl_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_intl COMMAND season_intl_test)
    # 0.6.2 open item 103: the host fields that the original's fixed host rows leave unset read as no host.
    # The Asian Cup of 16 (0.6.2 item 180): the 2004 edition of a 2001 game keeps 3 stages at the new game and has 16
    # teams from its draw.
    add_executable(season_asian16_test tests/seasons/test_season_asian16.c src/recomp_rt/win/season_intl_cups.c
        src/recomp_rt/win/season_intl_rules.c src/recomp_rt/win/season_intl_table.c src/recomp_rt/win/season_nl_table.c)
    target_include_directories(season_asian16_test PRIVATE src/recomp_rt/win src/recomp_rt include)
    add_test(NAME season_asian16 COMMAND season_asian16_test)
    # GitHub issue 136: the Asian Cup entrants after the hosts are the best sides by reputation, in every game.
    add_executable(season_asian_pick_test tests/seasons/test_season_asian_pick.c src/recomp_rt/win/season_intl_cups.c
        src/recomp_rt/win/season_intl_rules.c src/recomp_rt/win/season_intl_table.c src/recomp_rt/win/season_nl_table.c)
    target_include_directories(season_asian_pick_test PRIVATE src/recomp_rt/win src/recomp_rt include)
    add_test(NAME season_asian_pick COMMAND season_asian_pick_test)
    # Season ticket money in the first season (0.8.0 slice 16, GitHub issue 131).
    add_executable(ticket_money_test tests/seasons/test_ticket_money.c src/recomp_rt/win/ticket_money.c)
    target_include_directories(ticket_money_test PRIVATE src/recomp_rt/win src/recomp_rt include)
    add_test(NAME ticket_money COMMAND ticket_money_test)
    # The action chooser of the monkey manager (speed track H5).
    add_executable(monkey_pick_test tests/seasons/test_monkey_pick.c src/recomp_rt/win/monkey_pick.c)
    target_include_directories(monkey_pick_test PRIVATE src/recomp_rt/win src/recomp_rt include)
    add_test(NAME monkey_pick COMMAND monkey_pick_test)
    # Inflation (0.8.0 slice 13, GitHub issue 65).
    add_executable(inflation_test tests/seasons/test_inflation.c src/recomp_rt/win/inflation.c
        src/recomp_rt/win/inflation_frame.c src/recomp_rt/win/inflation_table.c tests/native/native_off.c
        tests/native/market_off.c)
    target_include_directories(inflation_test PRIVATE src/recomp_rt/win src/recomp_rt include)
    if(UNIX AND NOT APPLE)
        target_link_libraries(inflation_test PRIVATE m)
    endif()
    add_test(NAME inflation COMMAND inflation_test)
    add_test(NAME inflation_sites COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/inflation_sites_check.py")
    add_test(NAME inflation_series COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/inflation_series_check.py")
    add_executable(season_intl_rows_test tests/seasons/test_season_intl_rows.c src/recomp_rt/win/season_intl_rows.c)
    target_include_directories(season_intl_rows_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_intl_rows COMMAND season_intl_rows_test)
    # World Cup qualifying places with hosts (0.6.2 slice 5, open item 59): 48 teams for every host set.
    add_executable(season_wcq26_places_test tests/seasons/test_season_wcq26_places.c
        src/recomp_rt/win/season_wcq26_places.c)
    target_include_directories(season_wcq26_places_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_wcq26_places COMMAND season_wcq26_places_test)
    # The pure decisions of the FA's verdict at the end of World Cup qualifying (issue 282).
    add_executable(fa_verdicts_test tests/seasons/test_fa_verdicts.c)
    target_include_directories(fa_verdicts_test PRIVATE src/recomp_rt/win)
    add_test(NAME fa_verdicts COMMAND fa_verdicts_test)
    add_executable(season_caf_pool_test tests/seasons/test_season_caf_pool.c
        src/recomp_rt/win/season_caf_pool_plan.c)
    target_include_directories(season_caf_pool_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_caf_pool COMMAND season_caf_pool_test)
    # Nations Leagues (0.6.0 slice 28): the C table of the editions and leagues matches the tables, and the
    # ranking, promotion and relegation and play-off path rules.
    add_test(NAME season_nl_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_nl.py" --check)
    add_test(NAME season_uefa_dates_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_uefa_dates.py"
        --check)
    add_executable(season_uefa_dates_test tests/seasons/test_season_uefa_dates.c
        src/recomp_rt/win/season_uefa_dates_table.c src/recomp_rt/win/season_uefa_ko_lookup.c)
    target_include_directories(season_uefa_dates_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_uefa_dates COMMAND season_uefa_dates_test)
    add_executable(season_nl_test tests/seasons/test_season_nl.c src/recomp_rt/win/season_nl_rules.c
        src/recomp_rt/win/season_nl_table.c)
    target_include_directories(season_nl_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_nl COMMAND season_nl_test)
    # The group news of the base fate text (0.8.9).
    add_executable(comp_fate_test tests/recomp/comp_fate_test.c src/recomp_rt/win/comp_fate.c)
    target_include_directories(comp_fate_test PRIVATE src/recomp_rt src/recomp_rt/win)
    add_test(NAME comp_fate COMMAND comp_fate_test)
    # Domestic cups (0.6.0 slice 21): the round types, the cup table, and the C table matches cup_formats/ (one file per nation).
    add_executable(season_cups_test tests/seasons/test_season_cups.c src/recomp_rt/win/season_cups.c
        src/recomp_rt/win/season_cups_table.c)
    target_include_directories(season_cups_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_cups COMMAND season_cups_test)
    # 0.7.4, L33: the real fields of the engine's cups.
    add_executable(season_cup_fields_test tests/seasons/test_season_cup_fields.c src/recomp_rt/win/season_cup_fields.c
        src/recomp_rt/win/season_cup_fields_table.c)
    target_include_directories(season_cup_fields_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_cup_fields COMMAND season_cup_fields_test)
    add_test(NAME season_cup_fields_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_cup_fields.py" --check)
    add_test(NAME season_cup_fields_names COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_cup_fields.py" --self-test)
    add_test(NAME season_cup_fields_divisions COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/cup_fields_check.py")
    add_test(NAME season_cups_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_cups_table.py" --check)
    add_test(NAME season_academy_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_academy_table.py" --check)
    # 0.7.4 slice 23: the ties of each round of an engine row are those of the season's page (tools/seasons/cup_ties.tsv).
    add_test(NAME season_cup_ties COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/cup_ties_check.py")
    add_test(NAME season_cup_ties_self COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/cup_ties_check.py" --self-test)
    # Tie rules, bench and substitutes by season (0.7.4 slice 7): the lookups and the C table matches tie_rules.tsv.
    add_executable(season_ties_test tests/seasons/test_season_ties.c src/recomp_rt/win/season_tie_rules.c
        src/recomp_rt/win/season_tie_table.c)
    target_include_directories(season_ties_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_ties COMMAND season_ties_test)
    add_test(NAME season_ties_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_tie_rules.py" --check)
    # The rules table reader (0.6.0 slice 12): make the table from the parts, then read it.
    add_executable(season_rules_test tests/seasons/test_season_rules.c src/recomp_rt/win/season_rules.c
        src/recomp_rt/host/posix.c)
    target_include_directories(season_rules_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_rules_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_rules.py"
        --out "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv")
    set_tests_properties(season_rules_table PROPERTIES FIXTURES_SETUP rules_table)
    add_test(NAME season_rules COMMAND season_rules_test "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv"
        "${CMAKE_BINARY_DIR}/seasons")
    set_tests_properties(season_rules PROPERTIES FIXTURES_REQUIRED rules_table)
    # Play-off winners that go up with no play-off of the game (0.6.2 open item 63): Série B from 2025 to 2301.
    add_executable(season_playoff_winners_test tests/seasons/test_season_playoff_winners.c
        src/recomp_rt/win/season_playoff_winners.c src/recomp_rt/win/season_rules.c
        src/recomp_rt/win/season_league_table.c src/recomp_rt/host/posix.c)
    target_include_directories(season_playoff_winners_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_playoff_winners COMMAND season_playoff_winners_test "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv")
    set_tests_properties(season_playoff_winners PROPERTIES FIXTURES_REQUIRED rules_table)
    # The play-off ladder's plan and rows (0.7.4 slice 2).
    add_executable(season_ladder_test tests/seasons/test_season_ladder.c src/recomp_rt/win/season_ladder_plan.c
        src/recomp_rt/win/season_ladder_table.c src/recomp_rt/win/season_rules.c src/recomp_rt/host/posix.c
        src/recomp_rt/win/season_tie_rules.c src/recomp_rt/win/season_tie_table.c)
    target_include_directories(season_ladder_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_ladder COMMAND season_ladder_test "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv")
    set_tests_properties(season_ladder PROPERTIES FIXTURES_REQUIRED rules_table)
    # Spain's third tier play-offs: the rows and the pure part (0.7.4, audit H).
    add_executable(season_spa_po_test tests/seasons/test_season_spa_po.c src/recomp_rt/win/season_spa_po_plan.c
        src/recomp_rt/win/season_rules.c src/recomp_rt/host/posix.c)
    target_include_directories(season_spa_po_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_spa_po COMMAND season_spa_po_test "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv")
    set_tests_properties(season_spa_po PROPERTIES FIXTURES_REQUIRED rules_table)
    # The subgroups shape's rows and match plans (0.7.4 slice 11, S14).
    add_executable(season_subgroups_test tests/seasons/test_season_subgroups.c src/recomp_rt/win/season_subgroups_plan.c
                   src/recomp_rt/win/season_spa_groups_table.c
        src/recomp_rt/win/season_rules.c src/recomp_rt/host/posix.c)
    target_include_directories(season_subgroups_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_subgroups COMMAND season_subgroups_test "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv")
    set_tests_properties(season_subgroups PROPERTIES FIXTURES_REQUIRED rules_table)
    # The league structure of the rules table: meetings, halves, zones, periods, splits (0.7.2 league sizes, slice 1).
    add_executable(season_league_test tests/seasons/test_season_league.c src/recomp_rt/win/season_league.c
        src/recomp_rt/win/season_rules.c src/recomp_rt/win/season_league_table.c src/recomp_rt/host/posix.c)
    target_include_directories(season_league_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_league COMMAND season_league_test "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv")
    set_tests_properties(season_league PROPERTIES FIXTURES_REQUIRED rules_table)
    # F389: the parts of the rules report; a chain leg writes none of earlier seasons.
    add_executable(season_report_part_test tests/seasons/test_season_report_part.c)
    target_include_directories(season_report_part_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_report_part COMMAND season_report_part_test)
    # The meetings of the J1 and K League tables (0.7.2 league sizes, slice 14).
    add_executable(season_sizes_asia_test tests/seasons/test_season_sizes_asia.c
        src/recomp_rt/win/season_sizes_asia_rows.c src/recomp_rt/win/season_league.c src/recomp_rt/win/season_rules.c
        src/recomp_rt/win/season_league_table.c src/recomp_rt/host/posix.c)
    target_include_directories(season_sizes_asia_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_sizes_asia COMMAND season_sizes_asia_test "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv")
    set_tests_properties(season_sizes_asia PROPERTIES FIXTURES_REQUIRED rules_table)
    # The places of Japan and Finland that the rules table decides (0.7.3 slice 4).
    add_executable(season_sizes_places_test tests/seasons/test_season_sizes_places.c
        src/recomp_rt/win/season_sizes_places.c src/recomp_rt/win/season_league.c src/recomp_rt/win/season_rules.c
        src/recomp_rt/win/season_league_table.c src/recomp_rt/host/posix.c)
    target_include_directories(season_sizes_places_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_sizes_places COMMAND season_sizes_places_test "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv")
    set_tests_properties(season_sizes_places PROPERTIES FIXTURES_REQUIRED rules_table)
    # Domestic cups that the rules table does not hold in some seasons (0.6.0 slice 21b).
    add_executable(season_cup_breaks_test tests/seasons/test_season_cup_breaks.c
        src/recomp_rt/win/season_cup_breaks.c src/recomp_rt/win/season_rules.c src/recomp_rt/host/posix.c)
    target_include_directories(season_cup_breaks_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_cup_breaks COMMAND season_cup_breaks_test "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv")
    set_tests_properties(season_cup_breaks PROPERTIES FIXTURES_REQUIRED rules_table)
    # The date template of a league of any size (0.7.2 league sizes, slice 2, D4 and D5).
    add_executable(season_template_test tests/seasons/test_season_template.c src/recomp_rt/win/season_template.c)
    target_include_directories(season_template_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_template COMMAND season_template_test)
    # The periods of the Eerste Divisie and the Belgian Second Division at any size (0.7.2 league sizes, slice 10, D6).
    add_executable(season_periods_test tests/seasons/test_season_periods.c src/recomp_rt/win/season_periods.c)
    target_include_directories(season_periods_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_periods COMMAND season_periods_test)
    add_executable(season_ned_playoff_test tests/seasons/test_season_ned_playoff.c src/recomp_rt/win/season_ned_playoff_plan.c)
    target_include_directories(season_ned_playoff_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_ned_playoff COMMAND season_ned_playoff_test)
    add_executable(season_best_of_three_test tests/seasons/test_season_best_of_three.c
        src/recomp_rt/win/season_best_of_three.c src/recomp_rt/win/season_ned_playoff_plan.c)
    target_include_directories(season_best_of_three_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_best_of_three COMMAND season_best_of_three_test)
    # The European play-off shape and the Eredivisie's forms (0.7.4 slice 3, item P26).
    add_executable(season_europe_po_test tests/seasons/test_season_europe_po.c src/recomp_rt/win/season_europe_po_plan.c
        src/recomp_rt/win/season_ned_europe.c)
    target_include_directories(season_europe_po_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_europe_po COMMAND season_europe_po_test)
    add_executable(season_bel_plan_test tests/seasons/test_season_bel_plan.c src/recomp_rt/win/season_bel_plan.c)
    target_include_directories(season_bel_plan_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_bel_plan COMMAND season_bel_plan_test)
    # The Belgian third tier by season (0.7.4 slice 13b).
    add_executable(season_bel_third_plan_test tests/seasons/test_season_bel_third_plan.c
        src/recomp_rt/win/season_bel_third_plan.c)
    target_include_directories(season_bel_third_plan_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_bel_third_plan COMMAND season_bel_third_plan_test)
    # The Irish calendar move of 2003 (gap row 2 of 0.7.2 league sizes).
    add_executable(season_calendar_test tests/seasons/test_season_calendar.c src/recomp_rt/win/season_calendar.c
        src/recomp_rt/win/season_template.c)
    target_include_directories(season_calendar_test PRIVATE src/recomp_rt/win)
    if(UNIX AND NOT APPLE)
        target_link_libraries(season_calendar_test PRIVATE m)
    endif()
    add_test(NAME season_calendar COMMAND season_calendar_test)
    # 0.7.4 slice 6: the calendar moves of the rules table (Russia's long season of 2011/12).
    add_executable(season_calendar_move_test tests/seasons/test_season_calendar_move.c
        src/recomp_rt/win/season_calendar_move.c src/recomp_rt/win/season_calendar.c src/recomp_rt/win/season_template.c)
    target_include_directories(season_calendar_move_test PRIVATE src/recomp_rt/win)
    if(UNIX AND NOT APPLE)
        target_link_libraries(season_calendar_move_test PRIVATE m)
    endif()
    add_test(NAME season_calendar_move COMMAND season_calendar_move_test)
    # 0.7.4 slice 22: the regions and ties of the Japanese transition season of 2026.
    add_executable(season_jap_vision_test tests/seasons/test_season_jap_vision.c
        src/recomp_rt/win/season_jap_vision_plan.c src/recomp_rt/win/season_subgroups_plan.c
        src/recomp_rt/win/season_rules.c src/recomp_rt/host/posix.c)
    target_include_directories(season_jap_vision_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_jap_vision COMMAND season_jap_vision_test)
    add_test(NAME season_rules_readers COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/rules_readers_check.py")
    # Bosman Editor G4: the format check of a format file. Every shipped rules row passes, planted rows are refused
    # with their fault codes, and the C checker and make_format_table.py agree on 50 planted bad rows.
    add_executable(season_format_check_test tests/seasons/test_season_format_check.c
        src/recomp_rt/win/season_format_check.c src/recomp_rt/win/season_format_db.c
        src/recomp_rt/win/season_rules.c src/recomp_rt/win/season_nation.c
        src/recomp_rt/win/season_nation_table.c
        "${CMAKE_BINARY_DIR}/seasons/season_format_shapes.c" src/recomp_rt/host/posix.c)
    target_include_directories(season_format_check_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_format_file_check COMMAND season_format_check_test "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv")
    set_tests_properties(season_format_file_check PROPERTIES FIXTURES_REQUIRED rules_table)
    # G6-2: with the game's data, the version 3 rows of name and record run on a database with created records.
    set(FORMAT_AGREE_DATA)
    if(CM0102_EXE)
        get_filename_component(FORMAT_AGREE_GAME_DIR "${CM0102_EXE}" DIRECTORY)
        set(FORMAT_AGREE_DATA --data "${FORMAT_AGREE_GAME_DIR}/Data" --program $<TARGET_FILE:cm0102_recomp>)
    endif()
    add_test(NAME season_format_agree COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/format_check_agree.py"
        $<TARGET_FILE:season_format_check_test> "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv"
        --out "${CMAKE_BINARY_DIR}/seasons/format-agree" ${FORMAT_AGREE_DATA})
    set_tests_properties(season_format_agree PROPERTIES FIXTURES_REQUIRED rules_table)
    add_test(NAME season_format_play_steps COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/format_play_steps_check.py")
    # 0.7.4 slice 1: the format table reads every format row and item, and the format-row check passes a row played
    # as the table gives it, fails a row edited to a wrong shape and lists an open row.
    add_test(NAME season_format_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_format_table.py" --check)
    add_test(NAME season_format_check COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/rules_report_check.py"
        --formats-self-test)
    # F135: the stall check passes a division in a season that the table does not hold, and still finds a stall.
    add_test(NAME season_league_stalls COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/league_stalls_test.py")
    # The Italian rules of the league sizes (0.7.2 gap rows 30 and 32).
    add_executable(season_ita_rules_test tests/seasons/test_season_ita_rules.c src/recomp_rt/win/season_ita_rules.c)
    target_include_directories(season_ita_rules_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_ita_rules COMMAND season_ita_rules_test)
    # The Serie C promotion play-offs (0.7.4 slice 10, items P13 to P15).
    add_executable(season_ita_c_plan_test tests/seasons/test_season_ita_c_plan.c src/recomp_rt/win/season_ita_c_plan.c)
    target_include_directories(season_ita_c_plan_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_ita_c_plan COMMAND season_ita_c_plan_test)
    # The MLS of real life: conferences, unbalanced schedule, play-off (0.7.2 gap row 7).
    add_executable(season_mls_plan_test tests/seasons/test_season_mls_plan.c src/recomp_rt/win/season_mls_plan.c)
    target_include_directories(season_mls_plan_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_mls_plan COMMAND season_mls_plan_test)
    # The Swedish third tier in two groups (issue 106).
    add_executable(season_swe_groups_test tests/seasons/test_season_swe_groups.c src/recomp_rt/win/season_swe_groups_plan.c)
    target_include_directories(season_swe_groups_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_swe_groups COMMAND season_swe_groups_test ${CMAKE_SOURCE_DIR}/tools/seasons/play_off_forms.tsv
             ${CMAKE_SOURCE_DIR}/docs/research/rules-0.6.0/swe.tsv)
    # The Finnish leagues: the second tier in one table and the European play-off (0.7.4 slice 16).
    add_executable(season_fin_first_test tests/seasons/test_season_fin_first.c src/recomp_rt/win/season_fin_first_plan.c
        src/recomp_rt/win/season_europe_po_plan.c)
    target_include_directories(season_fin_first_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_fin_first COMMAND season_fin_first_test)
    add_executable(season_closed_test tests/seasons/test_season_closed.c src/recomp_rt/win/season_closed.c
                   src/recomp_rt/win/season_mls_plan.c)
    target_include_directories(season_closed_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_closed COMMAND season_closed_test)
    # The size step at a season change (0.7.2 league sizes, slice 3, D13).
    add_executable(season_size_step_test tests/seasons/test_season_size_step.c src/recomp_rt/win/season_size_step.c)
    target_include_directories(season_size_step_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_size_step COMMAND season_size_step_test)
    add_executable(season_cro_gre_places_test tests/seasons/test_season_cro_gre_places.c
                   src/recomp_rt/win/season_cro_gre_places.c)
    target_include_directories(season_cro_gre_places_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_cro_gre_places COMMAND season_cro_gre_places_test)
    # The Superliga's play-offs after its split and Norway's play-off by season (0.7.4 slice 15).
    add_executable(season_den_plan_test tests/seasons/test_season_den_plan.c src/recomp_rt/win/season_den_plan.c
                   src/recomp_rt/win/season_nor_plan.c)
    target_include_directories(season_den_plan_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_den_plan COMMAND season_den_plan_test)
    # The Danish 2nd Divisions: the groups, the second stage and the ties of each season (0.7.4 slice 15b).
    add_executable(season_den_second_plan_test tests/seasons/test_season_den_second_plan.c
                   src/recomp_rt/win/season_den_second_plan.c src/recomp_rt/win/season_den_groups_table.c)
    target_include_directories(season_den_second_plan_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_den_second_plan COMMAND season_den_second_plan_test)
    add_test(NAME season_den_groups_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_den_groups.py" --check)
    # The play-off group and the stage final (0.7.4 slice 4).
    add_executable(season_po_plan_test tests/seasons/test_season_po_plan.c src/recomp_rt/win/season_po_plan.c)
    target_include_directories(season_po_plan_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_po_plan COMMAND season_po_plan_test)
    # The Greek and Croatian play-offs (0.7.4 slice 14).
    add_executable(season_gre_cro_po_test tests/seasons/test_season_gre_cro_po.c src/recomp_rt/win/season_gre_po_plan.c
                   src/recomp_rt/win/season_cro_po_plan.c src/recomp_rt/win/season_po_plan.c)
    target_include_directories(season_gre_cro_po_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_gre_cro_po COMMAND season_gre_cro_po_test ${CMAKE_SOURCE_DIR}/docs/research/rules-0.6.0
             ${CMAKE_SOURCE_DIR}/tools/seasons/play_off_forms.tsv)
    # The forms of the Brazilian Serie C (0.7.4 slice 21b).
    add_executable(season_bra_third_test tests/seasons/test_season_bra_third.c src/recomp_rt/win/season_bra_third_plan.c)
    target_include_directories(season_bra_third_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_bra_third COMMAND season_bra_third_test "${CMAKE_SOURCE_DIR}/tools/seasons/play_off_forms.tsv")
    # Portugal's third tier after its series (0.7.4 slice 12).
    add_test(NAME season_por_series_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_por_series.py" --check)
    add_executable(season_por_third_plan_test tests/seasons/test_season_por_third_plan.c
                   src/recomp_rt/win/season_por_third_plan.c src/recomp_rt/win/season_po_plan.c
                   src/recomp_rt/win/season_template.c)
    target_include_directories(season_por_third_plan_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_por_third_plan COMMAND season_por_third_plan_test
             ${CMAKE_SOURCE_DIR}/docs/research/rules-0.6.0/por.tsv)
    # The Turkish third tier by season (0.7.4 slice 17b, S11).
    add_executable(season_tur_b_plan_test tests/seasons/test_season_tur_b_plan.c src/recomp_rt/win/season_tur_b_plan.c
                   src/recomp_rt/win/season_tur_b_table.c)
    target_include_directories(season_tur_b_plan_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_tur_b_plan COMMAND season_tur_b_plan_test ${CMAKE_SOURCE_DIR}/tools/seasons/play_off_forms.tsv
             ${CMAKE_SOURCE_DIR}/docs/research/rules-0.6.0/tur.tsv)
    # Finals series and title play-offs of Korea, Japan and Australia (0.7.4 slice 19).
    add_executable(season_finals_plan_test tests/seasons/test_season_finals_plan.c src/recomp_rt/win/season_finals_plan.c)
    target_include_directories(season_finals_plan_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_finals_plan COMMAND season_finals_plan_test)
    # The play-offs of Wales and the two Irelands (0.7.4 slice 18).
    add_executable(season_uk_po_plan_test tests/seasons/test_season_uk_po_plan.c src/recomp_rt/win/season_uk_po_plan.c
        src/recomp_rt/win/season_finals_plan.c)
    target_include_directories(season_uk_po_plan_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_uk_po_plan COMMAND season_uk_po_plan_test ${CMAKE_SOURCE_DIR}/tools/seasons/play_off_forms.tsv)
    # The proportional split of the K League (0.7.4 slice 19b, X20).
    add_executable(season_split_share_test tests/seasons/test_season_split_share.c src/recomp_rt/win/season_split_share.c)
    target_include_directories(season_split_share_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_split_share COMMAND season_split_share_test)
    add_test(NAME season_por_third_run_self COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/por_third_run.py"
             --self-test)
    # The cups of eastern Europe and Asia follow the divisions (0.7.2 league sizes, slice 6).
    add_executable(season_cup_sizes_east_test tests/seasons/test_season_cup_sizes_east.c)
    target_include_directories(season_cup_sizes_east_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_cup_sizes_east COMMAND season_cup_sizes_east_test)
    add_test(NAME cup_sizes_run_self COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/cup_sizes_run.py" --self-test)
    # Russia and Turkey at their real counts (0.7.2 league sizes, slice 12): the RusFirst take loop.
    add_executable(season_sizes_rus_test tests/seasons/test_season_sizes_rus.c)
    target_include_directories(season_sizes_rus_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_sizes_rus COMMAND season_sizes_rus_test)
    # Gap rows 19 and 20 of slice 6: no rules row or season database reaches the Croatian, Korean or Greek fallback.
    add_test(NAME cup_east_reach COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/cup_east_reach_check.py")
    set_tests_properties(cup_east_reach PROPERTIES SKIP_RETURN_CODE 77)
    # Level clubs under head-to-head (0.6.2 open item 167): the order of two finished level clubs stays open while a
    # club with matches left can still end on their points.
    add_executable(season_level_ties_test tests/seasons/test_season_level_ties.c src/recomp_rt/win/season_level_ties.c)
    target_include_directories(season_level_ties_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_level_ties COMMAND season_level_ties_test)
    # The cups of Britain and Ireland follow the divisions (0.7.2 league sizes, slice 4, D14): the Irish Cup, the
    # Welsh League Cup and the FA Cup take every club of a larger division, and the counts of the League Cup and the
    # Scottish cups.
    add_executable(season_cup_sizes_uk_test tests/seasons/test_season_cup_sizes_uk.c
        src/recomp_rt/win/season_cup_sizes_uk.c)
    target_include_directories(season_cup_sizes_uk_test PRIVATE src/recomp_rt/win src/recomp_rt include)
    add_test(NAME season_cup_sizes_uk COMMAND season_cup_sizes_uk_test)
    # The rest of the domestic cups (0.6.0 slice 21c): four-club super cups, group stages and new cups.
    add_executable(season_cups_more_test tests/seasons/test_season_cups_more.c
        src/recomp_rt/win/season_cups_more.c src/recomp_rt/win/season_academy_table.c src/recomp_rt/win/season_rules.c src/recomp_rt/host/posix.c
        src/recomp_rt/win/season_cups.c src/recomp_rt/win/season_cups_table.c
        src/recomp_rt/win/season_cup_forms.c src/recomp_rt/win/season_cup_forms_rows.c
        src/recomp_rt/win/season_cup_forms_clubs.c)
    target_include_directories(season_cups_more_test PRIVATE src/recomp_rt/win)
    # The new league and regional cups (0.7.4 slice 26): every form parses and its matches can be planned.
    add_executable(season_cup_forms_test tests/seasons/test_season_cup_forms.c
        src/recomp_rt/win/season_cup_forms.c src/recomp_rt/win/season_cup_forms_rows.c
        src/recomp_rt/win/season_cup_forms_clubs.c)
    target_include_directories(season_cup_forms_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_cup_forms COMMAND season_cup_forms_test)
    add_test(NAME season_cup_forms_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_new_cup_forms.py" --check)
    add_test(NAME season_cups_more COMMAND season_cups_more_test "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv"
        "${CMAKE_SOURCE_DIR}/docs/research/rules-0.6.0/eng-academy.tsv")
    set_tests_properties(season_cups_more PROPERTIES FIXTURES_REQUIRED rules_table)
    # Titles taken away after the season (0.6.2 item 108): the holder of a start season before the ruling.
    add_executable(season_titles_test tests/seasons/test_season_titles.c src/recomp_rt/win/season_titles.c)
    target_include_directories(season_titles_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_titles COMMAND season_titles_test)
    # The new competitions module (slice 21c review): the defs that may need a new record fit MAX_NEW.
    add_test(NAME season_comps_new_records COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/comps_new_records_check.py"
        "${CMAKE_SOURCE_DIR}/src/recomp_rt/win")
    # The names table and the club moves table (0.6.0 slice 15): the tools read every part and stop on a bad row.
    add_test(NAME season_names_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_names.py" --check)
    # 0.6.1 item 2: the abbreviation column of the names table (Select Team shows it).
    add_test(NAME season_names_abbr COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/names_abbr_check.py")
    # 0.6.2 open item 71: after the table each file keeps the names of its last season with a name, to 2301.
    add_executable(season_names_test tests/seasons/test_season_names.c src/recomp_rt/win/season_names.c
        src/recomp_rt/host/posix.c)
    target_include_directories(season_names_test PRIVATE src/recomp_rt/win src/recomp_rt include)
    add_test(NAME season_names COMMAND season_names_test "${CMAKE_BINARY_DIR}/seasons/names.tsv" "${CMAKE_BINARY_DIR}/seasons")
    # Future testing step 2: the history checker finds each planted fault of a small fixture save that it writes.
    # The steps of the match check (round AA, item 155): MATCH_EVENT only for a build with match_numbers.
    add_test(NAME smoke_match_steps COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/smoke/match_steps_test.py")
    add_test(NAME season_future_history_check COMMAND python3 -I
        "${CMAKE_SOURCE_DIR}/tests/seasons/future/history_check_test.py")
    add_test(NAME season_clubs_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_clubs.py" --check)
    # 0.8.0 H6a: the top-division lists of the clubs table against tests/reference, and a list for each start that
    # the season database gets wrong.
    add_test(NAME reference_start_lists COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/reference/start_lists_check.py")
    # The club ids of the clubs files (O151): each row names a club record of its season's database. The check reads
    # the databases of test-fixtures and skips (code 77) where they are missing.
    add_test(NAME season_club_ids COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/club_ids_check.py")
    set_tests_properties(season_club_ids PROPERTIES SKIP_RETURN_CODE 77)
    # 0.7.4 slice j1: the Brazilian lists of each start and the clubs that its database lacks (skips as above).
    add_test(NAME season_bra_lists COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/bra_lists_check.py")
    set_tests_properties(season_bra_lists PROPERTIES SKIP_RETURN_CODE 77)
    add_test(NAME season_club_records_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_club_records.py" --check)
    # The UEFA formats by season (0.6.0 slice 22): the committed table matches the uefa rows of continental.tsv, and its lookups.
    add_test(NAME season_uefa_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_uefa_table.py" --check)
    add_executable(season_uefa_test tests/seasons/test_season_uefa.c src/recomp_rt/win/season_uefa_table.c
        src/recomp_rt/win/season_uefa_lookup.c)
    target_include_directories(season_uefa_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_uefa COMMAND season_uefa_test)
    # Row A18: the UEFA group and league phase days of every running season against the FIFA days.
    add_executable(season_uefa_days_test tests/seasons/test_season_uefa_days.c src/recomp_rt/win/season_uefa_days.c
        src/recomp_rt/win/season_fifa_days_table.c src/recomp_rt/win/season_uefa_table.c
        src/recomp_rt/win/season_uefa_lookup.c src/recomp_rt/win/season_uefa_dates_table.c
        src/recomp_rt/win/season_uefa_ko_lookup.c)
    target_include_directories(season_uefa_days_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_uefa_days COMMAND season_uefa_days_test)
    # The FIFA days after the table (0.6.2 slice 14, fault 16): the same days as the year by year steps, to 2300.
    add_executable(season_fifa_days_test tests/seasons/test_season_fifa_days.c src/recomp_rt/win/season_uefa_days.c
        src/recomp_rt/win/season_fifa_days_table.c)
    target_include_directories(season_fifa_days_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_fifa_days COMMAND season_fifa_days_test)
    # The day rule of the test switch RECOMP_TEST_MARKET_WEEKLY (open item 193).
    # Track H4: the daily invariant checks (RECOMP_CHECKS), each on a good and a bad memory image.
    add_executable(checks_test tests/seasons/test_checks.c src/recomp_rt/win/checks_core.c)
    target_include_directories(checks_test PRIVATE src/recomp_rt/win)
    add_test(NAME checks COMMAND checks_test)
    # Fault F325: the viewed slot of VIRTUAL_STAFF keeps its AI club when another club signs a player.
    add_executable(virtual_slot_test tests/seasons/test_virtual_slot.c src/recomp_rt/win/virtual_slot_core.c)
    target_include_directories(virtual_slot_test PRIVATE src/recomp_rt/win)
    add_test(NAME virtual_slot COMMAND virtual_slot_test)
    add_executable(market_weekly_test tests/seasons/test_market_weekly.c src/recomp_rt/win/market_weekly_day.c)
    target_include_directories(market_weekly_test PRIVATE src/recomp_rt/win)
    add_test(NAME market_weekly COMMAND market_weekly_test)
    # Open item 163: the South American qualifying rounds on the FIFA windows of each cycle, 2006 to 2302.
    add_executable(season_conmebol_days_test tests/seasons/test_season_conmebol_days.c
        src/recomp_rt/win/season_conmebol_days.c src/recomp_rt/win/season_uefa_days.c
        src/recomp_rt/win/season_fifa_days_table.c)
    target_include_directories(season_conmebol_days_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_conmebol_days COMMAND season_conmebol_days_test)
    # Item 196: the AFC World Cup qualifying first round (who plays and the days), pools of 38 to 50, 2006 to 2302.
    add_executable(season_afc_first_test tests/seasons/test_season_afc_first.c
        src/recomp_rt/win/season_afc_first_plan.c src/recomp_rt/win/season_uefa_days.c
        src/recomp_rt/win/season_fifa_days_table.c)
    target_include_directories(season_afc_first_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_afc_first COMMAND season_afc_first_test)
    # Items 203 and 204: a qualifying stage's days planned in round order on the FIFA days.
    add_executable(season_stage_plan_test tests/seasons/test_season_stage_plan.c
        src/recomp_rt/win/season_stage_plan.c src/recomp_rt/win/season_uefa_days.c
        src/recomp_rt/win/season_fifa_days_table.c src/recomp_rt/win/season_conmebol_days.c)
    target_include_directories(season_stage_plan_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_stage_plan COMMAND season_stage_plan_test)
    # Item 207: both legs of a qualifying tie on the FIFA days of one window, in order.
    add_executable(season_tie_legs_test tests/seasons/test_season_tie_legs.c
        src/recomp_rt/win/season_tie_legs.c src/recomp_rt/win/season_uefa_days.c
        src/recomp_rt/win/season_fifa_days_table.c)
    target_include_directories(season_tie_legs_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_tie_legs COMMAND season_tie_legs_test)
    add_executable(season_concacaf26_days_test tests/seasons/test_season_concacaf26_days.c
        src/recomp_rt/win/season_concacaf26_days.c src/recomp_rt/win/season_uefa_days.c
        src/recomp_rt/win/season_fifa_days_table.c)
    target_include_directories(season_concacaf26_days_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_concacaf26_days COMMAND season_concacaf26_days_test)
    add_executable(youth_pool_test tests/seasons/test_youth_pool.c src/recomp_rt/win/youth_pool_rule.c)
    target_include_directories(youth_pool_test PRIVATE src/recomp_rt/win)
    add_test(NAME youth_pool COMMAND youth_pool_test)
    add_executable(shortlist_marks_test tests/seasons/test_shortlist_marks.c src/recomp_rt/win/shortlist_marks.c)
    target_include_directories(shortlist_marks_test PRIVATE src/recomp_rt/win)
    add_test(NAME shortlist_marks COMMAND shortlist_marks_test)
    # 0.8.9: a computer club takes a sweeper tactic only with a natural sweeper.
    add_executable(sweeper_choice_test tests/options/test_sweeper_choice.c src/recomp_rt/win/sweeper_choice_rule.c)
    target_include_directories(sweeper_choice_test PRIVATE src/recomp_rt/win)
    add_test(NAME sweeper_choice COMMAND sweeper_choice_test)
    # 0.8.0 slices 10 and 28: the rule options for new players.
    # The squad registration rules (0.8.12, issue 312).
    add_executable(season_squad_rules_test tests/seasons/test_season_squad_rules.c
        src/recomp_rt/win/season_squad_rules.c)
    target_include_directories(season_squad_rules_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_squad_rules COMMAND season_squad_rules_test)
    add_executable(regen_rules_test tests/seasons/test_regen_rules.c src/recomp_rt/win/regen_rules_rule.c)
    target_include_directories(regen_rules_test PRIVATE src/recomp_rt/win)
    add_test(NAME regen_rules COMMAND regen_rules_test)
    add_executable(scout_role_test tests/rules/test_scout_role.c src/recomp_rt/win/scout_role_rule.c)
    target_include_directories(scout_role_test PRIVATE src/recomp_rt/win)
    add_test(NAME scout_role COMMAND scout_role_test)
    # 0.7.4 slice 32 (issue 202): each nation takes the longest run of its rows in the name index.
    add_executable(name_index_test tests/seasons/test_name_index.c src/recomp_rt/win/name_index_rule.c)
    target_include_directories(name_index_test PRIVATE src/recomp_rt/win)
    add_test(NAME name_index COMMAND name_index_test)
    # The .lng refit when the counts stay the same and the rows move (a delete and a create in one database).
    add_executable(lng_rows_test tests/seasons/test_lng_rows.c src/recomp_rt/win/season_lng_rows.c)
    target_include_directories(lng_rows_test PRIVATE src/recomp_rt/win)
    add_test(NAME lng_rows COMMAND lng_rows_test)
    # 0.8.0 slice 32: the reserved name rows of real new players.
    add_executable(name_rows_test tests/seasons/test_name_rows.c src/recomp_rt/win/name_rows_rule.c
        src/recomp_rt/win/name_index_rule.c)
    target_include_directories(name_rows_test PRIVATE src/recomp_rt/win)
    add_test(NAME name_rows COMMAND name_rows_test)
    # 0.8.0 slice 33: real new players (the list as it ships, who is due, the clubs, the bytes, the save part).
    add_executable(real_players_test tests/seasons/test_real_players.c src/recomp_rt/win/real_players_rule.c
        src/recomp_rt/win/save_part.c src/recomp_rt/host/posix.c)
    target_include_directories(real_players_test PRIVATE src/recomp_rt/win)
    add_test(NAME real_players_entry COMMAND real_players_test "${CMAKE_SOURCE_DIR}/docs/research/real-players-0.8.0")
    # Item 198: the OFC World Cup qualifying preliminary round (who plays and the days), 2005 to 2302.
    add_executable(season_ofc_first_test tests/seasons/test_season_ofc_first.c
        src/recomp_rt/win/season_ofc_first_plan.c src/recomp_rt/win/season_uefa_days.c
        src/recomp_rt/win/season_fifa_days_table.c)
    target_include_directories(season_ofc_first_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_ofc_first COMMAND season_ofc_first_test)
    # The UEFA league phase draw (0.6.0 slice 25): pots, opponents, nation rules and match days.
    add_executable(season_uefa_league_test tests/seasons/test_season_uefa_league.c
        src/recomp_rt/win/season_uefa_league_draw.c)
    target_include_directories(season_uefa_league_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_uefa_league COMMAND season_uefa_league_test)
    # Country protection in the UEFA qualifying and play-off rounds (0.7.4 slice 33, issue 68).
    add_executable(season_uefa_protect_test tests/seasons/test_season_uefa_protect.c
        src/recomp_rt/win/season_uefa_protect.c)
    target_include_directories(season_uefa_protect_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_uefa_protect COMMAND season_uefa_protect_test)
    # The real round names (Q370): the committed table matches round-names.tsv, and its lookup.
    add_test(NAME season_round_names_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_round_names.py" --check)
    add_executable(season_round_names_test tests/seasons/test_season_round_names.c
        src/recomp_rt/win/season_round_names.c src/recomp_rt/win/season_round_names_table.c)
    target_include_directories(season_round_names_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_round_names COMMAND season_round_names_test)
    # The state of a Brazilian club (0.6.0 slice 20e, Q600): the committed table matches bra-city-states.tsv, and its
    # lookup.
    add_test(NAME season_bra_form_rows COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/check_bra_states.py")
    add_test(NAME season_bra_form_rows_self COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/check_bra_states.py" --self-test)
    add_test(NAME season_bra_form_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_bra_formats.py" --check)
    add_executable(season_bra_form_test tests/seasons/test_season_bra_form.c src/recomp_rt/win/season_bra_form.c)
    target_include_directories(season_bra_form_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_bra_form COMMAND season_bra_form_test)
    add_executable(season_bra_form_table_test tests/seasons/test_season_bra_table.c
        src/recomp_rt/win/season_bra_form.c src/recomp_rt/win/season_bra_form_table.c
        src/recomp_rt/win/season_cup_forms.c src/recomp_rt/win/season_cup_forms_rows.c
        src/recomp_rt/win/season_cup_forms_clubs.c)
    target_include_directories(season_bra_form_table_test PRIVATE src/recomp_rt/win)
    add_executable(season_bra_pick_test tests/seasons/test_season_bra_pick.c src/recomp_rt/win/season_bra_pick.c)
    target_include_directories(season_bra_pick_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_bra_pick COMMAND season_bra_pick_test)
    add_test(NAME season_bra_form_table_play COMMAND season_bra_form_table_test)
    add_test(NAME season_bra_states_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_bra_states.py" --check)
    add_executable(season_bra_states_test tests/seasons/test_season_bra_states.c
        src/recomp_rt/win/season_bra_names.c src/recomp_rt/win/season_bra_states_table.c)
    target_include_directories(season_bra_states_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_bra_states COMMAND season_bra_states_test)
    # The year rules of the date shifts (state audit H6b): history years up to 1900 move, the year of birth +0x18 moves.
    add_executable(season_date_rules_test tests/seasons/test_season_date_rules.c src/recomp_rt/win/season_date_rules.c)
    target_include_directories(season_date_rules_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_date_rules COMMAND season_date_rules_test)
    add_executable(season_history_start_test tests/seasons/test_season_history_start.c
        src/recomp_rt/win/season_history_start.c)
    target_include_directories(season_history_start_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_history_start COMMAND season_history_start_test)
    # The zone fill table of the Argentine clubs (O259 net B2, O375): the committed table matches zones.tsv, its lookup,
    # and every club of the second division has a zone record or a row in each start (skips without the databases).
    add_test(NAME season_arg_zones_table COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_arg_zones.py" --check)
    add_executable(season_arg_zones_test tests/seasons/test_season_arg_zones.c
        src/recomp_rt/win/season_arg_zones.c src/recomp_rt/win/season_arg_zones_table.c)
    target_include_directories(season_arg_zones_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_arg_zones COMMAND season_arg_zones_test)
    add_test(NAME season_arg_zones_check COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/arg_zones_check.py")
    set_tests_properties(season_arg_zones_check PROPERTIES SKIP_RETURN_CODE 77)
    # The substitute rule lookup (0.6.0 slice 17).
    add_executable(season_subs_test tests/seasons/test_season_subs.c src/recomp_rt/win/season_subs_rule.c
        src/recomp_rt/win/season_rules.c src/recomp_rt/host/posix.c
        src/recomp_rt/win/season_tie_rules.c src/recomp_rt/win/season_tie_table.c)
    target_include_directories(season_subs_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_subs COMMAND season_subs_test "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv")
    set_tests_properties(season_subs PROPERTIES FIXTURES_REQUIRED rules_table)
    # The chains of the Asian and South American club cups (0.7.4 slice 27).
    add_executable(season_club_chain_test tests/seasons/test_season_club_chain.c
        src/recomp_rt/win/season_afc_clubs.c src/recomp_rt/win/season_club_chain.c src/recomp_rt/win/season_club_chain_rows.c
        src/recomp_rt/win/season_uefa_days.c src/recomp_rt/win/season_fifa_days_table.c)
    target_include_directories(season_club_chain_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_club_chain COMMAND season_club_chain_test)
    # The halves of the Champions League group draw (fault F525): the guard changes only a draw that the original fails.
    add_executable(cl_draw_halves_test tests/seasons/test_cl_draw_halves.c)
    target_include_directories(cl_draw_halves_test PRIVATE src/recomp_rt/win)
    add_test(NAME cl_draw_halves COMMAND cl_draw_halves_test)
    add_test(NAME conmebol_places_check COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/conmebol_places_check.py" --self-test)
    # The qualifying of the Gold Cup and the OFC Nations Cup (0.7.4 slice 28c).
    add_executable(season_nat_qual_test tests/seasons/test_season_nat_qual.c src/recomp_rt/win/season_nat_qual_rules.c
        src/recomp_rt/win/season_club_chain.c src/recomp_rt/win/season_club_chain_rows.c
        src/recomp_rt/win/season_uefa_days.c src/recomp_rt/win/season_fifa_days_table.c)
    target_include_directories(season_nat_qual_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_nat_qual COMMAND season_nat_qual_test)
    # The club cup editions after the rules table (0.6.2 slice 9a): every year to 2301, the Club World Cup every 4.
    add_executable(season_club_editions_test tests/seasons/test_season_club_editions.c
        src/recomp_rt/win/season_club_editions.c src/recomp_rt/win/season_rules.c src/recomp_rt/host/posix.c
        src/recomp_rt/win/season_uefa_days.c src/recomp_rt/win/season_fifa_days_table.c)
    target_include_directories(season_club_editions_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_club_editions COMMAND season_club_editions_test "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv")
    set_tests_properties(season_club_editions PROPERTIES FIXTURES_REQUIRED rules_table)
    # The whole season part of a save (0.6.1 items 4 and 10): its write keeps inside its size.
    add_executable(season_part_test tests/seasons/test_season_part.c
        src/recomp_rt/win/season_change.c src/recomp_rt/win/season_friendly_dates.c src/recomp_rt/win/season_years.c
        src/recomp_rt/win/season_stage_plan.c src/recomp_rt/win/season_tie_legs.c
        src/recomp_rt/win/caps_wide.c src/recomp_rt/win/season_intl_marks.c
        src/recomp_rt/win/season_nl_rules.c src/recomp_rt/win/season_nl_table.c)
    target_include_directories(season_part_test PRIVATE src/recomp_rt/win src/recomp_rt)
    add_test(NAME season_part COMMAND season_part_test)
    # The English names in a game with the names in another language (0.8.5, issues 243 and 244).
    add_executable(season_english_test tests/seasons/test_season_english.c src/recomp_rt/win/season_english.c
        src/recomp_rt/host/posix.c)
    target_include_directories(season_english_test PRIVATE src/recomp_rt/win src/recomp_rt)
    add_test(NAME season_english COMMAND season_english_test)
    # The key competition check of a load (0.6.1 item 10): the names of the player's cm0102.exe and its Data.
    add_executable(season_load_check_test tests/seasons/test_season_load_check.c
        src/recomp_rt/win/season_load_check.c src/cm3/key_comp_names.c src/cm3/key_ids_table.c)
    target_include_directories(season_load_check_test PRIVATE src/recomp_rt/win include)
    get_filename_component(CM0102_GAME_DIR "${CM0102_EXE}" DIRECTORY)
    add_test(NAME season_load_check COMMAND season_load_check_test "${CM0102_EXE}" "${CM0102_GAME_DIR}/Data")
    # The nation rules (0.6.0 slice 17): windows, foreign player limits and the work permit rule. The encoder reads
    # the research parts; its outputs are committed and checked here; the lookup runs on the C table.
    add_executable(season_nation_test tests/seasons/test_season_nation.c src/recomp_rt/win/season_nation.c
        src/recomp_rt/win/season_nation_table.c src/recomp_rt/win/season_rules.c src/recomp_rt/host/posix.c)
    target_include_directories(season_nation_test PRIVATE src/recomp_rt/win)
    add_test(NAME season_nation COMMAND season_nation_test "${CMAKE_BINARY_DIR}/seasons/rules-test.tsv")
    set_tests_properties(season_nation PROPERTIES FIXTURES_REQUIRED rules_table)
    # The row A18 list of the season part (0.6.1 item 4): its write keeps inside its size.
    add_executable(season_friendly_part_test tests/seasons/test_season_friendly_part.c
        src/recomp_rt/win/season_friendly_dates.c src/recomp_rt/win/season_stage_plan.c
        src/recomp_rt/win/season_tie_legs.c
        src/recomp_rt/win/season_nl_rules.c src/recomp_rt/win/season_nl_table.c)
    target_include_directories(season_friendly_part_test PRIVATE src/recomp_rt/win src/recomp_rt)
    add_test(NAME season_friendly_part COMMAND season_friendly_part_test)
    # The days a qualifier may take (0.6.2 item 168): only a national side of its nation takes the day.
    add_executable(season_side_busy_test tests/seasons/test_season_side_busy.c
        src/recomp_rt/win/season_friendly_dates.c src/recomp_rt/win/season_stage_plan.c
        src/recomp_rt/win/season_tie_legs.c
        src/recomp_rt/win/season_nl_rules.c src/recomp_rt/win/season_nl_table.c)
    target_include_directories(season_side_busy_test PRIVATE src/recomp_rt/win src/recomp_rt)
    add_test(NAME season_side_busy COMMAND season_side_busy_test)
    # The snap of a qualifier to a FIFA day (open item 79): no two matches of a side on one day.
    add_executable(season_fifa_snap_test tests/seasons/test_season_fifa_snap.c src/recomp_rt/win/season_friendly_dates.c
        src/recomp_rt/win/season_stage_plan.c src/recomp_rt/win/season_tie_legs.c
        src/recomp_rt/win/season_nl_rules.c src/recomp_rt/win/season_nl_table.c)
    target_include_directories(season_fifa_snap_test PRIVATE src/recomp_rt/win src/recomp_rt)
    add_test(NAME season_fifa_snap COMMAND season_fifa_snap_test)
    add_test(NAME season_encode_rules COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/test_encode_rules.py")
    # The league rules (0.6.0 slice 19): play-off places, splits and calendars. The outputs are committed.
    add_test(NAME season_encode_leagues COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/test_encode_leagues.py")
    # Games to 2300 (future testing, step 1): every season function that reads no game memory, from 2001 to 2300, with
    # the days round 28 February 2100, 2200 and 2300. Known faults: tests/seasons/future/known_faults.tsv.
    add_executable(future_2300_test tests/seasons/future/test_future_2300.c
        src/recomp_rt/win/season_intl_rules.c src/recomp_rt/win/season_intl_table.c
        src/recomp_rt/win/season_nl_rules.c src/recomp_rt/win/season_nl_table.c
        src/recomp_rt/win/season_uefa_table.c src/recomp_rt/win/season_uefa_lookup.c
        src/recomp_rt/win/season_uefa_ko_lookup.c src/recomp_rt/win/season_uefa_dates_table.c
        src/recomp_rt/win/season_uefa_days.c src/recomp_rt/win/season_fifa_days_table.c
        src/recomp_rt/win/season_cups.c src/recomp_rt/win/season_cups_table.c src/si/date.c
        src/recomp_rt/win/season_years.c)
    target_include_directories(future_2300_test PRIVATE src/recomp_rt/win include)
    target_compile_options(future_2300_test PRIVATE -O2)    # 300 years of days: seconds, not half a minute
    add_test(NAME future_2300 COMMAND future_2300_test "${CMAKE_SOURCE_DIR}/tests/seasons/future/known_faults.tsv")
    # The expected rule of every competition (the input of the history checker): its columns and values.
    add_test(NAME future_competitions COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/future/competitions_check.py")
    # The run set and its release check (0.6.2 slice 15), without a game: tests/seasons/future/run_set_test.py.
    add_test(NAME future_run_set COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/future/run_set_test.py")
    # The speed benchmark (0.8.0 slice 1), without a game: tests/seasons/speed_bench_test.py.
    add_test(NAME speed_bench COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/speed_bench_test.py")
    # The fan-out runner (speed track A), without a game: tests/seasons/fanout_run_test.py.
    add_test(NAME fanout_run COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/fanout_run_test.py")
    # The box report and the turbo triage (speed track H1), without a game: tests/seasons/box_report_test.py.
    add_test(NAME box_report COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/box_report_test.py")
    # F387: a FAILED line (a draw that the game could not make) fails every verdict of a run.
    add_test(NAME season_failed_draw COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/failed_draw_test.py")
    # The state audit (track H6b, layer L4) on planted faults, without a game: tests/audit/state_audit_test.py.
    add_test(NAME state_audit COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/audit/state_audit_test.py")
    # The cross-season audit of the players on planted faults, without a game: tests/audit/cross_season_test.py.
    add_test(NAME cross_season COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/audit/cross_season_test.py")
    # The test plan from a change (speed track H10), without a game: tests/seasons/test_plan_test.py.
    add_test(NAME test_plan COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/test_plan_test.py")
    # The sharded sweep (speed track H13), without a game: tests/seasons/sweep_test.py.
    add_test(NAME sweep COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/sweep_test.py")
    # The network scripts watch the address their games meet on (item 216): tests/smoke/address_watch_test.py.
    add_test(NAME address_watch COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/smoke/address_watch_test.py")
    # A rules report run with --year and no --database plays the season database of its expected files (item 129).
    add_test(NAME rules_report_database COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/rules_report_database_check.py")
    # The club_list check of the rules report prints its lines (0.6.2 open item 142).
    add_test(NAME rules_report_club_list COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/rules_report_club_list_check.py")
    # A play-off between two divisions: the rows count the direct places only (0.6.2 open item 259).
    add_test(NAME rules_report_cross_playoff COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/rules_report_cross_playoff_check.py")
    # The cups of 0.7.4 slice 26 find their rows; a start report alone of a Brazilian division takes its edition's row.
    add_test(NAME rules_report_editions COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/rules_report_editions_check.py")
    add_executable(winfit_test tests/winfit/test_winfit.c)
    target_include_directories(winfit_test PRIVATE src/recomp_rt/win)
    add_test(NAME winfit COMMAND winfit_test)
    add_executable(winscale_test tests/winscale/test_winscale.c)
    target_include_directories(winscale_test PRIVATE src/recomp_rt/win)
    add_test(NAME winscale COMMAND winscale_test)
    add_executable(press_hold_test tests/winscale/test_press_hold.c)
    target_include_directories(press_hold_test PRIVATE src/recomp_rt/win)
    add_test(NAME press_hold COMMAND press_hold_test)
    add_executable(work_pump_test tests/winscale/test_work_pump.c)
    target_include_directories(work_pump_test PRIVATE src/recomp_rt/win ${SDL2_INCLUDE_DIRS})
    target_link_libraries(work_pump_test PRIVATE ${SDL2_LIBRARIES})
    add_test(NAME work_pump COMMAND work_pump_test)
    # Issues 256 and 270: the bars beside the picture stay black after the name underline (frame.h).
    add_executable(frame_test tests/winscale/test_frame.c)
    target_include_directories(frame_test PRIVATE src/recomp_rt/win ${SDL2_INCLUDE_DIRS})
    target_link_libraries(frame_test PRIVATE ${SDL2_LIBRARIES})
    add_test(NAME frame COMMAND frame_test)
    # The letters that the Traditional fonts do not have (cp1252_glyphs.c).
    add_executable(fnt_compose_test tests/savename/test_fnt_compose.c src/recomp_rt/win/fnt_compose.c)
    target_include_directories(fnt_compose_test PRIVATE src/recomp_rt/win)
    add_test(NAME fnt_compose COMMAND fnt_compose_test)
    add_executable(savename_test tests/savename/test_cp1252.c)
    target_include_directories(savename_test PRIVATE src/recomp_rt/win)
    add_test(NAME savename COMMAND savename_test)
    # The order of the load list and the Restore Last Saved Game button (0.8.0 slice 19).
    add_executable(save_order_test tests/savename/test_save_order.c)
    target_include_directories(save_order_test PRIVATE src/recomp_rt/win)
    add_test(NAME save_order COMMAND save_order_test)
    # File name parts that are not UTF-8 (0.6.0 slice 15): win_host_path turns them into UTF-8.
    add_executable(path_utf8_test tests/pathutf8/test_path_utf8.c)
    target_include_directories(path_utf8_test PRIVATE src/recomp_rt/win)
    add_test(NAME path_utf8 COMMAND path_utf8_test)
    # 0.8.8: a division with too many clubs loses the weakest (season_cut.h).
    add_executable(club_cut_test tests/clubcut/test_club_cut.c)
    target_include_directories(club_cut_test PRIVATE src/recomp_rt/win)
    add_test(NAME club_cut COMMAND club_cut_test)
    add_executable(draw_test tests/draw/test_draw.c src/recomp_rt/win/draw.c)
    target_include_directories(draw_test PRIVATE src/recomp_rt/win)
    if(UNIX AND NOT APPLE)
        target_link_libraries(draw_test PRIVATE m)
    endif()
    add_test(NAME draw COMMAND draw_test)
    # Issue 252 (0.8.4): the pixel font of the version line on the main screen.
    add_executable(version_font_test tests/version_mark/test_version_font.c src/recomp_rt/win/version_font.c)
    target_include_directories(version_font_test PRIVATE src/recomp_rt/win)
    add_test(NAME version_font COMMAND version_font_test)
    add_executable(pickscore_test tests/picker/test_pick_score.c)
    target_include_directories(pickscore_test PRIVATE src/recomp_rt/win)
    add_test(NAME pickscore COMMAND pickscore_test)
    add_executable(saved_teams_test tests/teams/test_saved_teams.c)
    target_include_directories(saved_teams_test PRIVATE src/recomp_rt/win)
    add_test(NAME saved_teams COMMAND saved_teams_test)
    add_executable(colours_test tests/colours/test_colours.c)
    target_include_directories(colours_test PRIVATE src/recomp_rt/win)
    add_test(NAME colours COMMAND colours_test)
    add_executable(extras_test tests/extras/test_extras.c)
    target_include_directories(extras_test PRIVATE src/recomp_rt/win)
    add_test(NAME extras COMMAND extras_test)
    add_executable(positions_test tests/positions/test_positions.c)
    target_include_directories(positions_test PRIVATE src/recomp_rt/win)
    add_test(NAME positions COMMAND positions_test)
    add_executable(offer_budget_test tests/money/test_offer_budget.c)      # issue 281
    target_include_directories(offer_budget_test PRIVATE src/recomp_rt/win)
    add_test(NAME offer_budget COMMAND offer_budget_test)
    add_executable(pdf_test tests/pdfprint/test_pdf.c src/recomp_rt/win/pdf.c src/recomp_rt/win/turkish_text.c)
    target_include_directories(pdf_test PRIVATE src/recomp_rt/win)
    add_test(NAME pdf COMMAND pdf_test)
    add_executable(groups_test tests/groups/test_groups.c src/recomp_rt/win/groups_layout.c)
    target_include_directories(groups_test PRIVATE src/recomp_rt/win)
    add_test(NAME groups COMMAND groups_test)
    add_executable(compare_test tests/compare/test_compare.c src/recomp_rt/win/compare_layout.c
        src/recomp_rt/win/groups_layout.c)
    target_include_directories(compare_test PRIVATE src/recomp_rt/win)
    target_link_libraries(compare_test PRIVATE m)
    add_test(NAME compare COMMAND compare_test)
endif()


# The recompiled original: CM0102_EXE is set above the schema file (make_schema reads names from it).
if(TARGET make_schema)                  # schema_database (see make_schema above): the data sets of the game folder
    get_filename_component(SCHEMA_GAME_DIR "${CM0102_EXE}" DIRECTORY)
    add_test(NAME schema_database COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/schema/database_check.py"
        $<TARGET_FILE:make_schema> "${SCHEMA_GAME_DIR}/Data" "${SCHEMA_GAME_DIR}/Data-3.9.60"
        "${SCHEMA_GAME_DIR}/Data-3.9.65")
    set_tests_properties(schema_database PROPERTIES SKIP_RETURN_CODE 77)
    # schema_named: the named records (slice G1) read the values that the game's screens show
    add_test(NAME schema_named COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/schema/named_check.py"
        "${SCHEMA_GAME_DIR}/Data")
    set_tests_properties(schema_named PROPERTIES SKIP_RETURN_CODE 77)
endif()
if(EXISTS "$ENV{HOME}/.venvs/cm0102/bin/python")
    set(RECOMP_PYTHON_DEFAULT "$ENV{HOME}/.venvs/cm0102/bin/python")
else()
    set(RECOMP_PYTHON_DEFAULT "python3")
endif()
set(RECOMP_PYTHON "${RECOMP_PYTHON_DEFAULT}" CACHE FILEPATH "A Python with capstone, for tools/recomp")
# schema_formats (editor slice G7): the Update Team forms of the schema (database_formats, table id 22) against the
# original's load in the emulator of tests/diff, on two Update Team databases and the 3.9.68 data. It needs the python
# of RECOMP_PYTHON (unicorn) and test-fixtures/databases next to the repo; it skips without them.
if(TARGET make_schema)
    set(SCHEMA_FORMATS_DBS "${CMAKE_SOURCE_DIR}/../test-fixtures/databases")
    add_test(NAME schema_formats COMMAND "${RECOMP_PYTHON}" -I
        "${CMAKE_SOURCE_DIR}/tests/schema/database_formats_check.py" "${CM0102_EXE}"
        "${SCHEMA_FORMATS_DBS}/September 2012" "${SCHEMA_FORMATS_DBS}/October 2026/October 2026 Data Update"
        "${SCHEMA_GAME_DIR}/Data")
    set_tests_properties(schema_formats PROPERTIES SKIP_RETURN_CODE 77)
    # schema_needed (editor slice G8): needed_names against the code of the exe and the original's load in the
    # emulator of tests/diff (RECOMP_PYTHON), and every shipped data set has a row for each entry
    add_test(NAME schema_needed COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tests/schema/needed_names_check.py"
        "${CM0102_EXE}" "${SCHEMA_GAME_DIR}/Data" "${SCHEMA_GAME_DIR}/Data-3.9.60" "${SCHEMA_GAME_DIR}/Data-3.9.65"
        "${CMAKE_SOURCE_DIR}/../data-3960" "${CMAKE_SOURCE_DIR}/../data-3965"
        "${CMAKE_SOURCE_DIR}/../test-fixtures/databases/October 2026/October 2026 Data Update"
        "${CMAKE_SOURCE_DIR}/../test-fixtures/databases/September 2012")
    set_tests_properties(schema_needed PROPERTIES SKIP_RETURN_CODE 77)
endif()
# Competition history between 2001 and the start season (0.6.0 slice 11c): the C table matches plan.tsv and
# every row is valid. A Python test, so it runs on every platform.
enable_testing()
# Fault F518: a shell line must not read $? after a $(...) on the same line.
add_test(NAME shell_rc_check COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tests/lint/shell_rc_check.py")
set_tests_properties(shell_rc_check PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
add_test(NAME season_history_table COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_history_table.py" --check)
add_test(NAME season_history_rows_table COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_history_rows_table.py" --check)
# The November 2007 careers from the September 2008 rows (season_careers.h): the C table is the one of the research.
add_test(NAME season_careers_table COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_careers_table.py" --check)
# 0.6.2 open item 106: the C table of the real UEFA season coefficients matches its TSV and the researched values.
add_test(NAME season_coeffs_table COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_coeff_table.py" --check)
# The .dmg window background shows the logo art alone, with no drawn BOSMAN EDITION line under it (0.6.1
# item 1). Needs Pillow, so a skip (77) without it.
add_test(NAME dmg_background COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tests/mac/dmg_background_check.py")
set_tests_properties(dmg_background PROPERTIES SKIP_RETURN_CODE 77)

if(EXISTS "${CM0102_EXE}")
    set(RECOMP_SHARDS 128)
    set(RECOMP_OUT "${CMAKE_BINARY_DIR}/recomp")
    set(RECOMP_GEN "${RECOMP_OUT}/gen/table.c" "${RECOMP_OUT}/gen/functions.h")
    math(EXPR RECOMP_LAST "${RECOMP_SHARDS} - 1")
    foreach(i RANGE ${RECOMP_LAST})
        string(LENGTH "${i}" n)
        if(n EQUAL 1)
            set(i "00${i}")
        elseif(n EQUAL 2)
            set(i "0${i}")
        endif()
        list(APPEND RECOMP_GEN "${RECOMP_OUT}/gen/fn_${i}.c")
    endforeach()
    file(GLOB RECOMP_WIN CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/recomp_rt/win/*.c")
    file(GLOB RECOMP_TOOL CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/tools/recomp/*.py")
    set(RECOMP_RUNTIME_ARGS "")
    # Coverage build (speed track H10, tests/seasons/test_plan.py): marks in every function and hook, written with
    # RECOMP_COVERAGE=<file>. Off by default: releases and normal test builds have no marks. Use a build folder of its own.
    option(RECOMP_COVERAGE_BUILD "Coverage marks in the game (test aid, its own build folder)" OFF)
    if(RECOMP_COVERAGE_BUILD)
        list(APPEND RECOMP_RUNTIME_ARGS --coverage)
    endif()
    foreach(f ${RECOMP_WIN})
        list(APPEND RECOMP_RUNTIME_ARGS --runtime "${f}")
    endforeach()
    add_custom_command(
        OUTPUT "${RECOMP_OUT}/recomp.stamp"
        BYPRODUCTS ${RECOMP_GEN}
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/recomp/recomp.py"
            --exe "${CM0102_EXE}" --out "${RECOMP_OUT}"
            --functions "${CMAKE_SOURCE_DIR}/tools/recomp/functions.txt" --all --entries 0x947a13
            --shards ${RECOMP_SHARDS} ${RECOMP_RUNTIME_ARGS} --stamp "${RECOMP_OUT}/recomp.stamp"
        DEPENDS ${RECOMP_TOOL} "${CMAKE_SOURCE_DIR}/tools/recomp/functions.txt" ${RECOMP_WIN}
            "${CMAKE_SOURCE_DIR}/src/recomp_rt/rt.c" "${CMAKE_SOURCE_DIR}/src/recomp_rt/heap.c"
        COMMENT "Recompiling cm0102.exe to C"
        VERBATIM)
    add_custom_target(recomp_gen DEPENDS "${RECOMP_OUT}/recomp.stamp")
    # Native copies of the hot match engine helpers (issue 76, N2 slice A2, docs/research/2026-12-06-nm-pass.md):
    # tools/native/native_tr.py makes them from the generated C; RECOMP_NATIVE=on|check uses them (native.h).
    set(NATIVE_TR_OUT "${RECOMP_OUT}/native/nmatch_pass.c")
    add_custom_command(
        OUTPUT "${NATIVE_TR_OUT}"
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/native/native_tr.py" --gen "${RECOMP_OUT}/gen"
            --set "${CMAKE_SOURCE_DIR}/src/recomp_rt/win/native_set.h"
            --list "${CMAKE_SOURCE_DIR}/tools/native/nmatch_pass.txt" --out "${NATIVE_TR_OUT}"
        DEPENDS "${RECOMP_OUT}/recomp.stamp" "${CMAKE_SOURCE_DIR}/tools/native/native_tr.py"
            "${CMAKE_SOURCE_DIR}/tools/native/nmatch_pass.txt" "${CMAKE_SOURCE_DIR}/src/recomp_rt/win/native_set.h"
        COMMENT "Native copies of the match engine helpers"
        VERBATIM)

    # The host functions (src/recomp_rt/host.h): Windows when cross-compiled with mingw-w64, else POSIX.
    if(WIN32)
        set(RECOMP_HOST src/recomp_rt/host/win32.c src/recomp_rt/host/net_win32.c)
    else()
        set(RECOMP_HOST src/recomp_rt/host/posix.c src/recomp_rt/host/net_posix.c)
    endif()
    # Our Turkish text (data/turkish), as the tables that turkish_lang.c reads.
    add_custom_command(
        OUTPUT "${CMAKE_BINARY_DIR}/turkish/turkish_data.c"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/turkish"
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/turkish/make_tables.py"
            "${CMAKE_SOURCE_DIR}/data/turkish" "${CMAKE_BINARY_DIR}/turkish/turkish_data.c"
        DEPENDS tools/turkish/make_tables.py data/turkish/text.tsv data/turkish/events.tsv
            data/turkish/places.tsv data/turkish/words.tsv data/turkish/nations.tsv
            data/turkish/texts.tsv data/turkish/comp_eras.tsv
        COMMENT "Making the Turkish text tables"
        VERBATIM)
    # The Turkish people of every database (data/turkish/people), as tables with no pointer (turkish_name.h).
    file(GLOB TURKISH_PEOPLE_FILES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/data/turkish/people/*.tsv")
    add_custom_command(
        OUTPUT "${CMAKE_BINARY_DIR}/turkish/turkish_people.c"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/turkish"
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/turkish/make_people.py"
            "${CMAKE_SOURCE_DIR}/data/turkish/people" "${CMAKE_BINARY_DIR}/turkish/turkish_people.c"
        DEPENDS tools/turkish/make_people.py ${TURKISH_PEOPLE_FILES}
        COMMENT "Making the Turkish people tables"
        VERBATIM)
    if(NOT WIN32)
        add_custom_target(turkish_people_tables DEPENDS "${CMAKE_BINARY_DIR}/turkish/turkish_people.c")
        add_executable(turkish_people_test tests/turkish/test_turkish_people.c
            "${CMAKE_BINARY_DIR}/turkish/turkish_people.c" "${CMAKE_BINARY_DIR}/turkish/turkish_data.c"
            src/recomp_rt/win/turkish_text.c src/recomp_rt/win/turkish_name.c src/recomp_rt/win/turkish_screen.c)
        target_include_directories(turkish_people_test PRIVATE src/recomp_rt/win)
        add_dependencies(turkish_people_test turkish_tables turkish_people_tables)
        add_test(NAME turkish_people COMMAND turkish_people_test "${CMAKE_SOURCE_DIR}/data/turkish/people")
        add_executable(turkish_name_years_test tests/turkish/test_turkish_name_years.c
            "${CMAKE_BINARY_DIR}/turkish/turkish_people.c" "${CMAKE_BINARY_DIR}/turkish/turkish_data.c"
            src/recomp_rt/win/season_dates_table.c
            src/recomp_rt/win/turkish_text.c src/recomp_rt/win/turkish_name.c src/recomp_rt/win/turkish_screen.c)
        target_include_directories(turkish_name_years_test PRIVATE src/recomp_rt/win)
        add_dependencies(turkish_name_years_test turkish_tables turkish_people_tables)
        add_test(NAME turkish_name_years COMMAND turkish_name_years_test)
        add_test(NAME turkish_comp_eras COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tests/turkish/check_comp_eras.py"
            "${CMAKE_SOURCE_DIR}/data/turkish/comp_eras.tsv" "${CMAKE_BINARY_DIR}/seasons/names.tsv")
        # No Turkish text goes through two lookups (screen table, places, nations).
        add_custom_target(turkish_tables DEPENDS "${CMAKE_BINARY_DIR}/turkish/turkish_data.c")
        add_executable(turkish_nations_test tests/turkish/test_turkish_nations.c
            "${CMAKE_BINARY_DIR}/turkish/turkish_data.c" src/recomp_rt/win/turkish_text.c
            src/recomp_rt/win/turkish_name.c src/recomp_rt/win/turkish_screen.c)
        target_include_directories(turkish_nations_test PRIVATE src/recomp_rt/win)
        add_dependencies(turkish_nations_test turkish_tables)
        add_test(NAME turkish_nations COMMAND turkish_nations_test "${CMAKE_SOURCE_DIR}/tests/turkish/accent_names.txt")
        # The Turkish description line of the Options box fits its two lines and its font.
        add_executable(turkish_help_test tests/turkish/test_turkish_help.c
            "${CMAKE_BINARY_DIR}/turkish/turkish_data.c" src/recomp_rt/win/turkish_text.c
            src/recomp_rt/win/turkish_name.c src/recomp_rt/win/turkish_screen.c src/recomp_rt/win/help_font.c
            src/recomp_rt/win/options.c src/recomp_rt/host/posix.c)
        target_include_directories(turkish_help_test PRIVATE src/recomp_rt/win)
        add_dependencies(turkish_help_test turkish_tables)
        add_test(NAME turkish_help COMMAND turkish_help_test)
    endif()
    add_executable(cm0102_recomp ${RECOMP_GEN} "${NATIVE_TR_OUT}"
        "${CMAKE_BINARY_DIR}/turkish/turkish_data.c" "${CMAKE_BINARY_DIR}/turkish/turkish_people.c"
        src/recomp_rt/rt.c
        src/recomp_rt/heap.c
        ${RECOMP_HOST}
        src/recomp_rt/host/link.c
        src/recomp_rt/host/link_pass.c
        ${RECOMP_WIN}
        src/cm3/key_comp_names.c
        src/cm3/key_ids_table.c
    )
    # The key table of set_key_ids for the load check (season_load_check.c): the port's headers for these two only.
    set_source_files_properties(src/cm3/key_comp_names.c src/cm3/key_ids_table.c TARGET_DIRECTORY cm0102_recomp
        PROPERTIES INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/include")
    add_dependencies(cm0102_recomp recomp_gen)
    # The host qsort of the player history lists (qsort6.c) sorts as the recompiled qsort 0x945333 does,
    # rows and eax, so "Player histories" is faster and the game stays the same (rule Q152). The same run
    # checks the host _ftol (crt.c) and the cache of calls through an address (rt.c) (0.6.2 item 110). The hot copies
    # are checked against the recompiled code, so the native code (native.h, on by default) is off here.
    get_filename_component(CM0102_EXE_DIR "${CM0102_EXE}" DIRECTORY)
    # A Turkish game plays the same match as an English game (display only): the Basel friendly of prematch.sav with three
    # seeds, each in English and in Turkish, side by side (about fifteen minutes). The random draws of the match and the
    # game saved the day after must be equal. Skips (77) without prematch.sav.
    add_test(NAME turkish_same_match COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/turkish/same_match_run.py"
        $<TARGET_FILE:cm0102_recomp> "${CM0102_EXE_DIR}" "${CMAKE_BINARY_DIR}/turkish-same-match" 1,2,3)
    set_tests_properties(turkish_same_match PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 3000 LABELS "match")
    # The schema file against the game's own load of a save (Bosman Editor slice 1): a 2008 checkpoint of the 0.8.3 OFC
    # work (run-logs/083-ofc/cp-2008.sav and its .shapes, as schema-cp-2008.sav in the test fixtures folder) read
    # through packaging/schema.json, compared with the tables that load_game_data 0x82a9c0 leaves (RECOMP_SCHEMA_DUMP),
    # and start.sav. Skips (77) when the save is missing.
    add_test(NAME schema_save COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/schema/save_check.py"
        $<TARGET_FILE:cm0102_recomp> "${CM0102_EXE_DIR}" schema-cp-2008.sav)
    set_tests_properties(schema_save PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1800)
    add_test(NAME schema_save_start COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/schema/save_check.py"
        $<TARGET_FILE:cm0102_recomp> "${CM0102_EXE_DIR}" start.sav)
    set_tests_properties(schema_save_start PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1800)
    # Slice 3: a played save whose contract.dat and scout_manager.dat hold every section (short list results, scout
    # requests, a club table, a squad status offer, held offers).
    add_test(NAME schema_save_parts COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/schema/save_check.py"
        $<TARGET_FILE:cm0102_recomp> "${CM0102_EXE_DIR}" ofc-2008-old-setup.sav)
    set_tests_properties(schema_save_parts PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1800)
    # Editor slice GE4: injury.dat, discipline.dat and transfer.dat of the 2008 checkpoint read through the walked
    # parts of packaging/schema.json, with no game, and the links between their records. Skips (77) without the save.
    add_test(NAME schema_walked COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/schema/walked_check.py"
        schema-cp-2008.sav)
    set_tests_properties(schema_walked PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 600)
    # Editor slice GE2: names added to a save load and play a season, a short part and a wrong row id (save_names_check.py
    # docstring). Skips (77) without the save.
    add_test(NAME schema_save_names COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/schema/save_names_check.py"
        $<TARGET_FILE:cm0102_recomp> "${CM0102_EXE_DIR}" schema-cp-2008.sav --keep "${CMAKE_BINARY_DIR}/schema_save_names")
    set_tests_properties(schema_save_names PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 3600)
    # The save parts of Bosman Editor in the game (spec slice 2): a save of 0.8.3 loads, each new save holds the schema
    # mark (read through packaging/schema.json), and the edited part shows in the error box and the display report and
    # stays in the next save, also with the season code off. Five games at once, about a minute. Skips (77) without
    # start.sav.
    # CM0102_OLD_PROGRAM: a cm0102_recomp of 0.8.3. When set, the test also loads a save with both parts in it, which
    # must load and save there (0.8.3 ignores parts it does not know).
    set(CM0102_OLD_PROGRAM "" CACHE FILEPATH "A cm0102_recomp of 0.8.3, for the test editor_parts_game")
    set(EDITOR_PARTS_OLD "")
    if(CM0102_OLD_PROGRAM)
        set(EDITOR_PARTS_OLD --old "${CM0102_OLD_PROGRAM}")
    endif()
    add_test(NAME editor_parts_game COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/schema/editor_parts_check.py"
        $<TARGET_FILE:cm0102_recomp> "${CM0102_EXE_DIR}" ${EDITOR_PARTS_OLD})
    set_tests_properties(editor_parts_game PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1800)
    add_test(NAME qsort6 COMMAND cm0102_recomp --game "${CM0102_EXE_DIR}")
    set_tests_properties(qsort6 PROPERTIES ENVIRONMENT
        "RECOMP_QSORT_TEST=1;RECOMP_NATIVE=off;SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy;RECOMP_NO_BOX=1;RECOMP_USER_DIR=${CMAKE_BINARY_DIR}/qsort6-user")
    # Reads of the original that depend on where memory lies (0.6.2 open item 138b, layout_reads.c): the original's
    # match player constructor gives the same record in blocks that held other bytes. With the fix off
    # (RECOMP_LAYOUT_FIXES=keep:players, the original's code) the records differ, so layout_reads_kept must fail.
    add_test(NAME layout_reads COMMAND cm0102_recomp --game "${CM0102_EXE_DIR}")
    set_tests_properties(layout_reads PROPERTIES ENVIRONMENT
        "RECOMP_LAYOUT_TEST=1;SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy;RECOMP_NO_BOX=1;RECOMP_USER_DIR=${CMAKE_BINARY_DIR}/layout-user")
    add_test(NAME layout_reads_kept COMMAND cm0102_recomp --game "${CM0102_EXE_DIR}")
    set_tests_properties(layout_reads_kept PROPERTIES WILL_FAIL TRUE ENVIRONMENT
        "RECOMP_LAYOUT_TEST=1;RECOMP_LAYOUT_FIXES=keep:players;SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy;RECOMP_NO_BOX=1;RECOMP_USER_DIR=${CMAKE_BINARY_DIR}/layout-kept-user")
    # A competition with no stats object (SpaLower, FraLower) has no History option and no history screen (fault F324,
    # comp_history.c). With RECOMP_BOX_FIXES=off the option and the screen come back, so comp_history_kept must fail.
    add_test(NAME comp_history COMMAND cm0102_recomp --game "${CM0102_EXE_DIR}")
    set_tests_properties(comp_history PROPERTIES PASS_REGULAR_EXPRESSION "comp history test: ok" ENVIRONMENT
        "RECOMP_COMP_HISTORY_TEST=1;SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy;RECOMP_NO_BOX=1;RECOMP_USER_DIR=${CMAKE_BINARY_DIR}/comp-history-user")
    # The utils_random wrap takes the recompiled function while the draw guard's hook is set (fault F371): the native
    # one stops the program on the hook (code 87).
    add_test(NAME random_hook COMMAND cm0102_recomp --game "${CM0102_EXE_DIR}")
    set_tests_properties(random_hook PROPERTIES PASS_REGULAR_EXPRESSION "random hook test: ok" ENVIRONMENT
        "RECOMP_RANDOM_HOOK_TEST=1;SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy;RECOMP_NO_BOX=1;RECOMP_USER_DIR=${CMAKE_BINARY_DIR}/random-hook-user")
    add_test(NAME comp_history_kept COMMAND cm0102_recomp --game "${CM0102_EXE_DIR}")
    set_tests_properties(comp_history_kept PROPERTIES WILL_FAIL TRUE ENVIRONMENT
        "RECOMP_COMP_HISTORY_TEST=1;RECOMP_BOX_FIXES=off;SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy;RECOMP_NO_BOX=1;RECOMP_USER_DIR=${CMAKE_BINARY_DIR}/comp-history-kept-user")
    # The switch knows every group: three named groups give no warning, a name it does not know gives one.
    add_test(NAME layout_reads_names COMMAND cm0102_recomp --game "${CM0102_EXE_DIR}")
    set_tests_properties(layout_reads_names PROPERTIES
        PASS_REGULAR_EXPRESSION "unknown group bogus"
        FAIL_REGULAR_EXPRESSION "unknown group (captain|players|daily|stats|loans|squads|officials|training|contracts|schedules|fitness)"
        ENVIRONMENT "RECOMP_LAYOUT_TEST=1;RECOMP_LAYOUT_FIXES=keep:stats,loans,squads,officials,training,contracts,schedules,fitness,bogus;SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy;RECOMP_NO_BOX=1;RECOMP_USER_DIR=${CMAKE_BINARY_DIR}/layout-names-user")
    # 0.7.4: no schedule of the original writes a record past its block (RusPrm 0x7ead50, 31 match days in 30).
    add_test(NAME schedule_records COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tests/recomp/schedule_records_check.py"
        "${CM0102_EXE}")
    add_test(NAME layout_reads_check COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tests/recomp/layout_reads_check.py"
        --exe "${CM0102_EXE}")
    # 0.6.0 slice 11c: the build stops when the history table is not the one plan.tsv gives, or a row is not valid.
    add_custom_command(
        OUTPUT "${CMAKE_BINARY_DIR}/seasons/history.ok"
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_history_table.py" --check
            --stamp "${CMAKE_BINARY_DIR}/seasons/history.ok"
        DEPENDS "${CMAKE_SOURCE_DIR}/tools/seasons/make_history_table.py"
            "${CMAKE_SOURCE_DIR}/docs/research/history-0.6.0/plan.tsv"
            "${CMAKE_SOURCE_DIR}/docs/research/history-0.6.0/plan-official.tsv"
            "${CMAKE_SOURCE_DIR}/docs/research/history-0.6.0/plan-fixes.tsv"
            "${CMAKE_SOURCE_DIR}/src/recomp_rt/win/season_history_table.c"
        COMMENT "Checking the competition history table"
        VERBATIM)
    add_custom_target(season_history_check DEPENDS "${CMAKE_BINARY_DIR}/seasons/history.ok")
    add_dependencies(cm0102_recomp season_history_check)
    # 0.6.0 slice 12: the competition classes of the rules report (from the exe, not committed) and the
    # rules table of the game (Seasons/rules.tsv of the download; tests read it with RECOMP_RULES_TABLE).
    file(GLOB RULES_PARTS CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/docs/research/rules-0.6.0/*.tsv")
    add_custom_command(
        OUTPUT "${CMAKE_BINARY_DIR}/seasons/comp_classes.c"
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_comp_classes.py"
            --exe "${CM0102_EXE}" --out "${CMAKE_BINARY_DIR}/seasons/comp_classes.c"
        DEPENDS "${CMAKE_SOURCE_DIR}/tools/seasons/make_comp_classes.py" "${CMAKE_SOURCE_DIR}/tools/recomp/pe.py"
            "${CMAKE_SOURCE_DIR}/docs/research/function-map/names.tsv"
        COMMENT "Finding the competition classes of cm0102.exe"
        VERBATIM)
    add_custom_command(
        OUTPUT "${CMAKE_BINARY_DIR}/seasons/rules.tsv"
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_rules.py"
            --out "${CMAKE_BINARY_DIR}/seasons/rules.tsv"
        DEPENDS "${CMAKE_SOURCE_DIR}/tools/seasons/make_rules.py" ${RULES_PARTS}
        COMMENT "Making the rules table"
        VERBATIM)
    # 0.6.0 slice 15: the names table (Seasons/names.tsv) and the club moves table (Seasons/clubs.tsv).
    file(GLOB CLUBS_PARTS CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/docs/research/rules-0.6.0/*-clubs.tsv")
    add_custom_command(
        OUTPUT "${CMAKE_BINARY_DIR}/seasons/names.tsv"
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_names.py"
            --out "${CMAKE_BINARY_DIR}/seasons/names.tsv"
        DEPENDS "${CMAKE_SOURCE_DIR}/tools/seasons/make_names.py" "${CMAKE_SOURCE_DIR}/tools/seasons/make_rules.py"
            ${RULES_PARTS}
        COMMENT "Making the names table"
        VERBATIM)
    add_custom_command(
        OUTPUT "${CMAKE_BINARY_DIR}/seasons/clubs.tsv"
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_clubs.py"
            --out "${CMAKE_BINARY_DIR}/seasons/clubs.tsv"
        DEPENDS "${CMAKE_SOURCE_DIR}/tools/seasons/make_clubs.py" "${CMAKE_SOURCE_DIR}/tools/seasons/make_rules.py"
            ${RULES_PARTS} ${CLUBS_PARTS}
        COMMENT "Making the club moves table"
        VERBATIM)
    # 0.6.0 slice 15b: the club records table (Seasons/club_records.tsv).
    file(GLOB CLUB_RECORDS_PARTS CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/docs/research/club-records-0.6.0/*.tsv")
    add_custom_command(
        OUTPUT "${CMAKE_BINARY_DIR}/seasons/club_records.tsv"
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_club_records.py"
            --out "${CMAKE_BINARY_DIR}/seasons/club_records.tsv"
        DEPENDS "${CMAKE_SOURCE_DIR}/tools/seasons/make_club_records.py" "${CMAKE_SOURCE_DIR}/tools/seasons/make_clubs.py"
            ${RULES_PARTS} ${CLUBS_PARTS} ${CLUB_RECORDS_PARTS}
        COMMENT "Making the club records table"
        VERBATIM)
    # 0.8.0 slice 33: the list of real new players (Seasons/real_players.tsv and the names of clubs and nations).
    set(REAL_PLAYERS_FILES)
    foreach(t real_players real_player_clubs real_player_nations)
        add_custom_command(
            OUTPUT "${CMAKE_BINARY_DIR}/seasons/${t}.tsv"
            COMMAND "${CMAKE_COMMAND}" -E copy "${CMAKE_SOURCE_DIR}/docs/research/real-players-0.8.0/${t}.tsv"
                "${CMAKE_BINARY_DIR}/seasons/${t}.tsv"
            DEPENDS "${CMAKE_SOURCE_DIR}/docs/research/real-players-0.8.0/${t}.tsv"
            VERBATIM)
        list(APPEND REAL_PLAYERS_FILES "${CMAKE_BINARY_DIR}/seasons/${t}.tsv")
    endforeach()
    add_custom_target(seasons_rules ALL DEPENDS "${CMAKE_BINARY_DIR}/seasons/rules.tsv"
        "${CMAKE_BINARY_DIR}/seasons/names.tsv" "${CMAKE_BINARY_DIR}/seasons/clubs.tsv"
        "${CMAKE_BINARY_DIR}/seasons/club_records.tsv" ${REAL_PLAYERS_FILES})
    target_sources(cm0102_recomp PRIVATE "${CMAKE_BINARY_DIR}/seasons/comp_classes.c")
    target_sources(cm0102_recomp PRIVATE "${CMAKE_BINARY_DIR}/seasons/season_format_shapes.c")    # Bosman Editor G4
    add_dependencies(cm0102_recomp seasons_rules)
    # The season change (0.6.0 slice 16): the committed wraps of start_new_season match the class table.
    add_test(NAME season_starts COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_start_wraps.py"
        --exe "${CM0102_EXE}" --classes "${CMAKE_BINARY_DIR}/seasons/comp_classes.c" --check)
    # League sizes (0.6.0 slice 18): the committed wraps of set_up_rules match tools/recomp/league_sizes.py.
    add_test(NAME season_size_wraps COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_size_wraps.py" --check)
    # The checks of the league size runs (0.7.2 league sizes, slice 2) on made-up templates.
    add_test(NAME league_size_run_self_test COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/league_size_run.py"
        --self-test)
    # Gap 47: every K League count change is a new club or a K League 2 move, played with no division (no K League 2 class).
    add_test(NAME kor_count_changes COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/kor_count_changes_check.py"
        "${CMAKE_BINARY_DIR}")
    # The Argentine Primera (0.7.2 league sizes, slice 15): the fixture plans of the zones and the derby round, and the
    # committed table of the zones, rivals and derbies of the research.
    add_executable(arg_prm_plan_test tests/seasons/test_arg_prm_plan.c src/recomp_rt/win/season_arg_plan.c)
    target_include_directories(arg_prm_plan_test PRIVATE src/recomp_rt/win)
    add_test(NAME arg_prm_plan COMMAND arg_prm_plan_test)
    add_test(NAME arg_prm_zones COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_arg_prm_zones.py" --check)
    # The calendar of the Argentine leagues (0.7.4 slice 22b).
    add_executable(arg_cal_test tests/seasons/test_arg_cal.c src/recomp_rt/win/season_arg_cal.c
        src/recomp_rt/win/season_arg_po_plan.c src/recomp_rt/win/season_arg_plan.c
        src/recomp_rt/win/season_arg_second_table.c src/recomp_rt/win/season_template.c)
    target_include_directories(arg_cal_test PRIVATE src/recomp_rt/win)
    add_test(NAME arg_cal COMMAND arg_cal_test)
    # The play-offs of the Argentine leagues (0.7.4 slice 20), and the zones and derbies of the second division.
    add_executable(arg_po_plan_test tests/seasons/test_arg_po_plan.c src/recomp_rt/win/season_arg_po_plan.c
        src/recomp_rt/win/season_arg_plan.c src/recomp_rt/win/season_arg_second_table.c)
    target_include_directories(arg_po_plan_test PRIVATE src/recomp_rt/win)
    add_test(NAME arg_po_plan COMMAND arg_po_plan_test)
    add_test(NAME arg_second_zones COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tools/seasons/make_arg_second_zones.py" --check)
    # The checks of the size step runs (slice 3) and of the English exchange (slice 8, D15) on made-up logs.
    add_test(NAME size_step_run_self_test COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/size_step_run.py"
        --self-test)
    add_test(NAME over_four_run_self_test COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/over_four_run.py"
        --self-test)
    # The cups of western Europe take the real divisions (0.7.2 league sizes, slice 5): the counts with grown and
    # shrunk divisions on a made-up club table, and the run list of the season runs (tests/seasons/cup_size_run.py).
    add_executable(season_cup_west_test tests/seasons/test_season_cup_west.c src/recomp_rt/win/season_cup_sizes_west.c)
    target_include_directories(season_cup_west_test PRIVATE src/recomp_rt/win src/recomp_rt include)
    add_test(NAME season_cup_west COMMAND season_cup_west_test)
    add_test(NAME cup_size_run_list COMMAND python3 -I "${CMAKE_SOURCE_DIR}/tests/seasons/cup_size_run.py" --list)
    # Cup lists (0.6.2 item 64): every cup list of the original starts cleared in a season game.
    add_test(NAME cup_list_clear COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tests/seasons/cup_list_clear_check.py"
        --exe "${CM0102_EXE}")
    target_include_directories(cm0102_recomp PRIVATE src/recomp_rt src/recomp_rt/win "${RECOMP_OUT}/gen"
        ${SDL2_INCLUDE_DIRS})
    if(RECOMP_COVERAGE_BUILD)
        target_compile_definitions(cm0102_recomp PRIVATE RECOMP_COVERAGE_BUILD=1)
    endif()
    target_compile_definitions(cm0102_recomp PRIVATE CM0102_DEFAULT_EXE="${CM0102_EXE}"
        CM0102_VERSION="${PROJECT_VERSION}")
    # The generated C: exact integer wrap, no strict aliasing, no warnings (it is not read by people).
    # RECOMP_OPT: the optimisation flags of the game code (speed tests).
    set(RECOMP_OPT "-O1" CACHE STRING "Optimisation flags of the recompiled game")
    set_source_files_properties(${RECOMP_GEN} PROPERTIES GENERATED TRUE COMPILE_OPTIONS "${RECOMP_OPT};-w")
    set_source_files_properties("${NATIVE_TR_OUT}" PROPERTIES GENERATED TRUE COMPILE_OPTIONS "${RECOMP_OPT};-w")
    target_compile_options(cm0102_recomp PRIVATE -fno-strict-aliasing -fwrapv ${RECOMP_OPT})
    # ThinLTO on the Mac (0.6.2 item 110): the linker can inline small functions of the original into their
    # callers across the generated files (the CRT float to integer call, the random function, getters), which
    # made a game day about 9 % faster. The game stays the same (same-save set). The cache keeps a relink short.
    if(APPLE AND CMAKE_C_COMPILER_ID MATCHES "Clang")
        option(CM0102_LTO "ThinLTO for the game on the Mac" ON)
        if(CM0102_LTO)
            target_compile_options(cm0102_recomp PRIVATE -flto=thin)
            target_link_options(cm0102_recomp PRIVATE -flto=thin "LINKER:-cache_path_lto,${CMAKE_BINARY_DIR}/lto-cache")
        endif()
    endif()
    # Profile-guided build (speed track H11). tools/pgo/make_profile.sh makes the profile and the order file.
    # RECOMP_PGO_GEN=ON: a counting build that writes LLVM_PROFILE_FILE at exit (for the profile runs only).
    # RECOMP_PGO=<file.profdata>: build with that profile. RECOMP_ORDER_FILE=<file>: link the functions in that order.
    option(RECOMP_PGO_GEN "Counting build for the profile of a profile-guided build" OFF)
    set(RECOMP_PGO "" CACHE FILEPATH "Merged clang profile (.profdata) for a profile-guided build")
    set(RECOMP_ORDER_FILE "" CACHE FILEPATH "Linker order file of the hot functions (Mac)")
    if(RECOMP_PGO_GEN)
        target_compile_options(cm0102_recomp PRIVATE -fprofile-instr-generate)
        target_link_options(cm0102_recomp PRIVATE -fprofile-instr-generate)
    elseif(RECOMP_PGO)
        target_compile_options(cm0102_recomp PRIVATE "-fprofile-instr-use=${RECOMP_PGO}"
            -Wno-profile-instr-unprofiled -Wno-profile-instr-out-of-date)
        target_link_options(cm0102_recomp PRIVATE "-fprofile-instr-use=${RECOMP_PGO}")
        set_property(TARGET cm0102_recomp APPEND PROPERTY LINK_DEPENDS "${RECOMP_PGO}")
    endif()
    if(APPLE AND RECOMP_ORDER_FILE)
        target_link_options(cm0102_recomp PRIVATE "LINKER:-order_file,${RECOMP_ORDER_FILE}")
        set_property(TARGET cm0102_recomp APPEND PROPERTY LINK_DEPENDS "${RECOMP_ORDER_FILE}")
    endif()
    # Every call of the original is a host call: give the main thread a deep stack.
    if(WIN32)
        include(packaging/windows/windows.cmake)
    else()
        if(APPLE)
            target_link_options(cm0102_recomp PRIVATE "LINKER:-stack_size,0x10000000")
        endif()
        find_package(Threads REQUIRED)
        target_link_libraries(cm0102_recomp PRIVATE ${SDL2_LIBRARIES} m Threads::Threads)
    endif()
    # The secure connection of online play (src/recomp_rt/win/secure.c).
    target_link_libraries(cm0102_recomp PRIVATE mbedtls)
    # Game updates U2: update_sig.c (a runtime file) checks update.json with Monocypher's Ed25519.
    target_sources(cm0102_recomp PRIVATE "${monocypher_SOURCE_DIR}/src/monocypher.c"
        "${monocypher_SOURCE_DIR}/src/optional/monocypher-ed25519.c")
    target_include_directories(cm0102_recomp PRIVATE "${monocypher_SOURCE_DIR}/src"
        "${monocypher_SOURCE_DIR}/src/optional")
    # Game updates U3: Update now on the Mac is Sparkle (update_now_mac.m, loaded from the app at run time). update_now.c
    # leaves out its empty bodies on the Mac.
    if(APPLE)
        enable_language(OBJC)
        target_sources(cm0102_recomp PRIVATE src/recomp_rt/win/update_now_mac.m)
        set_source_files_properties(src/recomp_rt/win/update_now_mac.m TARGET_DIRECTORY cm0102_recomp
            PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
        target_link_libraries(cm0102_recomp PRIVATE "-framework AppKit")
    endif()
else()
    message(STATUS "cm0102_recomp: ${CM0102_EXE} not found, so the recompiled game is not built")
endif()

# The Mac download (docs/specs/2026-10-14-re-signed-edition-release-spec.md, slice 5).
#   cmake -B build -DCM0102_GAME_DIR=<clean files folder> [-DCM0102_ICNS=<icon.icns>] ...
#   cmake --build build --target mac_dmg
# tools/mac/make_app.sh builds the app for arm64 and x86_64, joins them with lipo, bundles SDL2, signs ad
# hoc and writes the .dmg. tools/mac/check_package.py checks the result (target mac_check).
if(APPLE AND TARGET cm0102_recomp)
    set(CM0102_GAME_DIR "" CACHE PATH "Folder with the clean files (cm0102.exe, Data, Pictures) for the Mac app")
    set(CM0102_ICNS "" CACHE FILEPATH "Optional .icns file for the app icon. No icon is committed.")
    set(CM0102_SDL2_PREFIX_ARM64 "/opt/homebrew" CACHE PATH "SDL2 prefix (lib and include) built for arm64")
    set(CM0102_SDL2_PREFIX_X86_64 "" CACHE PATH "SDL2 prefix built for x86_64. Empty: the app is arm64 only")
    set(CM0102_APP_OUT "${CMAKE_BINARY_DIR}/mac" CACHE PATH "Output folder of the .app and .dmg")
    add_custom_target(mac_dmg
        COMMAND "${CMAKE_SOURCE_DIR}/tools/mac/make_app.sh"
            --game "${CM0102_GAME_DIR}" --exe "${CM0102_EXE}" --icns "${CM0102_ICNS}"
            --sdl2-arm64 "${CM0102_SDL2_PREFIX_ARM64}" --sdl2-x86_64 "${CM0102_SDL2_PREFIX_X86_64}"
            --out "${CM0102_APP_OUT}" --version "${PROJECT_VERSION}"
        COMMENT "Making the Mac app and .dmg"
        VERBATIM USES_TERMINAL)
    set(CM0102_CHECK_ARCHS "")
    if(NOT CM0102_SDL2_PREFIX_X86_64)
        set(CM0102_CHECK_ARCHS --archs arm64)
    endif()
    add_custom_target(mac_check
        COMMAND "${RECOMP_PYTHON}" -I "${CMAKE_SOURCE_DIR}/tools/mac/check_package.py"
            "${CM0102_APP_OUT}/CM-01-02-Bosman-Edition-${PROJECT_VERSION}-mac.dmg"
            --version "${PROJECT_VERSION}" ${CM0102_CHECK_ARCHS}
        COMMENT "Checking the Mac download"
        VERBATIM USES_TERMINAL)
endif()
