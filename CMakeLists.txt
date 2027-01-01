cmake_minimum_required(VERSION 3.21)
project(UdkExpander LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# For PluginManifest.hpp. The release workflow sets it to the tag.
set(PLUGIN_VERSION "0.0.0-dev" CACHE STRING "Version of the plugin")
set(CMAKE_AUTOMOC ON)

# More modules go here and in target_link_libraries
find_package(Qt6 REQUIRED COMPONENTS Core Gui Network Widgets)

add_library(UdkExpander MODULE
    include/EngineIni.hpp
    include/icons.hpp
    include/IniText.hpp
    include/PluginManifest.hpp
    include/ProcessCheck.hpp
    include/RLMMInterface.hpp
    include/ScriptRepository.hpp
    include/ToolkitPaths.hpp
    include/ToolScripts.hpp
    include/UdkBuild.hpp
    include/UdkConfig.hpp
    include/UdkExpander.hpp
    include/UdkExpanderWidget.hpp
    include/UdkFolder.hpp
    src/EngineIni.cpp
    src/icons.cpp
    src/IniText.cpp
    src/ProcessCheck.cpp
    src/ScriptRepository.cpp
    src/ToolScripts.cpp
    src/UdkBuild.cpp
    src/UdkConfig.cpp
    src/UdkExpander.cpp
    src/UdkExpanderWidget.cpp
    src/UdkFolder.cpp
)
target_include_directories(UdkExpander PRIVATE include)
target_compile_definitions(UdkExpander PRIVATE PLUGIN_VERSION="${PLUGIN_VERSION}")
target_link_libraries(UdkExpander PRIVATE Qt6::Core Qt6::Gui Qt6::Network Qt6::Widgets)

install(TARGETS UdkExpander DESTINATION .)
