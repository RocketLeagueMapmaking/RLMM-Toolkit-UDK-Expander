# UDK Expander

A plugin for [RLMM Toolkit](https://github.com/RocketLeagueMapmaking/RLMM-Toolkit) that adds tools to UDK's editor.

## Usage

Select the UDK installation folder, which contains `Binaries`, `Development` and `UDKGame`. By default, it is the folder used
by the Dummy Classes plugin.

## Code

- `src/UdkExpanderWidget.cpp`: the tab.
- `src/UdkFolder.cpp`: checks the UDK installation.
- `include/PluginManifest.hpp`: the plugin's name, author and other metadata. The version is set by the build from the
  release tag.
- `src/UdkExpander.cpp`: the plugin interface loaded by the toolkit.

`RLMMInterface.hpp` must not be modified. It must match the version in RLMM Toolkit.

## Build

With Docker in Windows containers mode, in PowerShell:

```powershell
# Once, or when the Dockerfile changes (downloads several GB)
docker build -t rlmm-plugin-build -m 4g docker

# Every build
docker run --rm -m 4g -v "${PWD}:C:\src" rlmm-plugin-build
```

Copy the DLL from `dist` to a `plugins` folder next to `RLMMToolkit.exe`, and start the toolkit.

Without Docker, you need CMake 4.2, Visual Studio 2026's C++ tools and Qt. Set `CMAKE_PREFIX_PATH`
to your Qt folder, such as `C:\Qt\6.10.2\msvc2022_64`, and run:

```powershell
cmake -B build
cmake --build build --config Release
cmake --install build --config Release --prefix dist
```

Qt refuses to load a plugin that was built with a newer minor version than the toolkit, which uses
6.10. It also refuses a debug plugin in a release toolkit.

## Release

Push a tag such as `1.0.0`. GitHub Actions builds the plugin and attaches a zip to a new release.
In the toolkit, the Plugins tab can then add the plugin by the address of its GitHub repository.
