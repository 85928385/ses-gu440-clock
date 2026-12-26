# Run on an already unlocked GU440 F32. No full chip erase.
[CmdletBinding()]
param(
    [switch]$PrepareNfc,
    [switch]$Replace,
    [switch]$Classic,
    [switch]$Js,
    [string]$ToolPath
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$tool=if ($ToolPath) { $ToolPath } else { Join-Path $root '../../CherryDAP/tools/cc2510.py' }
function Write-Gu440Application([string]$name,[bool]$update) {
    $image=Join-Path $root "releases/cc2510/$name"
    $options=@("flash","--drive-reset",$image)
    if ($update) {$options+='--replace'}
    python $tool @options
    if ($LASTEXITCODE -ne 0) {throw "Failed to program $name"}
}
if ($PrepareNfc) {
    Write-Gu440Application 'prepare.bin' $Replace.IsPresent
    Start-Sleep -Seconds 2
    $report=python $tool report --drive-reset
    $report | Write-Output
    if ($LASTEXITCODE -ne 0 -or !($report -match '^47 (77|02) .* e1 10 6d 00 .. .. .. .. 00 00 00 00 00 ff ')) {
        throw 'Unexpected NTAG layout or NFC provisioning failed. Check report.'
    }
}
if ($Classic -and $Js) {
    throw 'Cannot use -Classic and -Js together.'
}
$target=if ($Classic) { 'clock.bin' } elseif ($Js) { 'canvas-js.bin' } else { 'canvas.bin' }
Write-Gu440Application $target ($Replace.IsPresent -or $PrepareNfc.IsPresent)
