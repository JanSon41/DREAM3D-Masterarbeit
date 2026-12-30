#requires -Version 7.3
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (!$IsWindows -or ![Environment]::Is64BitProcess) { throw 'Windows x64 and PowerShell 7 x64 required.' }
$Source = (Resolve-Path "$PSScriptRoot/../..").Path
$Lock = Get-Content "$PSScriptRoot/dependencies.json" -Raw | ConvertFrom-Json -AsHashtable
if (!$env:CU_ROOT) { $env:CU_ROOT = Join-Path $env:LOCALAPPDATA 'CuResearch5' }
$Root = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($env:CU_ROOT)
if ($Root -match '[;&%!]') { throw 'Choose a simple, short CU_ROOT.' }
$Sdk = "$Root/sdk"
$Qt = "$Sdk/qt"
$Build = "$Root/build"
$Bin = "$Build/Bin/Release"
$Out = "$Root/out"
$Cache = "$Root/downloads"
$Gen = @('-G','Visual Studio 17 2022','-A','x64','-T','v143')
function Invoke-Checked([string]$File, [string[]]$Arguments = @()) {
    & $File @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$File failed with exit code $LASTEXITCODE" }
}
function Require-Path([string]$Path) {
    if (!(Test-Path -LiteralPath $Path)) { throw "Required path missing: $Path" }
}
function New-CuDirectory([string]$Path) {
    New-Item -ItemType Directory -Force -Path $Path | Out-Null
}
function Use-CuCompiler {
    $locator = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    Require-Path $locator
    $vs = & $locator -latest -products '*' -version '[17.0,18.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (!$vs) { throw 'Install VS 2022 Desktop development with C++, v143 and Windows SDK.' }
    Import-Module "$vs/Common7/Tools/Microsoft.VisualStudio.DevShell.dll"
    Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
    if ($env:VSCMD_ARG_TGT_ARCH -ne 'x64') { throw 'Unexpected compiler architecture.' }
    $env:Path = "$Sdk/cmake/bin;$Qt/bin;$env:Path"
    Write-Host "Compiler $env:VCToolsVersion SDK $env:WindowsSDKVersion"
}
function Assert-CuSource {
    $base = '3f4f35e995c775bafcda226e4219e93efe96eb5b'
    $headId = git -C $Source rev-parse HEAD
    if ($LASTEXITCODE -or ($env:GITHUB_SHA -and $env:GITHUB_SHA -ne $headId)) { throw 'Unexpected checkout' }
    Invoke-Checked git @('-C',$Source,'merge-base','--is-ancestor',$base,'HEAD')
    if ((git -C $Source rev-parse "$base^{tree}") -ne '3dc26c608753e628e9f59f4ccc2f644b158f90b0') { throw 'Unexpected validated tree' }
    Invoke-Checked git @('-C',$Source,'diff','--exit-code','--quiet',$base,'--','Source','Resources')
    Write-Host "Source $headId"
}
