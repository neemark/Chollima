$ErrorActionPreference='Stop'
Push-Location (Split-Path $PSScriptRoot -Parent)
try {
    New-Item -ItemType Directory -Force build | Out-Null
    cl /nologo /EHsc /std:c++latest /I. tests/echo_test.cpp Echo.cpp /Fobuild\ /Febuild/echo.exe
    if($LASTEXITCODE){throw 'Echo compile failed'}
    ./build/echo.exe
    if($LASTEXITCODE){throw 'Echo test failed'}
    ./tests/migration.ps1
    ./tests/palette.ps1
    ./tests/render.ps1
} finally { Pop-Location }
