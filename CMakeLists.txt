cmake_minimum_required(VERSION 3.21)
project(UdkExpander LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# For PluginManifest.hpp. The release workflow sets it to the tag.
set(PLUGIN_VERSION "0.0.0-dev" CACHE STRING "Version of the plugin")
set(CMAKE_AUTOMOC ON)

# More modules, such as Network, go here and in target_link_libraries
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

add_library(UdkExpander MODULE
    include/EngineIni.hpp
    include/icons.hpp
    include/PluginManifest.hpp
    include/RLMMInterface.hpp
    include/ToolScripts.hpp
    include/UdkBuild.hpp
    include/UdkExpander.hpp
    include/UdkExpanderWidget.hpp
    include/UdkFolder.hpp
    src/EngineIni.cpp
    src/icons.cpp
    src/ToolScripts.cpp
    src/UdkBuild.cpp
    src/UdkExpander.cpp
    src/UdkExpanderWidget.cpp
    src/UdkFolder.cpp
)
target_include_directories(UdkExpander PRIVATE include)
target_compile_definitions(UdkExpander PRIVATE PLUGIN_VERSION="${PLUGIN_VERSION}")
target_link_libraries(UdkExpander PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets)

# The scripts stay text files next to the DLL, see ToolScripts.hpp
install(TARGETS UdkExpander DESTINATION .)
install(DIRECTORY scripts DESTINATION . FILES_MATCHING PATTERN "*.uc")
