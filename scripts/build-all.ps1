$ErrorActionPreference = "Stop"

$proj  = Split-Path -Parent $PSScriptRoot

$vcpkg = "C:\Users\Daniel\vcpkg\scripts\buildsystems\vcpkg.cmake"

$qt64  = "D:\Qt\Qt5.12.12\5.12.12\msvc2017_64"
$qt32  = "D:\Qt\Qt5.12.12\5.12.12\msvc2017"

function Build($arch, $buildDir, $qtPath, $deployExe) {
  Write-Host "==== Building $arch ===="

  Remove-Item -Recurse -Force $buildDir -ErrorAction SilentlyContinue

  cmake -B $buildDir -S $proj -A $arch `
    "-DCMAKE_TOOLCHAIN_FILE=$vcpkg" `
    "-DCMAKE_PREFIX_PATH=$qtPath"

  cmake --build $buildDir --config Release

  & "$qtPath\bin\windeployqt.exe" $deployExe
}

Build "x64"   (Join-Path $proj "build-gui-x64") $qt64 (Join-Path $proj "build-gui-x64\Release\client_gui.exe")
Build "Win32" (Join-Path $proj "build-gui-x86") $qt32 (Join-Path $proj "build-gui-x86\Release\server_gui.exe")
