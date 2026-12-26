# Build the firmware. Use -Flash to also program the board.
param([switch]$Flash)
$ErrorActionPreference = 'Stop'
$plug = 'C:\ST\STM32CubeIDE_2.1.1\STM32CubeIDE\plugins'
$gcc  = (Get-ChildItem "$plug\*gnu-tools-for-stm32*win32*\tools\bin\arm-none-eabi-gcc.exe")[0].FullName
$prog = (Get-ChildItem "$plug\*cubeprogrammer.win32*\tools\bin\STM32_Programmer_CLI.exe")[0].FullName
Push-Location $PSScriptRoot
try {
    & $gcc -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard -O2 -ffast-math -Wall `
        -ffunction-sections -fdata-sections '-Wl,--gc-sections' --specs=nano.specs --specs=nosys.specs `
        -nostartfiles -T link.ld main.c synth.c text.c -lm -o speech.elf
    if ($LASTEXITCODE) { throw 'build failed' }
    & ($gcc -replace 'gcc\.exe$', 'size.exe') speech.elf
    if ($Flash) {
        & $prog -c port=SWD mode=UR -w speech.elf -v -rst
        if ($LASTEXITCODE) { throw 'flash failed' }
    }
} finally { Pop-Location }
