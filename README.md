# UDK Expander

A plugin for [RLMM Toolkit](https://github.com/RocketLeagueMapmaking/RLMM-Toolkit) that adds tools to UDK's editor.

## Usage

1. Select the UDK installation folder, which contains `Binaries`, `Development` and `UDKGame`. It is the
   **UDK File Path** on the toolkit's Home tab, so changing one also changes the other.
2. Close UDK, check the scripts to add, then click **Install**. Each script can be installed and uninstalled independently.
3. Click **Compile Scripts**, which runs `UDK.com make -auto`. Errors and warnings are written to the log
   (**File > View Log**).

### Scripts

The available scripts are in the [UnrealScript](https://github.com/RocketLeagueMapmaking/UnrealScript) repository. The plugin
checks it for changes when the tab is first opened, and when **Refresh** is clicked. Without an internet connection, the
previously downloaded scripts remain available.

| Status | Meaning |
|---|---|
| Not installed | The script is not in UDK |
| Installed | UDK has the current version |
| Different version | The repository has another version, or the script was modified in UDK. **Install** replaces it and creates a backup |

Scripts in UDK's `RLMMEditor` package that are not in the repository are listed as well, so that they can be uninstalled.

UDK's editor displays each script that extends `BrushBuilder` as a button below the brush tools on the left.

### Adding scripts

Push a `.uc` or `.us` file to the UnrealScript repository, in any folder. The plugin does not need a new release.

- The file must have the same name as its class. UDK only compiles `.uc` files, so `.us` files are renamed when they are
  downloaded.
- The `ToolTip` in `defaultproperties` is the description in the list.
- A script must not depend on another script, because each of them can be installed independently.

The scripts are downloaded to `%LOCALAPPDATA%\RLMMToolkit\UdkExpander\scripts` as text files, which **Open Folder** opens. This
folder always has the same scripts as the repository, so other files with the extension `.uc` are deleted from it.

### Changes to UDK

- The scripts are copied to a package of their own, `Development\Src\RLMMEditor`. UDK's own files and the Dummy Classes are not
  modified.
- `RLMMEditor` is added to `EditPackages` in `DefaultEngine.ini`, after all other packages. It is removed with the last script,
  because UDK cannot compile a package without scripts.
- `UDKGame\Script\RLMMEditor.u` is deleted, so that UDK compiles the package again.
- Scripts that differ from those in the repository and the previous `DefaultEngine.ini` are backed up to a new folder in
  `Development\UdkExpanderBackup`.

## Code

- `src/UdkExpanderWidget.cpp`: the tab.
- `src/ScriptRepository.cpp`: downloads the scripts from GitHub.
- `src/ToolScripts.cpp`: finds the downloaded scripts.
- `src/UdkFolder.cpp`: checks the UDK installation, and installs and uninstalls scripts.
- `src/EngineIni.cpp`: updates `DefaultEngine.ini`.
- `src/UdkBuild.cpp`: compiles UDK's scripts and parses the output.
- `include/ToolkitPaths.hpp`: the folders that all plugins share with the toolkit.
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
