# Starts OriScape, then checks GitHub for a newer release and offers to install it.
$ErrorActionPreference = 'SilentlyContinue'
$root    = Split-Path -Parent $MyInvocation.MyCommand.Path
$repo    = 'Omri-Shavit/OriScape'
$dataDir = Join-Path $env:APPDATA 'OriScape'
New-Item -ItemType Directory -Force -Path $dataDir | Out-Null
$env:INKSCAPE_PROFILE_DIR = $dataDir

Start-Process -FilePath (Join-Path $root 'bin\inkscape.exe') `
    -ArgumentList (@('--app-id-tag=oriscape') + $args) -WorkingDirectory (Join-Path $root 'bin')

function ConvertTo-Ver($tag) { try { [version](($tag -replace '^v','') -replace '[-+].*$','') } catch { $null } }

try {
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    $current = ConvertTo-Ver ((Get-Content (Join-Path $root 'version.txt') -ErrorAction Stop | Select-Object -First 1).Trim())
    $rel = Invoke-RestMethod -Uri "https://api.github.com/repos/$repo/releases/latest" `
        -Headers @{ 'User-Agent' = 'OriScape-Updater' } -TimeoutSec 10
    $latest = ConvertTo-Ver $rel.tag_name
    if (-not $current -or -not $latest -or $latest -le $current) { return }

    $skipFile = Join-Path $dataDir 'update-skip.txt'
    if ((Test-Path $skipFile) -and ((Get-Content $skipFile -Raw).Trim() -eq $rel.tag_name)) { return }

    Add-Type -AssemblyName System.Windows.Forms
    $msg = "OriScape $($rel.tag_name) is available (you have v$current).`n`n" +
           "Yes: download and install now`nNo: remind me next time`nCancel: skip this version"
    $answer = [Windows.Forms.MessageBox]::Show($msg, 'OriScape update available', 'YesNoCancel', 'Information')
    if ($answer -eq 'Cancel') { Set-Content $skipFile $rel.tag_name; return }
    if ($answer -ne 'Yes') { return }

    $asset = $rel.assets | Where-Object { $_.name -like 'OriScape-Setup-*.exe' } | Select-Object -First 1
    if (-not $asset) { Start-Process $rel.html_url; return }
    $dest = Join-Path $env:TEMP $asset.name
    $ProgressPreference = 'SilentlyContinue'
    Invoke-WebRequest -Uri $asset.browser_download_url -OutFile $dest -UseBasicParsing
    Start-Process $dest   # Inno Setup closes the running copy and upgrades in place
} catch { }
