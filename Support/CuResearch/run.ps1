param([Parameter(Mandatory)][ValidateSet('bootstrap','sdk','configure','Libraries','Server','Gui','Applications','test','package','portable')][string]$Step)
. "$PSScriptRoot/common.ps1"
# Keep transcripts separate from the SDK and package directories.
$logs = Join-Path (Split-Path $Root -Parent) ((Split-Path $Root -Leaf) + '-logs')
New-CuDirectory $logs
Start-Transcript -Path "$logs/$Step.log" -Force | Out-Null
$timer = [Diagnostics.Stopwatch]::StartNew()
try {
    if ($Step -in 'Libraries','Server','Gui','Applications') {
        & "$PSScriptRoot/build-windows.ps1" -Stage $Step
    } elseif ($Step -eq 'portable') {
        & "$PSScriptRoot/test-windows.ps1" -Portable
    } else {
        & "$PSScriptRoot/$Step-windows.ps1"
    }
} finally {
    $timer.Stop()
    Write-Host "Stage $Step elapsed seconds $($timer.Elapsed.TotalSeconds)"
    Get-PSDrive -PSProvider FileSystem | Select-Object Name,Used,Free | Format-Table
    Get-CimInstance Win32_OperatingSystem | Select-Object TotalVisibleMemorySize,FreePhysicalMemory | Format-List
    Stop-Transcript | Out-Null
}
