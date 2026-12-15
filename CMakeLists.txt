cmake_minimum_required(VERSION 3.23)

project(
    TrueBloodDovahkiin
    VERSION 1.3.0
    DESCRIPTION "True Blood Dovahkiin - Follower-Perspective Living-World Dungeon Master Engine for Skyrim SE/AE/VR"
    LANGUAGES CXX
)

option(TRUEBLOOD_STANDALONE "Build only the SDK-free TrueBloodCore simulation library and tests" OFF)
option(TRUEBLOOD_BUILD_TESTS "Build the unit and campaign simulation test executables" ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_SKYRIM_SE "Target Skyrim Special Edition (1.5.97)" ON)
option(BUILD_SKYRIM_AE "Target Skyrim Anniversary Edition (1.6+ / 1.7+)" ON)
option(BUILD_SKYRIM_VR "Target Skyrim VR" ON)

if(NOT BUILD_SKYRIM_SE AND NOT BUILD_SKYRIM_AE AND NOT BUILD_SKYRIM_VR)
    message(FATAL_ERROR "At least one Skyrim runtime must be enabled.")
endif()

if(NOT DEFINED ENV{VCPKG_ROOT} AND NOT TRUEBLOOD_STANDALONE)
    message(FATAL_ERROR
        "\n"
        "  VCPKG_ROOT is not set.\n"
        "  Set VCPKG_ROOT to your vcpkg checkout (e.g. D:\\vcpkg), or configure standalone:\n"
        "      cmake --preset standalone\n")
endif()

enable_testing()

# ---------------------------------------------------------------------------
# Single-sourced version header
# ---------------------------------------------------------------------------
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/TrueBloodVersion.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/TrueBloodVersion.h"
    @ONLY
)

# ---------------------------------------------------------------------------
# Pure C++23 Simulation Core (SDK-free; compiles identically standalone & SKSE)
# ---------------------------------------------------------------------------
set(TRUEBLOOD_CORE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/CampaignDirector.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/Config.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/CoSaveCodec.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/DiegeticIntel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/DragonbornAgency.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/DungeonAftermath.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/DungeonMaster.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/MortalityController.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/PartyRosterManager.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/SaveStateReconciler.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/SimulationSeam.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Core/WorldClock.cpp"
)

foreach(_src IN LISTS TRUEBLOOD_CORE_SOURCES)
    if(NOT EXISTS "${_src}")
        message(FATAL_ERROR "Listed Core source file does not exist: ${_src}")
    endif()
endforeach()

add_library(TrueBloodCore STATIC ${TRUEBLOOD_CORE_SOURCES})
target_include_directories(TrueBloodCore
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_BINARY_DIR}/generated"
)
target_compile_features(TrueBloodCore PUBLIC cxx_std_23)

if(MSVC)
    target_compile_options(TrueBloodCore PRIVATE /W4 /WX /permissive- /Zc:preprocessor /utf-8 /EHsc)
endif()

# ---------------------------------------------------------------------------
# Helper: keep assert() live in Release test executables (/UNDEBUG)
# ---------------------------------------------------------------------------
function(trueblood_force_asserts target)
    if(MSVC)
        target_compile_options(${target} PRIVATE $<$<NOT:$<CONFIG:Debug>>:/UNDEBUG>)
    else()
        target_compile_options(${target} PRIVATE $<$<NOT:$<CONFIG:Debug>>:-UNDEBUG>)
    endif()
endfunction()

if(TRUEBLOOD_BUILD_TESTS)
    set(TRUEBLOOD_TEST_SUITES
        CampaignDirectorTests
        PartyRosterTests
        MortalityAndIntelTests
        DungeonMasterSimTests
        SeamHysteresisSoakTests
        WatchtowerAndHooksTests
        MortalityLineageAndRivalsTests
        ClimaxAndAftermathTests
        SaveAdoptionAndUninstallTests
        CoSaveAndConfigHardeningTests
    )
    foreach(_suite IN LISTS TRUEBLOOD_TEST_SUITES)
        set(_test_src "${CMAKE_CURRENT_SOURCE_DIR}/tests/${_suite}.cpp")
        if(NOT EXISTS "${_test_src}")
            message(FATAL_ERROR "Listed test source file does not exist: ${_test_src}")
        endif()
        add_executable(${_suite} "${_test_src}")
        target_link_libraries(${_suite} PRIVATE TrueBloodCore)
        trueblood_force_asserts(${_suite})
        if(MSVC)
            target_compile_options(${_suite} PRIVATE /W4 /WX /permissive- /Zc:preprocessor /utf-8 /EHsc)
        endif()
        set_target_properties(${_suite} PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin")
        add_test(NAME ${_suite} COMMAND ${_suite})
    endforeach()
endif()

if(TRUEBLOOD_STANDALONE)
    message(STATUS "[TrueBloodDovahkiin] STANDALONE mode - TrueBloodCore + test suites configured.")
    return()
endif()

# ---------------------------------------------------------------------------
# SKSE Plugin Build (CommonLibSSE-NG required)
# ---------------------------------------------------------------------------
set(COMMONLIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/extern/CommonLibSSE-NG")
if(NOT EXISTS "${COMMONLIB_DIR}/CMakeLists.txt")
    message(FATAL_ERROR
        "CommonLibSSE-NG is missing at ${COMMONLIB_DIR}.\n"
        "Run: git submodule update --init --recursive")
endif()

set(BUILD_TESTS OFF CACHE BOOL "CommonLibSSE-NG tests" FORCE)
set(ENABLE_SKYRIM_SE ${BUILD_SKYRIM_SE} CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_AE ${BUILD_SKYRIM_AE} CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_VR ${BUILD_SKYRIM_VR} CACHE BOOL "" FORCE)

add_subdirectory("${COMMONLIB_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/CommonLibSSE")

if(NOT TARGET CommonLibSSE::CommonLibSSE)
    message(FATAL_ERROR
        "CommonLibSSE-NG failed to define CommonLibSSE::CommonLibSSE. "
        "Verify vcpkg x64-windows-static-md dependencies.")
endif()

set(TRUEBLOOD_PLUGIN_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Main.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Engine/AiMasteryBridge.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Engine/AppearanceManager.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Engine/CombatMortalityHook.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Engine/DungeonAftermathApplier.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Engine/HudAndWordWallHook.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Engine/PluginForms.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Engine/RuntimeDriver.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Engine/SkseCoSave.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Engine/VanillaWorldBridge.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Integrations/ConfigPanel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Integrations/ConsoleCommands.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Integrations/TrueGazeBridge.cpp"
)

foreach(_src IN LISTS TRUEBLOOD_PLUGIN_SOURCES)
    if(NOT EXISTS "${_src}")
        message(FATAL_ERROR "Listed SKSE plugin source file does not exist: ${_src}")
    endif()
endforeach()

add_library(${PROJECT_NAME} SHARED ${TRUEBLOOD_PLUGIN_SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_BINARY_DIR}/generated"
)

target_precompile_headers(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/PCH.h")

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE
        /W4 /WX /permissive- /Zc:preprocessor /Zc:__cplusplus /utf-8 /EHsc
        /external:anglebrackets /external:W0
        $<$<CONFIG:Release>:/Zi>)
    target_link_options(${PROJECT_NAME} PRIVATE
        $<$<CONFIG:Release>:/DEBUG /OPT:REF /OPT:ICF>)
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE
    TrueBloodCore
    CommonLibSSE::CommonLibSSE
)

if(BUILD_SKYRIM_SE)
    target_compile_definitions(${PROJECT_NAME} PRIVATE ENABLE_SKYRIM_SE=1)
endif()
if(BUILD_SKYRIM_AE)
    target_compile_definitions(${PROJECT_NAME} PRIVATE ENABLE_SKYRIM_AE=1)
endif()
if(BUILD_SKYRIM_VR)
    target_compile_definitions(${PROJECT_NAME} PRIVATE ENABLE_SKYRIM_VR=1)
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
    OUTPUT_NAME "TrueBloodDovahkiin"
    PREFIX ""
    SUFFIX ".dll"
)

find_package(Python3 COMPONENTS Interpreter QUIET)
set(TRUEBLOOD_ESL_OUTPUT "${CMAKE_CURRENT_SOURCE_DIR}/skyrim/Data/TrueBloodDovahkiin.esl")
if(Python3_Interpreter_FOUND)
    add_custom_command(
        OUTPUT "${TRUEBLOOD_ESL_OUTPUT}"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/Build-TrueBloodEsl.py"
        DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/scripts/Build-TrueBloodEsl.py"
        COMMENT "[TrueBloodDovahkiin] Building and verifying TrueBloodDovahkiin.esl"
        VERBATIM
    )
    add_custom_target(TrueBloodEslPlugin ALL DEPENDS "${TRUEBLOOD_ESL_OUTPUT}")
    add_dependencies(${PROJECT_NAME} TrueBloodEslPlugin)
endif()

# Stage deployable Data/SKSE/Plugins layout on every successful link
set(TRUEBLOOD_STAGE_PLUGINS "${CMAKE_CURRENT_SOURCE_DIR}/skyrim/Data/SKSE/Plugins")
set(TRUEBLOOD_STAGE_DATA "${TRUEBLOOD_STAGE_PLUGINS}/TrueBloodDovahkiin")

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${TRUEBLOOD_STAGE_PLUGINS}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${TRUEBLOOD_STAGE_DATA}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:${PROJECT_NAME}>"
        "${TRUEBLOOD_STAGE_PLUGINS}/TrueBloodDovahkiin.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/config/TrueBloodDovahkiin.ini"
        "${TRUEBLOOD_STAGE_PLUGINS}/TrueBloodDovahkiin.ini"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/config/DragonbornProfile.json"
        "${TRUEBLOOD_STAGE_DATA}/DragonbornProfile.json"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/config/CampaignGraph.json"
        "${TRUEBLOOD_STAGE_DATA}/CampaignGraph.json"
    COMMENT "[TrueBloodDovahkiin] Staged DLL and configs in skyrim/Data/SKSE/Plugins/"
    VERBATIM
)

message(STATUS "[TrueBloodDovahkiin] Configured - CommonLibSSE-NG linked, SE=${BUILD_SKYRIM_SE} AE=${BUILD_SKYRIM_AE} VR=${BUILD_SKYRIM_VR}")
