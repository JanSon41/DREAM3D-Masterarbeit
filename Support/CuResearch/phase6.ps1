. "$PSScriptRoot/common.ps1"
Use-CuCompiler
Assert-CuSource
foreach ($target in 'Phase6_registry','Phase6_known','Phase6_loader') {
    Invoke-Checked cmake @('--build',$Build,'--config','Release','--target',$target,'--parallel','2')
}
$env:SIMPL_PLUGIN_PATH = ''
$env:QT_PLUGIN_PATH = ''
$env:Path = "$Qt/bin;$Root/b-qwt/lib;$Sdk/hdf/bin;$Sdk/haru/bin;$Sdk/zlib/bin;$env:Path"
$env:QT_FORCE_STDERR_LOGGING = '1'
Invoke-Checked "$Bin/Phase6_registry.exe"
Invoke-Checked "$Bin/Phase6_known.exe"
$app = Get-ChildItem $Root -Directory -Filter 'relocated Cu test *' | Select-Object -First 1
$runner = "$($app.FullName)/PipelineRunner.exe"
Require-Path $runner
$buildPath = $env:Path
$env:Path = "$env:SystemRoot/System32;$env:SystemRoot"
foreach ($case in 'negative','test','ebsd','segment') {
    $subdir = if ($case -eq 'segment') { 'ebsd' } else { $case }
    Invoke-Checked "$Root/py/Scripts/python.exe" @("$Source/Support/Phase6/$case.py",$runner,"$Root/tests/$subdir")
}
Invoke-Checked "$Root/py/Scripts/python.exe" @("$Source/Support/Phase7/check_fz.py",$runner,"$Root/tests/fz")
$env:Path = $buildPath
Invoke-Checked "$Bin/Phase6_loader.exe" @("$Root/tests/ebsd/deg_Phase_1.txt","$Root/tests/ebsd/rad_Phase_1.txt")
