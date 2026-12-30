param([Parameter(Mandatory)][ValidateSet('bootstrap','sdk','configure','Libraries','Server','Gui','Applications','test','package','portable')][string]$Step)
. "$PSScriptRoot/common.ps1"
# Keep transcripts separate from the SDK and package directories.
$logs = Join-Path (Split-Path $Root -Parent) ((Split-Path $Root -Leaf) + '-logs')
New-CuDirectory $logs
Start-Transcript -Path "$logs/$Step.log" -Force | Out-Null
try {
    if ($Step -in 'Libraries','Server','Gui','Applications') {
        & "$PSScriptRoot/build-windows.ps1" -Stage $Step
    } elseif ($Step -eq 'portable') {
        & "$PSScriptRoot/test-windows.ps1" -Portable
    } else {
        & "$PSScriptRoot/$Step-windows.ps1"
    }
} finally { Stop-Transcript | Out-Null }
