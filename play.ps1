[CmdletBinding()]
param(
    [string]$RomPath,
    [string]$Warp,
    [switch]$Console
)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
$previousWarp = $env:WDC_WARP
try {
    if ($PSBoundParameters.ContainsKey('Warp')) { $env:WDC_WARP = $Warp }
    $player = Join-Path $PSScriptRoot 'build/worlddriverchampionship_modern.exe'
    if (!(Test-Path -LiteralPath $player)) { throw 'Run ./build.ps1 first.' }
    Write-Host 'Enter: Start/pause; X: A/accelerate; Z: B/brake; arrows/WASD: steer; Escape/F1: settings.'
    Write-Host 'Controller Pak saves are enabled on controller port 1.'
    $playerArgs = @()
    if ($PSBoundParameters.ContainsKey('RomPath')) {
        $playerArgs += (Resolve-Path -LiteralPath $RomPath).Path
    }
    if ($Console) { $playerArgs += '--console' }
    & $player @playerArgs | Out-Default
    exit $LASTEXITCODE
} finally { $env:WDC_WARP = $previousWarp; Pop-Location }
