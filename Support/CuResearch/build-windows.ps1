param([ValidateSet('Libraries','Server','Gui','Applications')][string]$Stage)
. "$PSScriptRoot/common.ps1"
Use-CuCompiler
$targets = switch ($Stage) {
    Libraries { 'H5Support','SIMPLib','EbsdLib','OrientationLib','SVWidgetsLib' }
    Server { foreach ($plugin in $Lock.plugins) { "$($plugin)Server" } }
    Gui { foreach ($plugin in $Lock.plugins) { "$($plugin)Gui" } }
    Applications { 'PipelineRunner','DREAM3D','CuMathCheck','CuFilterCheck' }
}
foreach ($target in $targets) {
    Invoke-Checked cmake @('--build',$Build,'--config','Release','--target',$target,'--parallel','2')
}
