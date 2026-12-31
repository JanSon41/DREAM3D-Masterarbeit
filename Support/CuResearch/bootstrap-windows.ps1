. "$PSScriptRoot/common.ps1"
Assert-CuSource
if ((Test-Path $Root) -and !(Test-Path "$Root/.cu-work") -and (Get-ChildItem -Force $Root | Where-Object Name -ne 'downloads')) {
    throw 'Set CU_ROOT to a new dedicated work directory.'
}
New-CuDirectory $Root
Set-Content "$Root/.cu-work" 'Cu Research preparation'
foreach ($folder in @($Cache,$Sdk,"$Root/src","$Root/logs",$Out)) { New-CuDirectory $folder }
Use-CuCompiler
foreach ($cmd in 'perl','nmake','curl.exe','tar.exe','git','cl','python') { Get-Command $cmd | Select-Object Name,Version }
Invoke-Checked python @('-c','import sys,struct; assert sys.version_info[:2]==(3,12) and struct.calcsize("P")==8')
Invoke-Checked python @('-m','venv',"$Root/py")
Invoke-Checked "$Root/py/Scripts/python.exe" @('-m','pip','install','--only-binary=:all:','--require-hashes','-r',"$PSScriptRoot/requirements-win.txt")
foreach ($name in $Lock.sources.Keys) {
    $spec = $Lock.sources[$name]
    $dir = "$Root/src/$name"
    if (!(Test-Path "$dir/.git")) {
        Invoke-Checked git @('init','-q',$dir)
        Invoke-Checked git @('-C',$dir,'remote','add','origin',$spec.url)
        Invoke-Checked git @('-C',$dir,'fetch','--no-tags','--depth=1','origin',$spec.commit)
        Invoke-Checked git @('-C',$dir,'checkout','--detach','FETCH_HEAD')
    }
    if ((git -C $dir rev-parse HEAD) -ne $spec.commit -or (git -C $dir remote get-url origin) -ne $spec.url) { throw "Wrong source: $name" }
    Invoke-Checked git @('-C',$dir,'diff','--quiet','HEAD')
    Write-Host "$name $($spec.commit)"
}
foreach ($name in $Lock.archives.Keys) {
    $spec = $Lock.archives[$name]
    $file = "$Cache/$name.tar"
    if ($name -eq 'cmake') { $file = "$Cache/cmake.zip" }
    if (!(Test-Path $file)) {
        $urls = @($spec.url)
        if ($spec.Contains('fallback')) { $urls += $spec.fallback }
        foreach ($url in $urls) {
            Write-Host "Download $name from $([uri]::new($url).Host)"
            & curl.exe --fail --silent --show-error --location --proto '=https' --connect-timeout 20 --max-time 180 --output "$file.part" $url
            if ($LASTEXITCODE -eq 0) { break }
            Write-Warning "Download $name failed with curl exit $LASTEXITCODE"
        }
        if ($LASTEXITCODE -ne 0) { throw "Cannot fetch $name" }
        Write-Host "Downloaded $name $((Get-Item "$file.part").Length) bytes"
        if ((Get-FileHash "$file.part" -Algorithm SHA256).Hash -ne $spec.sha256) { throw "Integrity check failed: $name" }
        Move-Item "$file.part" $file
    }
    if ((Get-FileHash $file -Algorithm SHA256).Hash -ne $spec.sha256) { throw "Integrity check failed: $name" }
    $dest = "$Root/src/$name"
    if ($name -eq 'cmake') { $dest = "$Sdk/cmake" }
    New-CuDirectory $dest
    Write-Host "Verified SHA256 for $name, extracting"
    if ($name -eq 'qwt') {
        Invoke-Checked python @("$PSScriptRoot/extract_qwt.py",$file,$dest)
        Write-Host "$name verified $($spec.sha256)"
        continue
    }
    $info = [Diagnostics.ProcessStartInfo]::new('tar.exe')
    $info.UseShellExecute = $false
    foreach ($arg in @('-xf',$file,'--strip-components','1','-C',$dest)) { $info.ArgumentList.Add($arg) }
    $tarProcess = [Diagnostics.Process]::Start($info)
    if (!$tarProcess.WaitForExit(180000)) { $tarProcess.Kill($true); throw "Extraction timeout: $name" }
    if ($tarProcess.ExitCode -ne 0) { throw "Extract failed: $name" }
    Write-Host "$name verified $($spec.sha256)"
}
if ((cmake --version)[0] -ne 'cmake version 3.31.6') { throw 'CMake version mismatch' }
