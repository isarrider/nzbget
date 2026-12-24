# Building NZBGet for Windows

NZBGet for Windows supports two build strategies:

1. **Strategy 1: Build All Dependencies from Source (Recommended)**
   CMake downloads and builds all dependencies (`OpenSSL`, `zlib`, `libxml2`, `Boost`, `par2-turbo`, `rapidyenc`) from source via **FetchContent** with static CRT (`/MT`). No package manager or pre-installed libraries required.
2. **Strategy 2: Fast Local Dev with System Libraries / vcpkg**
   Reuses pre-compiled static libraries from `vcpkg` or existing system installations, compiling only NZBGet and project-specific forks (`rapidyenc`, `par2-turbo`). Ideal for fast incremental iteration without waiting for OpenSSL compilation.

---

## 1. Prerequisites

### Required for all builds:
1. **MSVC C++ Build Tools / Visual Studio 2022**:
   - Install [Visual Studio 2022](https://visualstudio.microsoft.com/downloads/) (Community or Professional) or [Build Tools for Visual Studio 2022](https://visualstudio.microsoft.com/downloads/?q=build+tools).
   - In the Visual Studio Installer, select **Desktop development with C++** and ensure:
     - MSVC v143 - VS 2022 C++ x64/x86 build tools
     - Windows 10 or 11 SDK
2. **CMake**:
   - Version 3.25 or newer is recommended:
     ```powershell
     winget install Kitware.CMake
     # or: choco install cmake --installargs 'ADD_CMAKE_TO_PATH=System'
     ```
3. **Git**:
   - Required for cloning dependencies via FetchContent:
     ```powershell
     winget install Git.Git
     ```
4. **Ninja** (the generator used by all CMake presets):
   - Install [Ninja](https://ninja-build.org/) (it is also bundled with Visual Studio's CMake tools):
     ```powershell
     winget install Ninja-build.Ninja
     # or: choco install ninja
     ```
   - Ninja relies on the MSVC environment, so run all commands from a **Developer Command Prompt / Developer PowerShell for VS 2022** that matches the target architecture (or call `vcvarsall.bat x64|x86` first).
   - A different generator can still be selected with `-G` (e.g. `-G "Visual Studio 17 2022"`), but only Ninja is covered by CI.

### Required for Strategy 1 (Building OpenSSL from source):
OpenSSL 3.x uses its own Configure script on Windows, which requires Perl and an assembler:
1. **Perl**:
   - Install [Strawberry Perl](https://strawberryperl.com/):
     ```powershell
     winget install StrawberryPerl.StrawberryPerl
     # or: choco install strawberryperl
     ```
2. **NASM**:
   - Install [NASM](https://www.nasm.us/) (Netwide Assembler):
     ```powershell
     winget install NASM.NASM
     # or: choco install nasm
     ```
   - Make sure `nasm.exe` is in your `PATH` (typically `C:\Program Files\NASM`).

### Required for Strategy 2 (Using vcpkg):
1. [vcpkg](https://github.com/microsoft/vcpkg) installed and registered (`VCPKG_ROOT` environment variable or global integration).
2. Required static libraries:
   ```powershell
   vcpkg install openssl:x64-windows-static zlib:x64-windows-static libxml2:x64-windows-static boost-json:x64-windows-static boost-test:x64-windows-static
   ```

> **Note on Boost**: Boost 1.89 or newer is required. The source-build strategy below uses the pinned Boost 1.92 automatically; when using vcpkg, make sure its Boost port is at least 1.89.

---

## 2. Strategy 1: Build All Dependencies from Source (Recommended)

This strategy builds the entire dependency chain from source with identical compiler flags and static CRT (`/MT` in Release, `/MTd` in Debug). It is self-contained and produces reproducible builds matching the official release artifacts.

The target architecture is selected by the MSVC environment: open a **Developer Command Prompt for VS 2022** (x64 or x86 Native Tools) in the repository root. To ensure a fully reproducible build, the CI presets enable `BUILD_DEPS_FROM_SOURCE=ON`.

- **64-bit Release** (x64 Native Tools prompt):
  ```powershell
  cmake --preset ci-windows-x64
  cmake --build --preset ci-windows-x64
  ```
  Binary location: `build/ci-windows-x64/nzbget.exe`

- **64-bit Debug (with unit tests)**:
  ```powershell
  cmake --preset debug-tests -DBUILD_DEPS_FROM_SOURCE=ON
  cmake --build --preset debug-tests
  ctest --preset debug-tests --output-on-failure
  ```

- **32-bit (x86) Release** (x86 Native Tools prompt):
  ```powershell
  cmake --preset ci-windows-x86
  cmake --build --preset ci-windows-x86
  ```
  Binary location: `build/ci-windows-x86/nzbget.exe`

> **Note on Dependency Cache**:
> All FetchContent dependencies are built and cached under `build/<config>/deps`. On CI, this directory is cached across runs.

---

## 3. Strategy 2: Fast Local Dev with vcpkg / Pre-installed Libraries

To avoid building `OpenSSL`, `libxml2`, `zlib`, and `Boost` from source every time, use pre-built static libraries with `-DBUILD_DEPS_FROM_SOURCE=OFF`.

1. Install static dependencies with vcpkg:
   ```powershell
   vcpkg install `
     openssl:x64-windows-static `
     zlib:x64-windows-static `
     libxml2:x64-windows-static `
     boost-json:x64-windows-static `
     boost-test:x64-windows-static
   ```

2. Configure CMake with the vcpkg toolchain:
   ```powershell
   cmake --preset release `
     -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
     -DVCPKG_TARGET_TRIPLET=x64-windows-static `
     -DBUILD_DEPS_FROM_SOURCE=OFF

   cmake --build --preset release
   ```

CMake will locate `OpenSSL`, `ZLIB`, `LibXml2`, and `Boost` from vcpkg via `find_package()`, while still building project forks (`rapidyenc` and `par2-turbo`) from source via FetchContent.

### Developer Presets Behavior:
The standard developer presets (`debug`, `debug-tests`, `release`, `release-lto`) set `"BUILD_DEPS_FROM_SOURCE": "OFF"`.
- If vcpkg is integrated globally (`vcpkg integrate install`), running `cmake --preset release` automatically uses the vcpkg libraries.
- If no system libraries are detected, CMake **automatically falls back to FetchContent** and builds missing dependencies from source.

---

## 4. CMake Presets Reference

Defined in `CMakePresets.json`:

All presets use the **Ninja** generator (inherited from the hidden `base` preset).

#### Developer Presets (Daily Local Development)
Optimized for rapid local developer iteration (LTO disabled for fast linking, uses pre-installed libraries or falls back to FetchContent):

| Preset | Config | LTO | Tests | Dependencies | Description |
|---|---|---|---|---|---|
| `release` | Release | OFF | OFF | Auto / Fallback | Fast optimized release build (`/O2`, `/MT`) |
| `debug` | Debug | OFF | OFF | Auto / Fallback | Debug build with `/MTd` static CRT |
| `debug-tests` | Debug | OFF | **ON** | Auto / Fallback | Debug build with unit test suite (`nzbget_tests`) |
| `debug-asan` | Debug | OFF | **ON** | Auto / Fallback | Address + Undefined sanitizers |
| `debug-tsan` | Debug | OFF | **ON** | Auto / Fallback | Thread sanitizer |
| `reldebinfo` | RelWithDebInfo | OFF | OFF | Auto / Fallback | Release build with `.pdb` symbols for profiling |
| `minsizerel` | MinSizeRel | OFF | OFF | Auto / Fallback | Size-optimized build (`/O1`, `/MT`) |
| `release-lto` | Release | **ON** | OFF | Auto / Fallback | Release build with Link-Time Optimization |

#### CI Automation Presets (Continuous Integration)
Configured specifically for GitHub Actions runners to produce identical official release binaries:

| Preset | Environment | Config | LTO | Tests | Dependencies | Description |
|---|---|---|---|---|---|---|
| `ci-windows-x64` | x64 Native Tools | Release | **ON** | OFF | **FetchContent (Force)** | Official 64-bit CI release build (`build/ci-windows-x64`) |
| `ci-windows-x86` | x86 Native Tools | Release | **ON** | OFF | **FetchContent (Force)** | Official 32-bit CI release build (`build/ci-windows-x86`) |
| `ci-release-lto` | Native | Release | **ON** | OFF | **FetchContent (Force)** | Universal CI release preset with LTO |

> **CI presets** enforce `BUILD_DEPS_FROM_SOURCE=ON` (hermetic dependency builds), enable Link-Time Optimization (`ENABLE_LTO=ON`, slower to link) and write to isolated output directories (`build/ci-windows-x64`) matching the CI runner cache keys. To reproduce a CI build locally, run the two commands above with the matching `ci-*` preset.

---

## 5. CMake Options Reference

Customize your build with `-D<OPTION>=<VALUE>`:

| Option | Default | Description |
|---|---|---|
| `BUILD_DEPS_FROM_SOURCE` | `OFF` | `ON` forces building all dependencies from source via FetchContent (guaranteeing hermetic builds; default in `build.ps1` and CI presets). `OFF` (CMake default) checks `find_package()` first with automatic fallback to FetchContent. |
| `BUILD_BOOST_FROM_SOURCE` | `OFF` | When `ON`, ignores system/vcpkg Boost and builds the pinned Boost 1.92 via FetchContent |
| `DISABLE_PARCHECK` | `OFF` | Build without par2-turbo repair support |
| `DISABLE_GZIP` | `OFF` | Build without zlib compression support |
| `EMBED_WEBUI` | `ON` | Build the web-interface into `nzbget.exe`; `WebDir` is ignored then; see [LINUX.md](LINUX.md#built-in-web-interface) |
| `EMBED_CERTIFICATES` | `""` | Root certificates (`cacert.pem`) to build into `nzbget.exe`; see [Root certificates](#root-certificates). Set by `build.ps1` |
| `ENABLE_TESTS` | `OFF` | Build unit tests target (`nzbget_tests`) |
| `ENABLE_LTO` | `OFF` | Enable Link-Time Optimization (`/GL`, `/LTCG`) |
| `USE_SANITIZERS` | `""` | Enable sanitizers, e.g. `-DUSE_SANITIZERS=address` |

---

## 6. Automated Packaging & Installer Script

To produce official release packages (64-bit and 32-bit executables, debug symbols, and the NSIS setup installer):

```powershell
.\platforms\windows\build.ps1 -BuildRelease -Build32 -Build64 -BuildSetup
```

See [platforms/windows/build-info.md](../platforms/windows/build-info.md) for full details on packaging requirements (NSIS plugins, unpackers).

---

## 7. Files Needed Next to `nzbget.exe`

`nzbget.exe` is linked statically and needs no DLLs. The web-interface and the configuration template are built in (`EMBED_WEBUI`), so it starts and creates its configuration file at the first start without any other file. The setup still installs all files; without them:

| File | Needed for | If it is missing |
|---|---|---|
| `nzbget.exe` | everything | – |
| `cacert.pem` | encrypted connections (news servers with TLS, `https://` downloads and feeds) | Downloaded at every start and kept in memory, see below |
| `unrar.exe` | unpacking of rar archives | Rar archives are not unpacked |
| `7za.exe` | unpacking of 7-Zip archives and installing extensions | 7-Zip archives are not unpacked, extensions cannot be installed |
| `webui` folder, `nzbget.conf.template`, `install-update.bat`, `pubkey.pem` | – (built in or not used) | Ignored for security, even if they exist |
| `nzbget-command-shell.bat`, `README-WINDOWS.txt`, `ChangeLog.md`, `COPYING` | convenience, information, license | – |

The folder `scripts` is created at the start if it does not exist. If you do not use extension scripts, set the option `ScriptDir` to an empty value: then the folder is not created, no script is loaded, and none can be installed. Delete an existing folder yourself. This is also safer: a file that somebody puts into this folder cannot run. It does not lock the setting: whoever can change the settings can turn scripts on again, or start a program with a scheduler task (`TaskX.Command=Process`), `UnrarCmd` or `SevenZipCmd`.

The folder for unfinished downloads (`InterDir`) can be turned off in the same way. Then the files are downloaded directly into `DestDir` and get the permissions of that folder, which helps if it is shared. Unfinished and failed downloads are visible there too.

### Root certificates

NZBGet needs the root certificates of Mozilla to check encrypted connections (`CertCheck=yes`). There is no option for them and no file, a `cacert.pem` next to `nzbget.exe` is ignored and can be deleted:

1. **Download from <https://curl.se/ca/cacert.pem>** at every start. The certificates are only kept in memory, nothing is written to disk. Windows checks the certificate of the download server, and an incomplete file is refused.
2. **The copy built into `nzbget.exe`**, if the download does not work, e.g. because the computer starts before its network is ready. It is as old as the program. `build.ps1` builds in the file it downloads (`-DEMBED_CERTIFICATES=<file>`); programs built in another way have no copy.

A seal in the top bar of the web-interface shows where they come from. A click on it shows the details, there they can also be downloaded again. It is about the age of the root certificates and about the news servers:

| Seal | Meaning |
|---|---|
| green | downloaded at this start |
| yellow | the download failed, the built-in copy is used |
| orange | something has changed on a news server, see below |
| red | there are no root certificates, certificates are not checked (`CertCheck=no`), or a news server has no protected connection |

After the download, and before anything else is downloaded, NZBGet connects to all active news servers without logging in. A warning in *Messages* tells which server is used without encryption, offers none, or has a certificate that was refused. The last two are not used for downloads in any case, because every connection is checked again. The same check is done after a reload and after "Download again". A news server on the same computer (`localhost`) needs no encryption.

The seal becomes orange if the certificate of a news server comes from another issuer than before, if its encryption is weaker (e.g. TLS 1.2 instead of 1.3), if its certificate is not checked any more, or if it was refused for a time. The dialog behind the seal shows what it was before. Closing the dialog makes this the new normal state. A renewed certificate of the same issuer is no change. To notice changes between two starts, NZBGet keeps the issuer, the protocol and the end of the certificate of each news server in the file `newsservers` in `QueueDir`. It can be deleted at any time.

The start can take some seconds longer if the network does not answer. A reload does not download again. The option `CertStore` of older versions is ignored. Extensions do not get the environment variable `NZBOP_CERTSTORE` any more.

### Other folders

If `nzbget.exe` is used with files in another folder, set `UnrarCmd` and `SevenZipCmd` to their paths.

The settings that differ from `nzbget.conf` on Windows are listed in one place, `cmake/WindowsConfigTemplate.cmake`. Both the built-in template and the `nzbget.conf.template` of the setup are made with it.
