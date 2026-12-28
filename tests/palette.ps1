$ErrorActionPreference='Stop'
cl /nologo /EHsc /std:c++latest /I. /Ibuild tests/palette.cpp /Fobuild/paneltest.obj /Febuild/paneltest.exe
if($LASTEXITCODE){throw 'Panel test compile failed'}
./build/paneltest.exe
if($LASTEXITCODE){throw "Panel test failed $LASTEXITCODE"}


cl /nologo /EHsc /std:c++latest /DGEODE_IS_ANDROID /I. /Ibuild tests/palette.cpp /Fobuild/touchtest.obj /Febuild/touchtest.exe
if($LASTEXITCODE){throw 'Android selection simulation compile failed'}
./build/touchtest.exe
if($LASTEXITCODE){throw 'Android selection simulation failed'}
