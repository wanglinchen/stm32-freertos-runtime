# 构建 runtime（Windows / PowerShell，不依赖 make）
#
#   .\scripts\build.ps1
#
# 产物：build\runtime.elf / runtime.bin / runtime.map
# 打包升级包请用 boot 仓库的工具（镜像格式由 boot 定义）：
#   ..\boot\scripts\pack.ps1 -Bin .\build\runtime.bin
$ErrorActionPreference = 'Stop'

$AppRoot  = Split-Path -Parent $PSScriptRoot
$BuildDir = Join-Path $AppRoot 'build'
$Toolchain = 'D:\ExPrograms\DevelopTool\gcc-arm\bin'

function Resolve-Tool([string]$name) {
    $inPath = Get-Command $name -ErrorAction SilentlyContinue
    if ($inPath) { return $inPath.Source }
    $local = Join-Path $Toolchain "$name.exe"
    if (Test-Path $local) { return $local }
    throw "找不到 $name，请把 arm-none-eabi 工具链加入 PATH 或修改 `$Toolchain"
}

$Gcc     = Resolve-Tool 'arm-none-eabi-gcc'
$Objcopy = Resolve-Tool 'arm-none-eabi-objcopy'
$Size    = Resolve-Tool 'arm-none-eabi-size'

New-Item -ItemType Directory -Force -Path $BuildDir | Out-Null

$Sources = @(
    'apl\app_main.c'
    'bsl\bsl_board.c'
    'bsl\bsl_led.c'
    'hal\hal_gpio.c'
    'hal\hal_time.c'
    'hal\hal_uart.c'
    'project\startup_stm32f429xx.s'
) | ForEach-Object { Join-Path $AppRoot $_ }

$Cflags = @(
    '-mcpu=cortex-m4', '-mthumb', '-mfloat-abi=soft'
    '-std=c11', '-O2', '-g3', '-Wall', '-Wextra'
    '-ffunction-sections', '-fdata-sections'
    "-I$(Join-Path $AppRoot 'apl')"
    "-I$(Join-Path $AppRoot 'bsl')"
    "-I$(Join-Path $AppRoot 'hal')"
    "-I$(Join-Path $AppRoot 'project')"
)

$LdFlags = @(
    '-mcpu=cortex-m4', '-mthumb', '-mfloat-abi=soft'
    "-T$(Join-Path $AppRoot 'project\stm32f429_runtime.ld')"
    '-nostartfiles', '-Wl,--gc-sections'
    "-Wl,-Map=$(Join-Path $BuildDir 'runtime.map')"
    '-specs=nano.specs', '-specs=nosys.specs'
)

$Elf = Join-Path $BuildDir 'runtime.elf'
Write-Host "[build] compiling $($Sources.Count) sources ..." -ForegroundColor Cyan
& $Gcc @Cflags @Sources @LdFlags -o $Elf
if ($LASTEXITCODE -ne 0) { throw "编译失败（exit $LASTEXITCODE）" }

& $Objcopy -O binary $Elf (Join-Path $BuildDir 'runtime.bin')
& $Size $Elf
$binLen = (Get-Item (Join-Path $BuildDir 'runtime.bin')).Length
Write-Host ("[build] runtime.bin = {0} bytes" -f $binLen)
Write-Host "[build] ok -> $BuildDir\runtime.elf" -ForegroundColor Green
