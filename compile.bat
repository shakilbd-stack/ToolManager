@echo off
setlocal
call "H:\flutterProduct\VC\Auxiliary\Build\vcvarsall.bat" x64
if not exist resource.res (
    rc resource.rc
)
cl /utf-8 /EHsc /O2 /W3 /DUNICODE /D_UNICODE main.cpp resource.res user32.lib gdi32.lib shell32.lib ole32.lib comctl32.lib comdlg32.lib shlwapi.lib /Fe:ToolManager.exe
if %ERRORLEVEL% EQU 0 (
    echo Build successful!
) else (
    echo Build failed!
)
endlocal
