# Builds the Killzone-2-running-natively-on-Windows scaffold with the local VS BuildTools clang-cl.
# ISA: AVX1 + FMA3 only (-mavx -mfma). No AVX2.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$llvm = 'X:\VisualStudio\BuildTools2026\VC\Tools\Llvm\x64\bin'
$msvc = 'X:\VisualStudio\BuildTools2026\VC\Tools\MSVC\14.52.37025'
$sdk  = 'C:\Program Files (x86)\Windows Kits\10'
$ver  = '10.0.26100.0'
$env:INCLUDE = "$msvc\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\um;$sdk\Include\$ver\shared"
$env:LIB     = "$msvc\lib\x64;$sdk\Lib\$ver\ucrt\x64;$sdk\Lib\$ver\um\x64"
$env:PATH    = "$llvm;$env:PATH"

New-Item -ItemType Directory -Force -Path "$root\build" | Out-Null
$flags = @('-nologo','-std:c++20','-O2','-EHsc','-mavx','-mfma','/clang:-ffp-contract=off','-fno-strict-aliasing','-D_CRT_SECURE_NO_WARNINGS','-I',"$root\runtime\include",'-I',"$root\gpu\include",'-I',"$root\tools\ppurecomp")

& "$llvm\clang-cl.exe" @flags "$root\tools\ppurecomp\main.cpp" "$root\tools\ppurecomp\emit.cpp" /Fe"$root\build\ppurecomp.exe" /Fo"$root\build\"
if ($LASTEXITCODE) { throw "ppurecomp build failed" }

& "$llvm\clang-cl.exe" @flags "$root\runtime\src\main.cpp" "$root\runtime\src\memory.cpp" "$root\runtime\src\game_link.cpp" "$root\runtime\src\elf.cpp" "$root\runtime\src\syscalls.cpp" "$root\gpu\src\vk_stub.cpp" /Fe"$root\build\killzone-2-running-natively-on-windows.exe" /Fo"$root\build\"
if ($LASTEXITCODE) { throw "killzone-2-running-natively-on-windows build failed" }

Write-Host "Built build\ppurecomp.exe and build\killzone-2-running-natively-on-windows.exe (AVX1+FMA3)"
