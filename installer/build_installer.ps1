$ErrorActionPreference = 'Stop'
$csc = 'C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$src = Join-Path $PSScriptRoot 'CodeVeinCoopInstaller.cs'
$ico = Join-Path $PSScriptRoot 'app.ico'
$man = Join-Path $PSScriptRoot 'app.manifest'
$out = Join-Path $PSScriptRoot 'CodeVeinCoopInstaller.exe'

if (-not (Test-Path $ico)) {
    python -X utf8 (Join-Path $PSScriptRoot 'make_icon.py')
}

& $csc /nologo /target:winexe /optimize+ /out:$out `
    /win32icon:$ico `
    /win32manifest:$man `
    /r:System.dll `
    /r:System.Core.dll `
    /r:System.Drawing.dll `
    /r:System.Windows.Forms.dll `
    /r:System.IO.Compression.dll `
    /r:System.IO.Compression.FileSystem.dll `
    $src

if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

# Create or reuse a local Code Signing certificate and Authenticode-sign the executable (SHA-256 + timestamp)
$certSubject = 'CN=CodeVein Seamless Co-op Mod'
$cert = Get-ChildItem Cert:\CurrentUser\My -CodeSigningCert -ErrorAction SilentlyContinue |
    Where-Object { $_.Subject -eq $certSubject -and $_.NotAfter -gt (Get-Date).AddDays(30) } |
    Select-Object -First 1

if (-not $cert) {
    $cert = New-SelfSignedCertificate `
        -Type CodeSigningCert `
        -Subject $certSubject `
        -FriendlyName 'CodeVein Seamless Co-op 3P' `
        -CertStoreLocation 'Cert:\CurrentUser\My' `
        -KeyLength 2048 `
        -HashAlgorithm SHA256 `
        -NotAfter (Get-Date).AddYears(5)
    Write-Host "Created new Code Signing cert: $($cert.Thumbprint)"
}

# Export public .cer (no private key) so anyone who wants can also trust it locally
$cerPath = Join-Path $PSScriptRoot 'CodeVeinCoopCert.cer'
Export-Certificate -Cert $cert -FilePath $cerPath -Force | Out-Null

# Sign with SHA-256 + RFC3161 DigiCert timestamp (keep timestamp even for self-signed cert)
$sig = Set-AuthenticodeSignature -FilePath $out -Certificate $cert -HashAlgorithm SHA256 -TimestampServer 'http://timestamp.digicert.com' -ErrorAction SilentlyContinue
if (-not $sig -or -not $sig.SignerCertificate) {
    $sig = Set-AuthenticodeSignature -FilePath $out -Certificate $cert -HashAlgorithm SHA256
}
Write-Host ("Authenticode Signature: {0} ({1})" -f $sig.Status, $sig.SignerCertificate.Subject)
Get-Item $out | Select-Object FullName, Length, LastWriteTime | Format-Table -AutoSize
