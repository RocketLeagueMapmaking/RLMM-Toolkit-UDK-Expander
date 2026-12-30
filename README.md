# Example Plugin

A starting point for plugins for [RLMM Toolkit](https://github.com/RocketLeagueMapmaking/RLMM-Toolkit).
It does nothing useful, but it has short examples of things that plugins often need:

- a button
- a setting that is remembered
- choosing a file
- the path of Rocket League, which users set on the toolkit's Home tab
- work in the background
- icons on buttons
- writing to the log

They are all in `ExamplePluginWidget.cpp`. `PluginManifest.hpp` has the plugin's name, author and so on, and
`ExamplePlugin.cpp` is what the toolkit loads.

## Create your repository

1. Click **Use this template** at the top of this page on GitHub, then **Create a new repository**.
2. Choose an owner, and give the repository the name of your plugin.
3. Make it public. The toolkit cannot see the releases of private repositories.
4. Click **Create repository from template**, and clone your new repository:

   ```bash
   git clone https://github.com/your-name/your-plugin
   ```

## Make it yours

1. Rename everything. In Git Bash, with your plugin's name in the first line (letters and digits only):

   ```bash
   NAME=MyPlugin
   git ls-files | grep ExamplePlugin | while read -r f; do git mv "$f" "${f//ExamplePlugin/$NAME}"; done
   git grep -l ExamplePlugin | xargs sed -b -i "s/ExamplePlugin/$NAME/g"
   ```

2. Fill in `include/PluginManifest.hpp`. The version is not up to you: the build takes it from the release's tag.
3. Replace the examples and this file.

Do not change `RLMMInterface.hpp`. It has to match the one in RLMM Toolkit.

## How the toolkit runs a plugin

| Step | What the plugin does |
|---|---|
| The plugin is created | Nothing yet, because the toolkit may still turn it away |
| `manifest()` | Returns what is in `PluginManifest.hpp`. The toolkit disables plugins with the ID of another one, and those that need a newer toolkit |
| `start()` | Creates the content of its tab |
| `tabOpened()` | Optional: looks for changes, every time the user opens the tab |
| `stop()` | Ends its threads and deletes the content of its tab, before it is uninstalled or reloaded, or the toolkit closes |

All of them are called on the UI thread, so anything slow in them freezes the toolkit.

## Look

The toolkit styles the standard Qt widgets of all plugins, so yours looks right without any work:

- Put related widgets in a `QGroupBox`. It becomes a card with a title.
- Call `setDefault(true)` on the main button to make it green.
- Use the toolkit's [icons](https://oclero.github.io/qlementine-icons) with `toolkitIcon("action/trash")`
  from `ExamplePluginWidget.cpp`. They get the right color in both themes, and need no files in your plugin.
- Leave out colors and style sheets. They replace the toolkit's look instead of adding to it.

## Log

The toolkit has one log for itself and all plugins, which **File > View Log** shows while it is written.
Use Qt's own logging with a category for your plugin, from any thread. There is nothing to set up:

```cpp
Q_LOGGING_CATEGORY(pluginLog, PluginManifest::ID)

qCInfo(pluginLog) << "Imported" << count << "meshes";
qCWarning(pluginLog) << "Skipped a mesh without materials:" << name;
```

Log events and errors, not every step. `qCDebug` is for those: it is not in the log, but you see it in
the debugger.

The log is `%LOCALAPPDATA%\RLMMToolkit\output.log`, and `output_prev.log` is the one of the previous session.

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
In the toolkit, the Plugins tab can then add the plugin by the address of its GitHub repository,
and offers an update whenever there is a release with a higher version.
