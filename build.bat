@echo off
REM Cach dung:  build.bat hello     -> compile hello.cpp -> hello.exe
REM             build.bat main      -> compile main.cpp  -> main.exe
REM             build.bat           -> mac dinh build main.cpp

set NAME=%1
if "%NAME%"=="" set NAME=main

set RAYLIB=C:\Users\nguye\scoop\apps\raylib-mingw\current\raylib-6.0_win64_mingw-w64

REM Copy raylib.dll vao thu muc nay (chi can lam 1 lan)
if not exist raylib.dll copy "%RAYLIB%\lib\raylib.dll" raylib.dll >nul

g++ %NAME%.cpp -o %NAME%.exe ^
  -I"%RAYLIB%\include" ^
  -L"%RAYLIB%\lib" ^
  -lraylibdll -lopengl32 -lgdi32 -lwinmm

if %errorlevel%==0 (
    echo.
    echo === Build OK: %NAME%.exe ===
    echo Chay bang lenh:  %NAME%.exe
)
