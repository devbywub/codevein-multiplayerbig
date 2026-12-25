$ErrorActionPreference = 'Stop'
$csc = 'C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$src = Join-Path $PSScriptRoot 'CodeVeinCoopInstaller.cs'
$out = Join-Path $PSScriptRoot 'CodeVeinCoopInstaller.exe'

& $csc /nologo /target:winexe /optimize+ /out:$out `
    /r:System.dll `
    /r:System.Core.dll `
    /r:System.Drawing.dll `
    /r:System.Windows.Forms.dll `
    /r:System.IO.Compression.dll `
    /r:System.IO.Compression.FileSystem.dll `
    $src

if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
Get-Item $out | Select-Object FullName, Length, LastWriteTime | Format-Table -AutoSize
