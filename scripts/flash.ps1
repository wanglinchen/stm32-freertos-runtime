# 用 OpenOCD + CMSIS-DAP 把 runtime 装到板子上（三种模式，对应三种真实场景）
#
#   .\scripts\flash.ps1                     # 默认 upgrade：打包 -> 写 staging 区 -> 等 boot 启动时安装
#   .\scripts\flash.ps1 -Mode install       # 打包 -> 直接把"带头镜像"写到 app 区（不经 staging，boot 直接能跳）
#   .\scripts\flash.ps1 -Mode elf           # 只把 runtime.elf 写进 app（调试器直跑用；boot 不会认它）
#   .\scripts\flash.ps1 -DryRun             # 只打印将要执行的命令
#   .\scripts\flash.ps1 -Variant release -NoBuild
#
# 为什么默认不是"烧 elf"：
#   boot 跳转前要校验 A 槽 0x08020000 处的 128 B 镜像头（magic/size/crc/向量）。
#   裸 elf 只覆盖 0x08020080 之后的 payload，头还是旧的或全 FF，boot 会判定
#   "app image invalid, halt"（蓝灯快闪）。所以要经 boot 启动，必须烧**带头**的镜像。
#
# 地址约定（docs\arch\01-partition-and-image.md 与 boot/fml/fml_image.h 一致）：
#   boot   0x08000000 扇区 0-3   64 KB
#   app    0x08020000 扇区 5-10 896 KB（前 128 B 是镜像头，代码从 0x08020080 起）
#   staging 0x080E0000 扇区 11  128 KB（待安装的升级包）
#
# 注意：这里**不**整片擦除（那会把 boot 一起擦掉），只动 app / staging 扇区。
# 重烧 boot 请用 ..\boot\scripts\boot.py flash（boot 仓的 Python 脚本）。
param(
    [ValidateSet('upgrade', 'install', 'elf')][string]$Mode = 'upgrade',
    [string]$Variant = 'userdebug',
    [string]$UpdateBin,
    [switch]$NoBuild,
    [switch]$DryRun
)
$ErrorActionPreference = 'Stop'

$AppRoot  = Split-Path -Parent $PSScriptRoot
$RepoRoot = Split-Path -Parent $AppRoot
$BinDir   = Join-Path $AppRoot "build\$Variant\objects\target\bin"
$RuntimeBin = Join-Path $BinDir 'runtime.bin'
$RuntimeElf = Join-Path $BinDir 'runtime.elf'
$BootPy  = Join-Path $RepoRoot 'boot\scripts\boot.py'
$Python  = (Get-Command python -ErrorAction SilentlyContinue).Source

$AppBase     = '0x08020000'   # 带头镜像 -> A 槽起点（头 128 B + payload）
$StagingBase = '0x080E0000'   # 带头镜像 -> staging 区起点

# ---------------------------------------------------------------- 1. 产物
if (-not $NoBuild -and -not (Test-Path $RuntimeBin)) {
    Write-Host "[flash] 没有找到 runtime.bin，先构建" -ForegroundColor Cyan
    & (Join-Path $PSScriptRoot 'build.ps1') -Variant $Variant
    if ($LASTEXITCODE -ne 0) { throw '构建失败' }
}
if (-not (Test-Path $RuntimeBin)) { throw "找不到 $RuntimeBin" }

# ---------------------------------------------------------------- 2. 打包
$Image = $null
if ($Mode -in @('upgrade', 'install')) {
    if (-not $UpdateBin) { $UpdateBin = Join-Path $BinDir 'update.bin' }
    if (-not (Test-Path $BootPy)) { throw "找不到打包脚本 $BootPy（boot 仓库缺失？）" }
    if (-not $Python) { throw "找不到 python：boot.py 需要 Python 3" }
    Write-Host "[flash] 打包: $RuntimeBin -> $UpdateBin" -ForegroundColor Cyan
    & $Python $BootPy pack -b $RuntimeBin -o $UpdateBin
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $UpdateBin)) { throw '打包失败' }
    $Image = $UpdateBin
}

# ---------------------------------------------------------------- 3. OpenOCD
$Cands = @(
    (Join-Path $RepoRoot 'tools\flash\win_x86_64\openocd\bin\openocd.exe'),
    'D:\ExPrograms\DevelopTool\Openocd\bin\openocd.exe'
)
$OpenOcd = $Cands | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $OpenOcd) { throw "找不到 openocd.exe，找过：`n$($Cands -join "`n")" }

$ScriptsDir = Join-Path (Split-Path -Parent (Split-Path -Parent $OpenOcd)) 'scripts'
if (-not (Test-Path $ScriptsDir)) { $ScriptsDir = 'D:\ExPrograms\DevelopTool\Openocd\openocd\scripts' }
if (-not (Test-Path $ScriptsDir)) { throw "找不到 OpenOCD 的 scripts 目录: $ScriptsDir" }

# OpenOCD 是 Tcl 解释器，Windows 路径里的 \ 会被当转义符，统一换成 /
function ConvertTo-OcdPath([string]$p) { return ($p -replace '\\', '/') }

$lines = @('reset halt')
if ($Image) { $Image = ConvertTo-OcdPath $Image }
switch ($Mode) {
    'upgrade' {
        # boot 下次上电时：蓝灯常亮 3 s -> 擦 app -> 搬运 -> 回读校验 -> 跳转
        $lines += "flash write_image erase {$Image} $StagingBase"
        $lines += "verify_image {$Image} $StagingBase"
    }
    'install' {
        # 直接把带头镜像铺到 app 区：跳过 staging，boot 校验通过就直接跳
        $lines += "flash write_image erase {$Image} $AppBase"
        $lines += "verify_image {$Image} $AppBase"
    }
    'elf' {
        if (-not (Test-Path $RuntimeElf)) { throw "找不到 $RuntimeElf" }
        # 只覆盖 payload，不动 128 B 镜像头 -> 经 boot 启动会被判 invalid
        $lines += "program {$(ConvertTo-OcdPath $RuntimeElf)} verify"
    }
}
# 本机安全策略不允许脚本发 reset run / shutdown，烧完由人手动按 RESET。
$lines += 'reset halt'

$ocdArgs = @('-s', $ScriptsDir, '-f', 'interface/cmsis-dap.cfg', '-f', 'target/stm32f4x.cfg', '-c', 'init') +
           ($lines | ForEach-Object { @('-c', $_) })

if ($DryRun) {
    Write-Host 'OpenOCD 命令：' -ForegroundColor Cyan
    Write-Host ("& `"$OpenOcd`" " + ($ocdArgs -join ' '))
    return
}

Write-Host "[flash] mode=$Mode openocd=$OpenOcd" -ForegroundColor Cyan
& $OpenOcd @ocdArgs
if ($LASTEXITCODE -ne 0) {
    throw "烧录失败（exit $LASTEXITCODE）。常见原因：板子未上电、SWDIO/SWCLK/GND 未接、芯片被复位拉住。"
}

switch ($Mode) {
    'upgrade' { Write-Host '[flash] ok，按 RESET：蓝灯常亮 3 s -> 安装 -> 绿灯 1 Hz 接管' -ForegroundColor Green }
    'install' { Write-Host '[flash] ok，按 RESET：boot 校验镜像头后直接跳转（绿灯 1 Hz）' -ForegroundColor Green }
    'elf'     { Write-Host '[flash] ok（调试器直跑模式）。经 boot 启动会判 invalid，除非另外写了镜像头' -ForegroundColor Yellow }
}
