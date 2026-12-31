param([switch]$Portable)
. "$PSScriptRoot/common.ps1"
$env:SIMPL_PLUGIN_PATH = ''
$env:QT_PLUGIN_PATH = ''
$env:QT_QPA_PLATFORM_PLUGIN_PATH = ''
$env:QT_QPA_PLATFORM = 'windows'
if ($Portable) {
    $app = Join-Path $Root ("relocated Cu test " + [guid]::NewGuid().ToString('N'))
    Expand-Archive -LiteralPath "$Out/DREAM3D-Cu-Research-Edition-Win64.zip" -DestinationPath $app
    foreach ($line in Get-Content "$app/SHA256SUMS") {
        $hash,$file = $line -split '  ',2
        if ((Get-FileHash "$app/$file").Hash -ne $hash) { throw "Invalid package entry: $file" }
    }
    $env:Path = "$env:SystemRoot/System32;$env:SystemRoot"
} else {
    $app = $Bin
    $env:Path = "$Qt/bin;$Root/b-qwt/lib;$Sdk/hdf/bin;$Sdk/haru/bin;$Sdk/zlib/bin;$env:Path"
    $env:QT_PLUGIN_PATH = "$Qt/plugins"
    Invoke-Checked "$Bin/CuMathCheck.exe"
    $filters = Import-Csv "$PSScriptRoot/filters.csv"
    $names = @($filters | Where-Object Visibility -eq 'Public' | ForEach-Object { $_.Class })
    if ($names.Count -ne 18 -or $filters.Count -ne 19) { throw 'Unexpected filter list' }
    foreach ($row in $filters | Where-Object Visibility -eq 'Private') {
        $objects = @(Get-ChildItem $Build -Recurse -Filter "$($row.Class).obj" -File)
        if (!$objects.Count) { throw "Missing compiled private filter $($row.Class)" }
        Write-Host "Compiled private filter $($row.Class)"
    }
    $env:QT_FORCE_STDERR_LOGGING = '1'
    Invoke-Checked "$Bin/CuFilterCheck.exe" $names
}
Invoke-Checked "$Root/py/Scripts/python.exe" @("$PSScriptRoot/pipeline_test.py",$Source,"$app/PipelineRunner.exe")
$env:QT_FORCE_STDERR_LOGGING = '1'
$env:QT_DEBUG_PLUGINS = '1'
$stderr = "$Root/logs/gui-$Portable.err"
$stdout = "$Root/logs/gui-$Portable.out"
$process = Start-Process -FilePath "$app/DREAM3D.exe" -WorkingDirectory $app -PassThru -RedirectStandardError $stderr -RedirectStandardOutput $stdout
try {
    for ($i=0; $i -lt 90; $i++) {
        Start-Sleep -Seconds 1
        $process = Get-Process -Id $process.Id -ErrorAction Stop
        if ($process.HasExited) { throw "DREAM3D failed to start: $($process.ExitCode)" }
        $modules = @($process.Modules | ForEach-Object { $_.ModuleName })
        if ($i -in 0,5,30,89) {
            Write-Host "GUI pid $($process.Id) handle $($process.MainWindowHandle) title $($process.MainWindowTitle)"
            Write-Host ($modules -join ' ')
        }
        # Close only the modal update check owned by this test process.
        if ($process.MainWindowTitle -eq 'Check for Updates') {
            Write-Host 'Closing optional update dialog'
            [void]$process.CloseMainWindow()
            continue
        }
        $missing = @($Lock.plugins | Where-Object { "$($_)Ui.guiplugin" -notin $modules })
        if (!$missing.Count -and 'qwindows.dll' -in $modules -and $process.MainWindowHandle -ne 0 -and $i -ge 5 -and $process.Responding) { break }
    }
    if ($i -ge 90) { throw "GUI/Qt initialization failed. Missing GUI modules: $missing" }
    if ($Portable) {
        foreach ($module in $process.Modules) {
            if ($module.ModuleName -match '^(Qt5|qwindows|qwt|hpdf|hdf5)|[.]gui(plugin)$|[.]plugin$') {
                if (!$module.FileName.StartsWith([IO.Path]::GetFullPath($app) + '\',[StringComparison]::OrdinalIgnoreCase)) {
                    throw "External dependency: $($module.ModuleName)"
                }
            }
        }
    }
    Write-Host "Qt and GUI modules loaded: $($Lock.plugins)"
} finally {
    if ($process -and !$process.HasExited) {
        [void]$process.CloseMainWindow()
        if (!$process.WaitForExit(5000)) { Stop-Process -Id $process.Id }
    }
    foreach ($file in $stderr,$stdout) {
        if (Test-Path $file) { Get-Content $file -Tail 100 }
    }
}
