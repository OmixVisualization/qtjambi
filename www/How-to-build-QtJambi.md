# How To Build QtJambi From Sources

If you just want to use QtJambi for your application development you can skip these instructions 
and simply use the provided binaries from the [list of modules](Modules.md).
Make yourself familiar with [developing applications with QtJambi](First-Steps-With-QtJambi.md).

The following instructions let you build the entire QtJambi library framework from source code.
Therefore, download [QtJambi source code from Github](https://github.com/OmixVisualization/qtjambi/).

## Requirements
* [Apache Ant](https://ant.apache.org/) (min. 1.10.x)
* Java Development Kit (e.g. [OpenJDK](https://adoptium.net/), Java 11 or higher, tested with Java 25)
* Qt 6.x (using the Qt Online Installer)
* Minimum required Qt modules: QtCore, QtQml, QtNetwork, QtConcurrent and QtXml
* CMake and Ninja (by default taken from the Qt installer's components *CMake* and *Ninja* in `<Qt>/Tools`, otherwise from `PATH`)
* C++ compiler (Gcc, Clang, MSVC2022, MinGW or LLVM-MinGW of the Qt installer)
* XCode command line tools (macOS only)

When building for Android all required SDK and NDK components are downloaded automatically.
The NDK is the one the Qt kit for Android has been built with (e.g. r26b for Qt 6.8, r30 for Qt 6.12).
QtJambi build system has been tested on Linux (Ubuntu x64 and arm64, OpenSUSE x64, Fedora x64), Windows (MSVC2022, MinGW and LLVM-MinGW for x64, MSVC2022 for arm64), macOS (arm64 and x64) and FreeBSD (x64).

## Building QtJambi

If you don't need the entire set of Qt modules available in Java edit property `qtjambi.skipped.modules` in `build.properties` and exclude Qt modules you don't need.
This saves compilation time. Although QtJambi build process requires the availability of QtQml, QtNetwork, QtConcurrent and QtXml, you can skip them from being generated as QtJambi module.

On Windows the build finds Visual Studio by itself; you can also start from the Visual Studio command prompt for x64 architecture.
On Linux, macOS or if you intend to use MinGW instead of MSVC open a plain terminal.

Change to directory of your QtJambi clone.

Add Apache Ant to your `PATH` variable for easy access:

`> set PATH=<path to..>\apache-ant\bin;%PATH%`

If the command line does not find the program `java` by default or if you intend to use specific Java installation add this variable:

`> set JAVA_HOME_TARGET=path to your java jdk`

Start the build process by following command:

`> ant all`

(This step may take several hours.)

QtJambi's build process will automatically detect installed Qt:

* On Windows it expects Qt to be installed in `C:\Qt` (otherwise it looks for the installation of the Qt MaintenanceTool, Qt Creator or `PATH`).

* On Linux and macOS it searches for Qt installation in `/opt/Qt`.

* On macOS it additionally searches in `/Library/Qt` and `/System/Qt`.

If Qt has not been found at these locations the build process searches in the user's home directory and in QtJambi's parent directory for Qt installation.

If a Qt installation has been found the build process starts building QtJambi for all Qt versions available.

If no Qt installation has been found the build process tries to detect `qmake` executable (on Linux additionally `qmake6`/`qmake-qt6`), e.g. of a Qt installed by the system's package manager.

A Qt 6 kit of the Qt installer is described by its own files (`lib/cmake/Qt6/QtInstallPaths.cmake`, `mkspecs/qconfig.pri`, `modules/*.json`); it does not need a working `qmake`.
Other Qt installations (Qt of a Linux distribution or Homebrew) are queried by `qmake -query`.
The native libraries are built with CMake and Ninja by default (`-Dqtjambi.buildsystem=qmake` builds them with qmake and make).

The generated QtJambi version is based upon the Qt version linked against. Be aware that the patch version number (third) is not necessarily the same for Qt and QtJambi.

Finally, find all Java libraries in directory `<qtjambiversion>/deployment` and native bundles in `<qtjambiversion>/deployment/native`. Additionally, the platform-dependent libraries can be found in `<qtjambiversion>/deployment/platforms`.

### Additional Options

You can call ant with additional properties as listed below. Therefore use the `-D` command line argument: `ant -Dkey=value all`.

* `qt` - specify comma-separated Qt versions to be used, e.g. `-Dqt="6.8,6.10,6.11,6.12"`.
* `qtbase` - specify Qt installer's base directory, e.g. `-Dqtbase=/var/Qt`. Can be combined with `qt`.
* `qtdir` - specify Qt version and platform directory, e.g. `-Dqtdir=/var/Qt/6.12.1/macos`. This option allows multiple directories separated by path separator. (If this option is specified `qt` and `qtbase` have no effect.)
* `qmake` - specify a path to a `qmake` program to be used for building QtJambi. (If this option is specified `qt`, `qtbase` and `qtdir` have no effect.)
* `platform` - the configurations to build and test, see [Platforms](#platforms). Default: the configuration of the running machine.

All these properties could also be placed in `build.properties` file.

Alternatively, ant reads following environment variables:

* `QTVERSIONS` - may specify comma-separated Qt versions to be used
* `QTBASE` - may specify Qt installer's base directory
* `QTDIR` - may specify Qt version and platform directory
* `ANDROID_NDK`, `ANDROID_NDK_ROOT` or `ANDROID_NDK_HOME` - path to an installed Android NDK (instead of the downloaded one)

### Unit Tests

Optionally, you could create and run unit tests:

`> ant run`

`run` runs the release tests, `debug` the debug tests and `run.all` both.
Find unit test results in directory `TestResults`.
The settings of the test runs (test hosts, Android emulators, timeouts) are described in `tests.properties`.

### Platforms

With `-Dplatform` you select the configurations to build (and test) in one run, e.g.

`> ant -Dqt=6.12 -Dplatform=windows-x64,android all`

* Configurations: `windows-x64`, `windows-arm64`, `windows-mingw-x64`, `windows-llvm-mingw-x64`, `linux-x64`, `linux-arm64`, `macos`, `android-arm64`, `android-arm`, `android-x64`, `android-x86`
* Groups: `windows`, `linux`, `android`, `macos`, `native` (this machine's configuration) and `all`
* Shortcuts: `android64` (android-arm64, android-x64), `android32` (android-arm, android-x86), `windows64` (windows-x64, windows-mingw-x64, windows-llvm-mingw-x64), `msvc` (windows-x64, windows-arm64), `mingw` (windows-mingw-x64, windows-llvm-mingw-x64)
* Patterns with `*` and `?`, e.g. `*-x64`, `android-*` or `windows-*mingw*` (a pattern matching no configuration is an error)
* Exclusions with `no-`, e.g. `-Dplatform=all,no-windows-mingw-x64` or `-Dplatform=android,no-*-x86`
* `macos` is always built universally (arm64 and x64); `macos-arm64` or `macos-x64` select macos and test only that architecture.

Each target of the command line runs over all selected configurations: `ant -Dplatform=all all run` first builds all configurations, then tests them.
Android kits and the Android NDK and SDK are found or downloaded automatically.

### Cross-Compilation

Configurations the running machine cannot build natively are built on a *host*: Linux in WSL or on a remote machine, macOS on a Mac reachable via ssh.
The settings of the hosts belong to the optional file `platform.properties` next to `build.properties` (not under version control, as it describes one machine).Its keys have the form `<name>@<spec>`, optionally with Qt versions (`<name>@<spec>[6.12]`), e.g. for Linux arm64 built in WSL against a sysroot:

```
host@linux-arm64=wsl:Ubuntu-22.04
qtdir@linux-arm64=/opt/Qt
qtkit@linux-arm64=gcc_64
sysroot@linux-arm64=/opt/aarch64-sysroot
```

The host Qt (`qtdir`/`qtkit`) provides the tools, the target Qt is taken from the sysroot (`<sysroot><qtdir>/<version>/gcc_arm64`, or `target.qtdir@<spec>`).
A Mac building `macos` for a Windows machine is given by `host@macos=ssh:<user>@<machine>`; ant mirrors the sources there and copies the native bundles back.
Then build with:

`> ant -Dqt=6.12 -Dplatform=linux-arm64,macos all`

`host@<spec>` and `test.host@<spec>` may list alternative hosts separated by `|`, `local` standing for this machine:

```
host@macos=ssh:mac1|ssh:mac2
host@windows-mingw-x64=ssh:winbuild|local
test.host@linux-arm64=wsl:Ubuntu-24.04|wsl:Ubuntu-22.04
```

At the start of a build the first reachable host is chosen (`host.timeout`: seconds to wait for an answer, default 10) and kept for the whole run, the log names the choice. If none is reachable, the first one is used and fails as a single host would.
An alternative host needs the same settings as the first one (Qt, toolchain, JDK); give them per machine, e.g. `qtdir(mac2)@macos=...`. With clusters a configuration whose host is down is built in the cluster of the host replacing it.

All available keys (hosts, paths, JDKs, toolchains, parallel jobs, clusters building several hosts in parallel) are described in `build.properties`.

Windows on arm64 is cross-compiled on a Windows x64 machine with MSVC (`-Dplatform=windows-arm64`); its tests run on an arm64 machine given as test host (see `tests.properties`).
