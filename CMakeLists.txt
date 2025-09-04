cmake_minimum_required(VERSION 3.22)

project(MetronomeLinkApp
  VERSION 0.1.0
  LANGUAGES C CXX OBJC OBJCXX
)

# Toolchain (macOS)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)

# Make sure all these languages are actually enabled before pulling deps
enable_language(C)
enable_language(CXX)
enable_language(OBJC)
enable_language(OBJCXX)

# JUCE first (uses ObjC/ObjC++)
add_subdirectory(external/JUCE)

# Ableton Link (turn off extras)
set(LINK_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(LINK_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(LINK_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(LINK_INSTALL        OFF CACHE BOOL "" FORCE)
add_subdirectory(external/link)

# Discover whatever target name this Link revision exports
set(LINK_TARGET "")
foreach(cand IN ITEMS Ableton::Link ableton-link ableton::link Link abl_link Ableton_Link AbletonLink)
  if (TARGET ${cand})
    set(LINK_TARGET ${cand})
    break()
  endif()
endforeach()

if (NOT LINK_TARGET)
  get_directory_property(_link_targets DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/external/link PROPERTY BUILDSYSTEM_TARGETS)
  message(STATUS "Link directory created targets: ${_link_targets}")
  message(FATAL_ERROR "Ableton Link CMake target not found after add_subdirectory(external/link). "
                      "Run: git submodule update --init --recursive")
endif()

# App target
juce_add_gui_app(MetronomeLink
  COMPANY_NAME "p1an0guy"
  BUNDLE_ID    com.p1an0guy.metronome.linkapp
  PRODUCT_NAME "Metronome Link"
)

juce_generate_juce_header(MetronomeLink)

target_sources(MetronomeLink PRIVATE
  source/Main.cpp
  source/MainComponent.h
  source/MainComponent.cpp
  # source/LinkEngine.h
  # source/LinkEngine.cpp
  source/AudioEngine.h
  source/AudioEngine.cpp
)

target_compile_definitions(MetronomeLink PRIVATE
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
)
# Headers some Link builds expect on consumers
target_include_directories(MetronomeLink PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/external/link/include
  ${CMAKE_CURRENT_SOURCE_DIR}/external/link/modules/asio-standalone/asio/include
)

target_link_libraries(MetronomeLink PRIVATE
  juce::juce_gui_extra
  juce::juce_audio_utils
  juce::juce_dsp
  ${LINK_TARGET}
)
