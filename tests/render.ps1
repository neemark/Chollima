$ErrorActionPreference='Stop'
cl /nologo /EHsc /std:c++latest /I. /Ibuild tests/render.cpp /Fobuild/render.obj /Febuild/render.exe user32.lib gdi32.lib opengl32.lib
if($LASTEXITCODE){throw 'Test compile failed'}
./build/render.exe
if($LASTEXITCODE){throw "OpenGL test failed $LASTEXITCODE"}
