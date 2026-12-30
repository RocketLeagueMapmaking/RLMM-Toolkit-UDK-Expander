# escape=`

# Build environment for RLMM Toolkit plugins, matching .github/workflows/release.yml.
# The image holds only the tools. The repo is mounted at C:\src when the container runs,
# and the finished plugin is written to its dist folder. See README.md for the commands.
#
# Everything before CMake is the same as in RLMM Toolkit's Dockerfile, so Docker can reuse it.

# ltsc2022 runs on any Windows 11 host. ltsc2025 needs Windows 11 24H2 or later.
ARG WINDOWS=ltsc2022
FROM mcr.microsoft.com/dotnet/framework/runtime:4.8.1-windowsservercore-${WINDOWS}

SHELL ["cmd", "/S", "/C"]

# Qt's tools and Python need the Visual C++ runtime. Exit code 3010 means "reboot required".
RUN curl -fSL -o C:\setup.exe https://aka.ms/vc14/vc_redist.x64.exe `
 && powershell -NoProfile -Command "$p = Start-Process C:\setup.exe '/install /quiet /norestart' -Wait -PassThru; if ($p.ExitCode -notin 0, 3010) { exit $p.ExitCode }" `
 && del C:\setup.exe

# Visual Studio 2026 Build Tools: MSBuild, the v145 toolset and the Windows SDK.
RUN curl -fSL -o C:\setup.exe https://aka.ms/vs/18/stable/vs_buildtools.exe `
 && powershell -NoProfile -Command "$p = Start-Process C:\setup.exe '--quiet --wait --norestart --nocache --installPath C:\BuildTools --add Microsoft.VisualStudio.Workload.VCTools --add Microsoft.VisualStudio.Component.VC.Tools.x86.x64 --add Microsoft.VisualStudio.Component.Windows11SDK.26100' -Wait -PassThru; if ($p.ExitCode -notin 0, 3010) { exit $p.ExitCode }" `
 && del C:\setup.exe

# Qt, from the same source as install-qt-action in CI. Python is only needed for this step.
# aqtinstall 3.3.0 cannot install Qt 6.11 or later on Windows.
ARG QT_VERSION=6.10.2
RUN curl -fSL -o C:\python.zip https://www.nuget.org/api/v2/package/python/3.13.17 `
 && mkdir C:\python `
 && tar -xf C:\python.zip -C C:\python `
 && C:\python\tools\python.exe -m pip install --no-cache-dir aqtinstall==3.3.0 `
 && C:\python\tools\python.exe -m aqt install-qt --outputdir C:\Qt windows desktop %QT_VERSION% win64_msvc2022_64 `
 && rmdir /s /q C:\python `
 && del C:\python.zip

ENV QT_ROOT_DIR=C:\Qt\${QT_VERSION}\msvc2022_64
RUN setx /M PATH "%PATH%;C:\BuildTools\MSBuild\Current\Bin;%QT_ROOT_DIR%\bin"

# The same version as in GitHub's runner image. Visual Studio 2026 needs at least 4.2.
ARG CMAKE_VERSION=4.4.3
RUN curl -fSL -o C:\cmake.zip https://github.com/Kitware/CMake/releases/download/v%CMAKE_VERSION%/cmake-%CMAKE_VERSION%-windows-x86_64.zip `
 && mkdir C:\cmake `
 && tar -xf C:\cmake.zip -C C:\cmake --strip-components 1 `
 && del C:\cmake.zip `
 && setx /M PATH "%PATH%;C:\cmake\bin"

ENV CMAKE_PREFIX_PATH=${QT_ROOT_DIR}

# MSVC's linker appends this to its options. Without it, the linker runs rc.exe to embed a manifest,
# which fails in the container with LNK1327. Plugins do not need a manifest.
ENV _LINK_=/MANIFEST:NO

# Builds in a copy inside the container, because writing MSVC's .pdb files can fail on mounted
# folders. Robocopy's codes below 8 are successes.
WORKDIR C:\plugin
CMD robocopy C:\src C:\plugin /MIR /XD .git build dist /NFL /NDL /NJH /NJS `
  & (if errorlevel 8 exit 1) `
  & cmake -B build `
 && cmake --build build --config Release --parallel `
 && cmake --install build --config Release --prefix C:\src\dist
