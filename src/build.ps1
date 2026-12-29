$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    windres --use-temp-file -O coff app.rc app.res
    if ($LASTEXITCODE) { throw 'Resource compilation failed' }
    gcc -std=c11 -Wall -Wextra -Werror -Wno-missing-field-initializers -Os -fno-ident -ffunction-sections -fdata-sections -fno-asynchronous-unwind-tables -fno-unwind-tables -finput-charset=UTF-8 -municode -mwindows -nostdlib -s '-Wl,--gc-sections,--entry=start,--no-insert-timestamp,--dynamicbase,--nxcompat,--high-entropy-va' shelf.c app.res -o '../PromptTap.exe' -lkernel32 -luser32 -lgdi32 -lshell32 -lole32 -luuid -lmsvcrt -lgcc
    if ($LASTEXITCODE) { throw 'Compilation failed' }
    Get-Item -LiteralPath '../PromptTap.exe' | Select-Object FullName,Length
} finally {
    Pop-Location
}
