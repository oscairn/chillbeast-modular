# Modular: chillbeast's patchable instrument engine (upstream/, unchanged) as a CLAP plugin. Its engine and patch code use
# JUCE, so it links JUCE's core, audio-basics and data-structures modules, downloaded at the version below.
cmake_minimum_required(VERSION 3.22)
project(oscairn_modular VERSION 0.1.1 LANGUAGES C CXX)
if(APPLE)
    enable_language(OBJCXX) # JUCE's
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

add_library(clap_headers INTERFACE)
target_include_directories(clap_headers INTERFACE third_party/clap/include)

# The wrapper, the upstream engine and JUCE, for the plugin and the docs test.
set(upstream_sources upstream/modular/mt_modular_engine.cpp upstream/modular/mt_modular_modules.cpp upstream/modular/mt_modular_patch.cpp)
# The upstream files expect KICK's module headers to be included already.
if(MSVC)
    set_source_files_properties(${upstream_sources} PROPERTIES COMPILE_OPTIONS "/FI${CMAKE_CURRENT_SOURCE_DIR}/src/prefix.h;/w")
else()
    set_source_files_properties(${upstream_sources} PROPERTIES COMPILE_OPTIONS "-include;${CMAKE_CURRENT_SOURCE_DIR}/src/prefix.h;-w")
endif()
function(modular_engine target)
    target_sources(${target} PRIVATE src/compat.cpp ${upstream_sources})
    target_link_libraries(${target} PRIVATE clap_headers juce::juce_core juce::juce_audio_basics juce::juce_data_structures)
    target_compile_definitions(${target} PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 JUCE_STANDALONE_APPLICATION=0
        JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0 JUCE_MODAL_LOOPS_PERMITTED=0 JUCE_DISPLAY_SPLASH_SCREEN=0
        $<$<BOOL:${MSVC}>:_USE_MATH_DEFINES NOMINMAX>)
endfunction()

add_library(oscairn_modular MODULE src/modular.cpp)
modular_engine(oscairn_modular)
if(NOT MSVC)
    target_compile_options(oscairn_modular PRIVATE -Wall -Wextra)
endif()
set_target_properties(oscairn_modular PROPERTIES PREFIX "" SUFFIX ".clap" OUTPUT_NAME oscairn-modular
    CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
install(TARGETS oscairn_modular LIBRARY DESTINATION lib/clap)

enable_testing()
add_executable(modular-tests tests/modular.cpp)
target_link_libraries(modular-tests PRIVATE clap_headers ${CMAKE_DL_LIBS})
if(NOT MSVC)
    target_compile_options(modular-tests PRIVATE -Wall -Wextra)
endif()
add_test(NAME modular COMMAND modular-tests $<TARGET_FILE:oscairn_modular>)
set_tests_properties(modular PROPERTIES TIMEOUT 60)

# docs/ agrees with the built plugin's parameters and presets and with the engine's modules.
add_executable(docs-tests tests/docs.cpp)
modular_engine(docs-tests)
target_link_libraries(docs-tests PRIVATE ${CMAKE_DL_LIBS})
add_test(NAME docs COMMAND docs-tests $<TARGET_FILE:oscairn_modular> ${CMAKE_CURRENT_SOURCE_DIR}/docs)

# The license files a release carries are the ones of the JUCE it links.
foreach(pair LICENSE.md=LICENSE.md JUCE.spdx.json=JUCE.spdx.json zlib-LICENSE=modules/juce_core/zip/zlib/LICENSE)
    string(REPLACE "=" ";" pair ${pair})
    list(GET pair 0 ours)
    list(GET pair 1 theirs)
    add_test(NAME juce-${ours} COMMAND ${CMAKE_COMMAND} -E compare_files ${CMAKE_CURRENT_SOURCE_DIR}/third_party/juce/${ours} ${JUCE_SOURCE_DIR}/${theirs})
endforeach()
