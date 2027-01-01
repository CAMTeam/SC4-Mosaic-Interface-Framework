# SC4Mosaic.dll. Build with Visual Studio 2022, 32-bit (SimCity 4 is a 32-bit game):
#   cmake -S . -B build/dll -A Win32
#   cmake --build build/dll --config Release --target SC4Mosaic
cmake_minimum_required(VERSION 3.21)
project(SC4Mosaic LANGUAGES CXX)

if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "SimCity 4 is 32-bit: configure with Visual Studio and -A Win32")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(GZCOM ${CMAKE_SOURCE_DIR}/vendor/gzcom-dll/gzcom-dll)

set(MOSAIC_SOURCES
  src/MosaicDllDirector.cpp
  src/core/Log.cpp
  src/core/ModulePath.cpp
  src/core/Settings.cpp
  src/population/PopulationHistory.cpp
  src/population/PopulationModel.cpp
  src/population/PopulationPanel.cpp
  src/population/PopulationReader.cpp
)
set(GZCOM_SOURCES
  ${GZCOM}/src/cRZBaseString.cpp
  ${GZCOM}/src/cRZCOMDllDirector.cpp
  ${GZCOM}/src/StringResourceManager.cpp
)

add_library(SC4Mosaic SHARED ${MOSAIC_SOURCES} ${GZCOM_SOURCES} src/SC4Mosaic.def)
target_include_directories(SC4Mosaic PRIVATE src ${GZCOM}/include)
target_compile_definitions(SC4Mosaic PRIVATE WIN32 _WINDOWS NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_compile_options(SC4Mosaic PRIVATE /permissive- /utf-8)
# All warnings, as errors, for MOSAIC's own code; none for gzcom-dll, which is not changed here.
set_source_files_properties(${MOSAIC_SOURCES} PROPERTIES COMPILE_OPTIONS "/W4;/WX")
set_source_files_properties(${GZCOM_SOURCES} PROPERTIES COMPILE_OPTIONS /W0)
# Static runtime: players do not need to install the Visual C++ redistributable for this DLL.
set_property(TARGET SC4Mosaic PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# ImGui comes from SC4RenderServices.dll, which the player installs. It is built here only for its import library.
set(SC4RS_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(vendor/sc4-render-services EXCLUDE_FROM_ALL)
sc4rs_use_imgui(SC4Mosaic)
