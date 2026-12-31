. "$PSScriptRoot/common.ps1"
Use-CuCompiler
foreach ($dir in $Build,"$Root/b-hdf","$Root/b-zlib","$Root/b-haru") {
    foreach ($p in Get-ChildItem $dir -Filter *.vcxproj -Recurse -File) {
        $mode = @(Select-String -Path $p.FullName -Pattern '<RuntimeLibrary>[^<]+' -AllMatches | ForEach-Object { $_.Matches.Value } | Sort-Object -Unique)
        if ($mode.Count) { Write-Host "Project CRT $($p.Name) $mode" }
    }
}
foreach ($p in Get-ChildItem $Build -Filter 'CL.command.1.tlog' -Recurse -File) {
    $flags = @(Select-String -Path $p.FullName -Pattern '(?i)(?:^|\s)[/-]M[TD]d?(?=\s|$)' -AllMatches | ForEach-Object { $_.Matches.Value } | Sort-Object -Unique)
    Write-Host "Compiled CRT $($p.Directory.Name) $flags"
}
foreach ($p in @("$Qt/lib/qtmain.lib","$Root/b-qwt/lib/qwt.lib") + @(Get-ChildItem $Build -Recurse -Filter main.obj | ForEach-Object FullName)) {
    if (Test-Path $p) {
        $crt = @(dumpbin /nologo /directives $p | Select-String -Pattern '(?i)DEFAULTLIB:.*(libcmt|msvcrt)' | Select-Object -First 2)
        Write-Host "Directives $p $crt"
    }
}
$stage = Get-ChildItem $Root -Directory -Filter 'portable-*' | Sort-Object LastWriteTime -Descending | Select-Object -First 1
foreach ($p in Get-ChildItem $stage.FullName -Recurse -File | Where-Object Extension -in '.dll','.exe','.plugin','.guiplugin') {
    $deps = @(dumpbin /nologo /dependents $p.FullName | Select-String -Pattern '^\s+\S+\.dll\s*$' | ForEach-Object { $_.Line.Trim() })
    Write-Host "PE $($p.Name) $deps"
}
