param(
    [string]$Sdk = $env:ANDROID_HOME,
    [string]$JavaHome = $env:JAVA_HOME,
    [string]$SdlDir = "",
    [int]$Jobs = 4
)
$ErrorActionPreference = 'Stop'
$repo = Split-Path $PSScriptRoot -Parent
if (!$SdlDir) { $SdlDir = Join-Path $repo 'third_party/SDL' }
if (!$Sdk -or !$JavaHome) { throw 'Set ANDROID_HOME and JAVA_HOME, or pass -Sdk and -JavaHome.' }
$Sdk = (Resolve-Path $Sdk).Path
$SdlDir = (Resolve-Path $SdlDir).Path
$env:JAVA_HOME = (Resolve-Path $JavaHome).Path
$env:ANDROID_HOME = $Sdk
$env:ANDROID_SDK_ROOT = $Sdk
$ndk = Join-Path $Sdk 'ndk/27.2.12479018'
$cmake = (Get-Command cmake -ErrorAction Stop).Source
# The project requires CMake >= 3.24; Android's 3.22 package supplies Ninja only.
$ninja = Join-Path $Sdk 'cmake/3.22.1/bin/ninja.exe'
$build = Join-Path $repo 'build-android'
& $cmake -S $repo -B $build -G Ninja "-DCMAKE_MAKE_PROGRAM=$ninja" `
    "-DCMAKE_TOOLCHAIN_FILE=$ndk/build/cmake/android.toolchain.cmake" `
    -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-28 -DANDROID_STL=c++_static `
    -DCMAKE_BUILD_TYPE=Release -DTEMPEST_T3K_ONLY=ON -DBUILD_TESTING=OFF `
    -DTEMPEST_T3K_REFERENCE_TESTS=OFF -DTEMPEST_T3K_TIMING_RESEARCH=ON "-DTEMPEST_SDL_SOURCE_DIR=$SdlDir"
if ($LASTEXITCODE) { throw 'Android native configuration failed.' }
& $cmake --build $build --target t3k --parallel $Jobs
if ($LASTEXITCODE) { throw 'Android native build failed.' }
$jni = Join-Path $build 'jniLibs/arm64-v8a'
New-Item -ItemType Directory -Path $jni -Force | Out-Null
$strip = Join-Path $ndk 'toolchains/llvm/prebuilt/windows-x86_64/bin/llvm-strip.exe'
foreach ($library in @(@('libmain.so', 'libmain.so'), @('sdl/libSDL3.so', 'libSDL3.so'))) {
    & $strip --strip-unneeded -o (Join-Path $jni $library[1]) (Join-Path $build $library[0])
    if ($LASTEXITCODE) { throw 'Android native library preparation failed.' }
}
& (Join-Path $repo 'android/gradlew.bat') -p (Join-Path $repo 'android') --no-daemon assembleDebug `
    "-PtempestSdlDir=$SdlDir" "-PtempestNativeDir=$(Split-Path $jni -Parent)"
if ($LASTEXITCODE) { throw 'Android APK build failed.' }
Write-Output (Join-Path $repo 'android/app/build/outputs/apk/debug/app-debug.apk')
