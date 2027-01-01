. "$PSScriptRoot/common.ps1"
Use-CuCompiler
Assert-CuSource
$stage = Join-Path $Root ("portable-" + [guid]::NewGuid().ToString('N'))
New-CuDirectory $stage
foreach ($app in 'DREAM3D.exe','PipelineRunner.exe') { Copy-Item "$Bin/$app" $stage }
foreach ($plugin in $Lock.plugins) {
    foreach ($suffix in '.plugin','Ui.guiplugin') {
        Copy-Item "$Bin/$plugin$suffix" $stage
    }
}
foreach ($pattern in "$Bin/*.dll","$Root/b-qwt/lib/qwt.dll","$Sdk/hdf/bin/*.dll","$Sdk/haru/bin/hpdf.dll","$Sdk/zlib/bin/*.dll") {
    $items = @(Get-ChildItem -Path $pattern -File)
    if (!$items.Count) { throw "Missing runtime: $pattern" }
    Copy-Item -LiteralPath $items.FullName -Destination $stage -Force
}
foreach ($module in 'Core','Gui','Widgets','Network','Concurrent','Xml','Svg','OpenGL','PrintSupport','Sql') {
    Copy-Item "$Qt/bin/Qt5$module.dll" $stage -Force
}
foreach ($dir in 'platforms','imageformats','iconengines','styles','sqldrivers','printsupport') {
    if (Test-Path "$Qt/plugins/$dir") { Copy-Item "$Qt/plugins/$dir" "$stage/$dir" -Recurse }
}
Require-Path "$stage/platforms/qwindows.dll"
Set-Content "$stage/qt.conf" "[Paths]`nPrefix=.`nPlugins=." -Encoding ascii
# Only the redistributable CRT directory of this toolset. No debug runtime.
$crt = Get-ChildItem "$env:VCToolsRedistDir/x64" -Directory -Filter 'Microsoft.VC*.CRT' | Select-Object -First 1
if (!$crt) { throw 'MSVC redistributable files not found' }
Copy-Item "$($crt.FullName)/*.dll" $stage -Force
New-CuDirectory "$stage/Resources"
if (Test-Path "$Bin/Resources") { Copy-Item "$Bin/Resources/*" "$stage/Resources" -Recurse }
Copy-Item "$Source/Resources/ThirdParty" "$stage/Resources/ThirdPartyNotices" -Recurse
Copy-Item "$Source/DREAM3DLicense.txt" $stage
foreach ($name in 'qtbase','qtsvg','hdf','haru','zlib','qwt','eigen','SIMPL','SIMPLView','CMP') {
    $dest = "$stage/Licenses/$name"
    New-CuDirectory $dest
    Get-ChildItem "$Root/src/$name" -File | Where-Object Name -Match '^(COPYING|LICENSE|COPYRIGHT|README)' | Copy-Item -Destination $dest
}
Copy-Item "$Root/src/zlib/zlib.h" "$stage/Licenses/zlib"
Copy-Item "$PSScriptRoot/dependencies.json" $stage
Copy-Item "$PSScriptRoot/README.md" "$stage/BuildNotes.md"
@("DREAM.3D Legacy 6.5.171 - Research Edition Phase 7 (modified research build)",
  "Commit $(git -C $Source rev-parse HEAD)", "MSVC $env:VCToolsVersion", "Windows SDK $env:WindowsSDKVersion",
  "Release x64", "Internal test package. Review redistribution rights before sharing.") | Set-Content "$stage/BUILD.txt"
$notices = "$stage/Licenses"
Copy-Item "$Source/DREAM3DLicense.txt","$Root/src/SIMPL/Resources/SIMPL/SIMPLLicense.txt","$Root/src/SIMPLView/Resources/SIMPLView/SIMPLViewLicense.txt" $notices
foreach ($lib in 'qtbase','qtsvg','hdf','eigen','qwt','haru','zlib','SIMPL','SIMPLView','CMP','DREAM3D') {
    $base = "$Root/src/$lib"
    foreach ($file in Get-ChildItem $base -Recurse -File | Where-Object Name -Match '(?i)^(LICENSE|LICENCE|COPYING|NOTICE|COPYRIGHT|qt_attribution)|License[.]txt$') {
        $rel = [IO.Path]::GetRelativePath($base,$file.FullName)
        $dest = "$notices/$lib/$rel"
        New-CuDirectory (Split-Path $dest -Parent)
        Copy-Item -LiteralPath $file.FullName -Destination $dest -Force
    }
}
Copy-Item "$Source/Source/Plugins/SyntheticBuilding/TransformationPhase-LICENSE.txt" $notices
Copy-Item "$PSScriptRoot/NOTICE-Cu.md" $notices
foreach ($plugin in $Lock.plugins) {
    $doc = "$Source/Source/Plugins/$plugin/Documentation"
    if (Test-Path $doc) {
        New-CuDirectory "$stage/Resources/FilterHelp/$plugin"
        Get-ChildItem $doc -File -Recurse -Filter '*.md' | Copy-Item -Destination "$stage/Resources/FilterHelp/$plugin"
    }
}
$lines = foreach ($file in (Get-ChildItem $stage -File -Recurse | Sort-Object FullName)) {
    $rel = [IO.Path]::GetRelativePath($stage,$file.FullName).Replace('\','/')
    "$((Get-FileHash $file.FullName -Algorithm SHA256).Hash)  $rel"
}
Set-Content "$stage/SHA256SUMS" $lines -Encoding utf8NoBOM
$zip = "$Out/DREAM3D-Research-Edition-Win64.zip"
$tempZip = "$stage.zip"
[IO.Compression.ZipFile]::CreateFromDirectory($stage,$tempZip)
Move-Item -LiteralPath $tempZip -Destination $zip -Force
"$((Get-FileHash $zip -Algorithm SHA256).Hash)  $([IO.Path]::GetFileName($zip))" | Set-Content "$zip.sha256"
