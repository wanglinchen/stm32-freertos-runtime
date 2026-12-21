# 构建 runtime（Windows / PowerShell）—— make 的薄封装
#
#   .\scripts\build.ps1                 # userdebug：生成 Kconfig/Makefile -> 配置 -> 编译 -> 链接
#   .\scripts\build.ps1 -Variant release
#   .\scripts\build.ps1 -Slot b         # 链接到 B 槽（0x08080080），产物 runtime-b.bin
#   .\scripts\build.ps1 -Check          # 只跑分层/生成物一致性检查
#   .\scripts\build.ps1 -Clean          # 清 build\<variant>\objects
#   .\scripts\build.ps1 -Jobs 8
#
# 真正的构建规则在 runtime\Makefile + scripts\build\build.py，本脚本只负责
# 找到 msys 的 make（Windows 侧没有 POSIX sh，Makefile 里的 if/cp 都靠它）并把参数传对。
#
# 产物：build\<variant>\objects\target\bin\runtime.elf / runtime.bin      （-Slot a）
#       build\<variant>\objects\target\bin\runtime-b.elf / runtime-b.bin  （-Slot b）
param(
    [string]$Variant = 'userdebug',
    [int]$Jobs = 4,
    [ValidateSet('a', 'b')]
    [string]$Slot = 'a',
    [switch]$Check,
    [switch]$Clean,
    [switch]$NoGenerate
)
$ErrorActionPreference = 'Stop'

$AppRoot = Split-Path -Parent $PSScriptRoot
$Python  = 'python'

function Resolve-Make {
    $cands = @(
        'D:\ExPrograms\DevelopTool\msys64\usr\bin\make.exe'
        'C:\msys64\usr\bin\make.exe'
        (Join-Path $env:USERPROFILE 'scoop\apps\make\current\bin\make.exe')
    )
    foreach ($c in $cands) { if (Test-Path $c) { return $c } }
    $inPath = Get-Command make -ErrorAction SilentlyContinue
    if ($inPath) { return $inPath.Source }
    throw '找不到 make。本工程需要 msys 的 make（配方里用 POSIX sh），请安装 msys2 或把 make 加入 PATH。'
}

$Make = Resolve-Make

if ($Clean) {
    & $Python (Join-Path $AppRoot 'scripts\build\build.py') clean
    & $Make -C $AppRoot clean "BUILD_VARIANT=$Variant"
    return
}

if ($Check) {
    & $Python (Join-Path $AppRoot 'scripts\build\build.py') check
    exit $LASTEXITCODE
}

if (-not $NoGenerate) {
    & $Python (Join-Path $AppRoot 'scripts\build\build.py') update
    if ($LASTEXITCODE -ne 0) { throw '生成 Kconfig/Makefile 失败' }
}

& $Make -C $AppRoot "BUILD_VARIANT=$Variant" "SLOT=$Slot" "-j$Jobs"
if ($LASTEXITCODE -ne 0) { throw "构建失败（exit $LASTEXITCODE）" }

$Name = if ($Slot -eq 'b') { 'runtime-b.bin' } else { 'runtime.bin' }
$Bin = Join-Path $AppRoot "build\$Variant\objects\target\bin\$Name"
if (Test-Path $Bin) {
    Write-Host ("[build] ok -> {0} ({1} bytes)" -f $Bin, (Get-Item $Bin).Length) -ForegroundColor Green
}
