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
  src/budget/BudgetFeature.cpp
  src/budget/BudgetModel.cpp
  src/budget/BudgetPanel.cpp
  src/budget/BudgetReader.cpp
  src/budget/DealReader.cpp
  src/budget/DepartmentReader.cpp
  src/catalogue/CatalogueFeature.cpp
  src/catalogue/CatalogueModel.cpp
  src/catalogue/CataloguePanel.cpp
  src/catalogue/CatalogueReader.cpp
  src/catalogue/Exemplar.cpp
  src/catalogue/IconTextures.cpp
  src/catalogue/Submenus.cpp
  src/city/BudgetLinks.cpp
  src/city/CityBar.cpp
  src/city/CityFeature.cpp
  src/city/GameInterface.cpp
  src/city/Places.cpp
  src/city/StatusModel.cpp
  src/city/StatusReader.cpp
  src/city/Tools.cpp
  src/core/BeforeDrawing.cpp
  src/core/BufferPixels.cpp
  src/core/Locale.cpp
  src/core/Log.cpp
  src/core/ModulePath.cpp
  src/core/Settings.cpp
  src/core/Taskbar.cpp
  src/core/ThemeFile.cpp
  src/core/Ui.cpp
  src/dataviews/DataViewFeature.cpp
  src/dataviews/DataViewModel.cpp
  src/dataviews/DataViewPanel.cpp
  src/dataviews/DataViewReader.cpp
  src/dialogs/DialogFeature.cpp
  src/dialogs/DialogModel.cpp
  src/dialogs/DialogPanel.cpp
  src/dialogs/DialogPictures.cpp
  src/dialogs/DialogReader.cpp
  src/icons/IconSet.cpp
  src/map/MapFeature.cpp
  src/map/MapModel.cpp
  src/map/MapPanel.cpp
  src/population/GameHistory.cpp
  src/population/PopulationFeature.cpp
  src/population/PopulationHistory.cpp
  src/population/PopulationModel.cpp
  src/population/PopulationPanel.cpp
  src/population/PopulationReader.cpp
  src/region/RegionFeature.cpp
  src/region/RegionInterface.cpp
  src/region/RegionPanel.cpp
  src/statistics/StatisticsFeature.cpp
  src/statistics/StatisticsModel.cpp
  src/statistics/StatisticsPanel.cpp
  src/statistics/StatisticsReader.cpp
  src/themes/ThemeFeature.cpp
  src/themes/ThemeList.cpp
  src/themes/ThemePanel.cpp
  src/themes/ThemeReader.cpp
)
set(GZCOM_SOURCES
  ${GZCOM}/src/cRZBaseString.cpp
  ${GZCOM}/src/cRZCOMDllDirector.cpp
  ${GZCOM}/src/cRZMessage2.cpp
  ${GZCOM}/src/cRZBaseVariant.cpp
  ${GZCOM}/src/cRZMessage2Standard.cpp
  ${GZCOM}/src/SC4String.cpp
  ${GZCOM}/src/SCPropertyUtil.cpp
  ${GZCOM}/src/STLPORTCharString.cpp
  ${GZCOM}/src/StringResourceManager.cpp
)

# The icons go into the DLL as text.
find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
file(GLOB MOSAIC_ICONS CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/icons/*.svg)
set(ICON_SOURCE ${CMAKE_BINARY_DIR}/IconFiles.cpp)
add_custom_command(OUTPUT ${ICON_SOURCE}
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/embed_icons.py ${CMAKE_SOURCE_DIR}/icons ${ICON_SOURCE}
  DEPENDS ${MOSAIC_ICONS} ${CMAKE_SOURCE_DIR}/tools/embed_icons.py
  VERBATIM)

add_library(SC4Mosaic SHARED ${MOSAIC_SOURCES} ${GZCOM_SOURCES}
  ${ICON_SOURCE} src/icons/NanoSvg.cpp src/SC4Mosaic.def)
target_include_directories(SC4Mosaic PRIVATE src)
target_include_directories(SC4Mosaic SYSTEM PRIVATE ${GZCOM}/include vendor/nanosvg/src)   # without their warnings
target_compile_definitions(SC4Mosaic PRIVATE WIN32 _WINDOWS NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_compile_options(SC4Mosaic PRIVATE /permissive- /utf-8)
# All warnings, as errors, for MOSAIC's own code; none for gzcom-dll and NanoSVG, which are not changed here.
set_source_files_properties(${MOSAIC_SOURCES} PROPERTIES COMPILE_OPTIONS "/W4;/WX")
set_source_files_properties(${GZCOM_SOURCES} src/icons/NanoSvg.cpp PROPERTIES COMPILE_OPTIONS /W0)
# Static runtime: players do not need to install the Visual C++ redistributable for this DLL.
set_property(TARGET SC4Mosaic PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# ImGui comes from SC4RenderServices.dll, which the player installs. It is built here only for its import library.
set(SC4RS_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(vendor/sc4-render-services EXCLUDE_FROM_ALL)
# No warnings of these libraries, which are not changed here: the build log stays readable.
foreach(LIBRARY SC4RenderServices sc4rs_terrain_paint gzcom_dll spdlog)
  target_compile_options(${LIBRARY} PRIVATE /W0)
endforeach()
sc4rs_use_imgui(SC4Mosaic)
