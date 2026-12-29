$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$mini = (Get-ChildItem -LiteralPath $root -Filter '*Mini.cmd').FullName
$body = [IO.File]::ReadAllText($mini).Split('"')[-2]
$scratch = New-Item -ItemType Directory -Path (Join-Path $PSScriptRoot ([guid]::NewGuid().ToString()))
$body = $body.Replace('$w.SpecialFolders(''Desktop'')', '$scratch.FullName')
if ($body -match 'SpecialFolders') {throw 'Shortcut location was not isolated'}
$code = [scriptblock]::Create($body)
$env:z = $mini
$script:value = '测试内容 A'+[Environment]::NewLine+'第三行 📝'
function Get-Clipboard { param([switch]$Raw) $script:value }
function Set-Clipboard { param([string]$Value) $script:copied=$Value }
function Out-GridView {
    param([Parameter(ValueFromPipeline)]$Row, $Title, $OutputMode)
    process {
        $script:titleSeen=$Title
        if ($Row.ID -eq $script:choose) { $Row }
    }
}
Push-Location $scratch
try {
    $null=New-Item -ItemType Directory -Path prompts
    $script:choose=0
    & $code
    if (@(Get-ChildItem prompts).Count -ne 1) {throw 'Add failed'}
    $first=$script:value
    Start-Sleep -Milliseconds 120
    $script:value='测试内容 B'
    & $code
    if (@(Get-ChildItem prompts).Count -ne 2) {throw 'Second add failed'}
    $script:choose=3
    Start-Sleep -Milliseconds 120
    & $code
    if ($script:copied -ne $first) {throw 'Copy mismatch'}
    $script:choose=2
    $script:copied=$null
    & $code
    if ($script:copied -ne $first) {throw 'MRU failed'}
    Start-Sleep -Milliseconds 120
    $tag = "#!PT1" + [char]9 + "T" + [char]9 + "研究" + [char]9 + "测试"
    [IO.File]::WriteAllText((Join-Path $scratch.FullName 'prompts\sample.txt'),$tag+[Environment]::NewLine+'{date} 示例')
    & $code
    if ($script:copied -ne '{date} 示例') {throw 'Mini exposed metadata or expanded a variable'}
    Set-Content -LiteralPath prompttap.ini -Value @('[ui]', 'language=en') -Encoding ascii
    & $code
    if ($script:titleSeen -notmatch 'Copy raw text' -or $script:copied -ne '{date} 示例') {throw 'Mini English UI failed'}
    $script:choose=1
    & $code
    $lnk=(Get-ChildItem -LiteralPath $scratch -Filter '*.lnk').FullName
    $shortcut=(New-Object -ComObject WScript.Shell).CreateShortcut($lnk)
    if ($shortcut.TargetPath -ne $mini -or $shortcut.Hotkey -notmatch 'J') {throw 'Link mismatch'}
    Write-Output "PASS mock grid, add, copy, MRU, test link $($shortcut.Hotkey)"
} finally {
    Pop-Location
    if ($scratch.Parent.FullName -eq $PSScriptRoot -and $scratch.Name -match '^[\da-f-]{36}$') {
        Remove-Item -LiteralPath $scratch.FullName -Force -Recurse
    }
}
