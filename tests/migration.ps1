$ErrorActionPreference='Stop'
cl /nologo /EHsc /std:c++latest /I. /Ibuild tests/migration.cpp /Fobuild/migration.obj /Febuild/migration.exe
if($LASTEXITCODE){throw 'Migration test compile failed'}
./build/migration.exe ("build/migration-" + [guid]::NewGuid().ToString())
if($LASTEXITCODE){throw 'Migration test failed'}
