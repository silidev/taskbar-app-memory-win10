<#
.SYNOPSIS
    Mirrors taskbar-app-memory-win10 to D:, runs unit tests, compiles the Windhawk DLL,
    and deploys/registers it in Windhawk.
#>
[CmdletBinding()]
param(
    [string]$MirrorRoot = (Join-Path $env:TEMP 'taskbar-app-memory-win10'),
    [switch]$SkipTests,
    [switch]$NoElevate
)

$ErrorActionPreference = 'Stop'

$repoRoot = Split-Path -Parent $PSScriptRoot
$modId = 'local@taskbar-app-memory-win10'
$modVersion = '0.1.0'
$dllName = "${modId}_${modVersion}.dll"
$compilerRoot = 'C:\Program Files\Windhawk\Compiler'
$clang = Join-Path $compilerRoot 'bin\clang++.exe'
$windhawkLib = 'C:\Program Files\Windhawk\Engine\1.7.3\64\windhawk.lib'

New-Item -ItemType Directory -Path $mirrorRoot -Force | Out-Null
robocopy $repoRoot $mirrorRoot /MIR /XD .git /XF *.exe *.dll | Out-Null
if ($LASTEXITCODE -ge 8) {
    throw "robocopy failed with exit code $LASTEXITCODE"
}

$env:PATH = (Join-Path $compilerRoot 'bin') + ';' + $env:PATH

if (-not $SkipTests) {
    $testExe = Join-Path $mirrorRoot 'order_logic_test.exe'
    & $clang -std=c++20 -O2 -static -Wall -Wextra (Join-Path $mirrorRoot 'tests\order_logic_test.cpp') -o $testExe
    if ($LASTEXITCODE -ne 0) { throw "Unit test compile failed: $LASTEXITCODE" }
    & $testExe
    if ($LASTEXITCODE -ne 0) { throw "Unit tests failed: $LASTEXITCODE" }
}

$outDll = Join-Path $mirrorRoot $dllName
Push-Location $compilerRoot
try {
    & $clang `
        -std=c++23 -O2 -shared -DUNICODE -D_UNICODE `
        -DWINVER=0x0A00 -D_WIN32_WINNT=0x0A00 -D_WIN32_IE=0x0A00 -DNTDDI_VERSION=0x0A000008 `
        -D__USE_MINGW_ANSI_STDIO=0 -DWH_MOD `
        "-DWH_MOD_ID=L`"$modId`"" `
        "-DWH_MOD_VERSION=L`"$modVersion`"" `
        $windhawkLib `
        -x c++ (Join-Path $mirrorRoot 'src\taskbar-app-memory-win10.wh.cpp') `
        -include windhawk_api.h `
        -target x86_64-w64-mingw32 `
        '-Wl,--export-all-symbols' `
        '-static-libstdc++' '-static-libgcc' '-Wl,-Bstatic' '-lwinpthread' '-Wl,-Bdynamic' `
        -o $outDll `
        -lcomctl32 -lversion
    if ($LASTEXITCODE -ne 0) {
        throw "Windhawk DLL compile failed: $LASTEXITCODE"
    }
} finally {
    Pop-Location
}

Write-Output "Compiled OK: $outDll"
if ($NoElevate) { exit 0 }

$srcFile = Join-Path $mirrorRoot 'src\taskbar-app-memory-win10.wh.cpp'
$elevatedScript = @"
`$ErrorActionPreference = 'Stop'
`$modsSource = 'C:\ProgramData\Windhawk\ModsSource'
`$modsBin = 'C:\ProgramData\Windhawk\Engine\Mods\64'
New-Item -ItemType Directory -Path `$modsSource, `$modsBin -Force | Out-Null
`$regPath = 'HKLM:\SOFTWARE\Windhawk\Engine\Mods\$modId'
if (Test-Path -LiteralPath `$regPath) {
    Set-ItemProperty -Path `$regPath -Name 'Disabled' -Value 1 -Type DWord
    Start-Sleep -Seconds 2
}
Copy-Item -LiteralPath '$srcFile' -Destination "`$modsSource\$modId.wh.cpp" -Force
Copy-Item -LiteralPath '$outDll' -Destination "`$modsBin\$dllName" -Force

New-Item -Path `$regPath -Force | Out-Null
Set-ItemProperty -Path `$regPath -Name 'LibraryFileName' -Value '$dllName' -Type String
Set-ItemProperty -Path `$regPath -Name 'Disabled' -Value 0 -Type DWord
Set-ItemProperty -Path `$regPath -Name 'LoggingEnabled' -Value 1 -Type DWord
Set-ItemProperty -Path `$regPath -Name 'DebugLoggingEnabled' -Value 0 -Type DWord
Set-ItemProperty -Path `$regPath -Name 'Include' -Value 'explorer.exe' -Type String
Set-ItemProperty -Path `$regPath -Name 'Exclude' -Value '' -Type String
Set-ItemProperty -Path `$regPath -Name 'IncludeCustom' -Value '' -Type String
Set-ItemProperty -Path `$regPath -Name 'ExcludeCustom' -Value '' -Type String
Set-ItemProperty -Path `$regPath -Name 'IncludeExcludeCustomOnly' -Value 0 -Type DWord
Set-ItemProperty -Path `$regPath -Name 'PatternsMatchCriticalSystemProcesses' -Value 0 -Type DWord
Set-ItemProperty -Path `$regPath -Name 'Architecture' -Value 'x86-64' -Type String
Set-ItemProperty -Path `$regPath -Name 'Version' -Value '$modVersion' -Type String
Restart-Service Windhawk -Force
Write-Output 'Deployed, registered & Windhawk service restarted.'
"@

$tmp = Join-Path $env:TEMP 'deploy-tam-windhawk.ps1'
Set-Content -LiteralPath $tmp -Value $elevatedScript -Encoding UTF8
try {
    gsudo pwsh -NoProfile -File $tmp
    if ($LASTEXITCODE -ne 0) { throw "Elevated deploy failed: $LASTEXITCODE" }
} finally {
    Remove-Item -LiteralPath $tmp -ErrorAction SilentlyContinue
}

& 'C:\Program Files\Windhawk\windhawk.exe' -restart -tray-only
Write-Output 'Windhawk restarted (tray-only).'
