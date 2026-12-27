param(
    [ValidateSet('Board', 'Simulation')][string]$Target = 'Board',
    [string]$KeilPath = 'C:\Keil_v5\UV4\UV4.exe'
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
if ($Target -eq 'Board') {
    $folder = $PSScriptRoot
    $project = Join-Path $folder '3s-lipo-monitor.uvproj'
    $name = '3s-lipo-monitor.hex'
    $release = Join-Path $folder $name
} else {
    $folder = Join-Path $root 'simulation\keil'
    $project = Join-Path $folder '3s-lipo-sim.uvproj'
    $name = 'BatteryMonitor_3S_Control.hex'
    $release = Join-Path $root ('simulation\proteus\' + $name)
}
if (!(Test-Path -LiteralPath $KeilPath -PathType Leaf)) { throw "Keil not found at $KeilPath" }
$output = [IO.Directory]::CreateDirectory((Join-Path $folder 'build')).FullName
$log = Join-Path $output 'compile.log'
$argsForKeil = @('-r', ('"{0}"' -f $project), '-j0', '-o', ('"{0}"' -f $log))
$process = Start-Process -FilePath $KeilPath -ArgumentList $argsForKeil -WorkingDirectory $folder -WindowStyle Hidden -Wait -PassThru
$result = Get-Content -Raw -LiteralPath $log
Write-Output $result
if ($process.ExitCode -ne 0 -or $result -notmatch '0 Error\(s\), 0 Warning\(s\)') {
    throw "Keil did not complete a clean $Target build"
}
$built = Join-Path $output $name
$pending = "$release.$([guid]::NewGuid().ToString('N')).tmp"
try {
    [IO.File]::Copy($built, $pending)
    if ((Get-FileHash -LiteralPath $built).Hash -ne (Get-FileHash -LiteralPath $pending).Hash) { throw 'HEX copy mismatch' }
    if ([IO.File]::Exists($release)) { [IO.File]::Replace($pending, $release, [System.Management.Automation.Language.NullString]::Value) }
    else { [IO.File]::Move($pending, $release) }
} finally {
    if ([IO.File]::Exists($pending)) { [IO.File]::Delete($pending) }
}
Write-Output $release
