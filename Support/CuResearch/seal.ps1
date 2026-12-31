. "$PSScriptRoot/common.ps1"
$zip = "$Out/DREAM3D-Legacy-6.5.171-D8-Fix-Win64.zip"
Require-Path $zip
$sealed = "$Root/transfer.cms"
Invoke-Checked openssl @('cms','-encrypt','-binary','-aes-256-gcm','-in',$zip,'-out',$sealed,'-outform','DER','-recip',"$PSScriptRoot/recipient.pem",'-keyopt','rsa_padding_mode:oaep')
$bytes = [IO.File]::ReadAllBytes($sealed)
$chunk = 15MB
if ($bytes.Length -gt (8*$chunk)) { throw 'Envelope exceeds upload capacity' }
for ($i=0; $i*$chunk -lt $bytes.Length; $i++) {
    $len = [Math]::Min([int]$chunk,[int]($bytes.Length-$i*$chunk))
    $buffer = [byte[]]::new($len)
    [array]::Copy($bytes,$i*$chunk,$buffer,0,$len)
    [IO.File]::WriteAllBytes("$Root/sealed-$i.cms",$buffer)
    "chunk$i=yes" | Out-File -FilePath $env:GITHUB_OUTPUT -Append
}
Write-Host "Application SHA256 $((Get-FileHash $zip).Hash)"
Write-Host "Envelope SHA256 $((Get-FileHash $sealed).Hash)"
