# Building qpdf

This page is for people who are working on qpdf. If you only want to build and install it, see the [installation chapter](https://qpdf.readthedocs.io/en/stable/installation.html) of the manual, which also lists what qpdf depends on and describes every build option.

## Presets

A preset is a named set of build options. The `maintainer` preset is the one to use for routine work, because it turns warnings into errors and turns on checks that are off by default:

```sh
cmake --preset maintainer
cmake --build --preset maintainer
ctest --preset maintainer
```

It also builds the manual, which needs Sphinx and LaTeX. If you don't have them, add `-DBUILD_DOC=OFF` to the first command. If you change the manual, you can also see the result in your pull request. Read the Docs builds the manual for each one, and there is a link to it in the list of checks.

`cmake --list-presets` lists the other presets. Each preset builds in a directory of its own, `cmake-build-<preset>`. Only some of them can be used with `cmake --build --preset` and `ctest --preset`. For the rest, name the directory:

```sh
cmake --preset debug
cmake --build cmake-build-debug
ctest --verbose --test-dir cmake-build-debug
```

You can add options to a preset when you configure:

```sh
cmake --preset maintainer -DCMAKE_BUILD_TYPE=Release
```

To build in some other directory, choose it when you configure, and leave out `--preset` after that. If you give both, the directory may be ignored without a warning.

```sh
cmake --preset maintainer -DCMAKE_BUILD_TYPE=Release -B cmake-build-release
cmake --build cmake-build-release
ctest --verbose --test-dir cmake-build-release
```

For settings that you use often, create `CMakeUserPresets.json`, which can inherit from qpdf's presets. The presets aren't part of qpdf's stable interface, so they may change in any release.

The presets write `compile_commands.json` to the build directory, for editors that use a C++ language server. You may have to link to it from the top of the source tree.

## Running Some of the Tests
<!-- testing.md links to this section -->

`ctest` can run one of the test suites, and the `TESTS` environment variable picks the test files within it, without the `.test` suffix:

```sh
ctest --preset maintainer -R zlib-flate
TESTS=unicode-filenames ctest --preset maintainer -R qpdf
```

See [Testing](./testing.md) for more about the tests.

## Coverage
<!-- testing.md and manual/installation.rst refer to this section -->

Build with the `maintainer-coverage` preset and run the tests. Then create a report with [gcovr](https://gcovr.com):

```sh
cmake --preset maintainer-coverage
cmake --build cmake-build-maintainer-coverage
ctest --verbose --test-dir cmake-build-maintainer-coverage
cd cmake-build-maintainer-coverage
gcovr -r .. --html --html-details -o coverage-report.html
```

Don't rely on the numbers for branch coverage. They aren't very accurate for C++.

## Profiling

Build with the `maintainer-profile` preset, run the program that you want to measure, and then run `gprof` on the program and the `gmon.out` file that it wrote. Each run replaces `gmon.out`.

## Sanitizers

The `sanitizers` preset builds with clang's address sanitizer, which finds errors in the use of memory, and its undefined behavior sanitizer, which finds code whose result C++ doesn't define.

If `clang++` can't create any output when you configure, it may be missing a C++ library. Run `clang++ -v` to see which GCC installation it selected, and install the version of `libstdc++-dev` that matches. For example, if it selected GCC 14, install `libstdc++-14-dev`.

## Windows

[README-windows.md](../README-windows.md) explains how to set up a Windows system and get the external libraries. After that, create a build directory and run `cmake-win` in it, from an MSYS2 shell. For Visual C++, that shell has to be started from a Visual Studio command prompt.

With Visual C++:

```sh
../cmake-win msvc maint
cmake --build . -j4 --config Release
ctest --verbose -C Release
```

With mingw:

```sh
../cmake-win mingw maint
cmake --build . -j4
ctest --verbose -C RelWithDebInfo
```

Use `Release` with Visual C++, because the prebuilt external libraries were built that way, and mixing the two causes linker warnings.

To test everything that we release, build in separate directories for 32-bit and 64-bit, each with Visual C++ and with mingw. One way to do that is to start a shell for the x86_64 and x86 tools from Visual Studio, and from there, start `C:\msys64\mingw64` twice and `C:\msys64\mingw32` twice. That gives you a shell for each build.

The `msvc` presets work in CLion if it is set up as README-windows.md describes.

## The AppImage
<!-- build-scripts/build-appimage refers to this section -->

An AppImage is a single file that runs on most Linux systems. We build ours in a Docker container:

```sh
./build-scripts/build-appimage
```

The result is in the `distribution` directory. The script clones the repository, so it builds what you've committed and not what's in your working tree. It passes any arguments on to `docker run`. These are useful:

* `-e SKIP_TESTS=1` skips the tests.
* `-ti -e RUN_SHELL=1` starts a shell in the container instead of building.

If you're working on the build scripts themselves, this starts a shell in a container that uses your source tree directly. The directory that your source tree is in has to be called `qpdf`.

```sh
docker build -t qpdfbuild appimage
docker run --privileged --rm -ti -e SKIP_TESTS=1 -e RUN_SHELL=1 -v "$PWD/..:/tmp/build" qpdfbuild
```

The shell starts at the top of the source tree, as the user who owns the directory above it. It leaves files such as `.bash_history` in that directory, so clean them up afterwards.
