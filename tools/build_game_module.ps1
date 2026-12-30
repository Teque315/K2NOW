# Builds a native game module DLL from generated PPU/SPU code.
# Usage: powershell -ExecutionPolicy Bypass -File tools\build_game_module.ps1 -GenDir build\gen
param([string]$GenDir = "build\gen")
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$llvm = 'X:\VisualStudio\BuildTools2026\VC\Tools\Llvm\x64\bin'
$msvc = 'X:\VisualStudio\BuildTools2026\VC\Tools\MSVC\14.52.37025'
$sdk  = 'C:\Program Files (x86)\Windows Kits\10'
$ver  = '10.0.26100.0'
$env:INCLUDE = "$msvc\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\um;$sdk\Include\$ver\shared"
$env:LIB     = "$msvc\lib\x64;$sdk\Lib\$ver\ucrt\x64;$sdk\Lib\$ver\um\x64"
$gen = Join-Path $root $GenDir
if (!(Test-Path "$gen\ppu_stubs.cpp")) { throw "missing generated PPU code in $gen (run ppurecomp first)" }
$flags = @('-nologo','-std:c++20','-O2','-EHsc','-mavx','-mfma','/clang:-ffp-contract=off','-fno-strict-aliasing','-D_CRT_SECURE_NO_WARNINGS','-I',"$root\runtime\include",'-I',"$gen")
New-Item -ItemType Directory -Force -Path "$root\build" | Out-Null
& "$llvm\clang-cl.exe" @flags -LD "$root\runtime\src\game_module.cpp" "$gen\ppu_stubs.cpp" "$gen\ppu_registry.cpp" /Fe"$root\build\k2_game_module.dll"
if ($LASTEXITCODE) { throw "game module build failed" }
Write-Host "Built build\k2_game_module.dll"
