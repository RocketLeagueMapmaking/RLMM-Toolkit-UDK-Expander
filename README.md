# UDK Expander

A plugin for [RLMM Toolkit](https://github.com/RocketLeagueMapmaking/RLMM-Toolkit) that adds tools to UDK's editor.

## Usage

1. Select the UDK installation folder, which contains `Binaries`, `Development` and `UDKGame`. By default, it is the folder
   used by the Dummy Classes plugin.
2. Close UDK, check the scripts to add, then click **Install**. Each script can be installed and uninstalled independently.
3. Click **Compile Scripts**, which runs `UDK.com make -auto`. Errors and warnings are written to the log
   (**File > View Log**).

### Scripts

| Script | Purpose |
|---|---|
| `RLMMAssignMaterials` | Stores the materials of all placed meshes in the map. Click it before saving the map, and again after placing more meshes. Materials that were selected manually are retained |

UDK's editor displays each of these scripts as a button below the brush tools on the left.

### Adding scripts

The scripts are text files in the `scripts` folder next to the plugin's DLL, which **Open Folder** opens. Each `.uc` file in it
is listed in the tab, with its `ToolTip` as the description. A script must have the same name as its class, and must not depend
on another script.

The toolkit deletes this folder when it updates the plugin. To add a script permanently, add it to `scripts` in this
repository.

### Changes to UDK

- The scripts are copied to a package of their own, `Development\Src\RLMMEditor`. UDK's own files and the Dummy Classes are not
  modified.
- `RLMMEditor` is added to `EditPackages` in `DefaultEngine.ini`, after all other packages. It is removed with the last script,
  because UDK cannot compile a package without scripts.
- `UDKGame\Script\RLMMEditor.u` is deleted, so that UDK compiles the package again.
- Scripts that differ from the plugin's and the previous `DefaultEngine.ini` are backed up to a new folder in
  `Development\UdkExpanderBackup`.

## Code

- `src/UdkExpanderWidget.cpp`: the tab.
- `scripts`: the UnrealScript tools.
- `src/ToolScripts.cpp`: finds the scripts next to the DLL.
- `src/UdkFolder.cpp`: checks the UDK installation, and installs and uninstalls scripts.
- `src/EngineIni.cpp`: updates `DefaultEngine.ini`.
- `src/UdkBuild.cpp`: compiles UDK's scripts and parses the output.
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

Copy the content of `dist`, the DLL and the `scripts` folder, to a `plugins` folder next to `RLMMToolkit.exe`, and start the
toolkit. The Plugins tab can only add the plugin from a zip of both, not from the DLL alone.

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
