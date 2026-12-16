@echo off
setlocal
cd /d "%~dp0"
if not defined ZIG set "ZIG=zig.exe"
if not exist "%ZIG%" where "%ZIG%" >nul 2>nul || for /d %%D in ("%ProgramFiles%\zig-x86_64-windows-*") do if exist "%%D\zig.exe" set "ZIG=%%D\zig.exe"
if not exist out mkdir out
set "ZIG_GLOBAL_CACHE_DIR=%CD%\out\cache"
set "ZIG_LOCAL_CACHE_DIR=%CD%\out\local"
set "CFLAGS=-target x86_64-windows-gnu -std=c17 -Iinclude -Wall -Wextra -Werror -Os -g0"
set "LIBS=out\s3de.lib -ld3d11 -ldxguid -ld3dcompiler_47 -luser32"
"%ZIG%" cc %CFLAGS% -c src\core.c -o out\core.obj || exit /b 1
"%ZIG%" cc %CFLAGS% -c src\render.c -o out\render.obj || exit /b 1
"%ZIG%" ar rcs out\s3de.lib out\core.obj out\render.obj || exit /b 1
copy /y src\forward.hlsl out\forward.hlsl >nul || exit /b 1
if /i "%~1"=="test" goto test
"%ZIG%" cc %CFLAGS% demo\main.c %LIBS% -Wl,--subsystem,windows -s -o out\S3DE.exe || exit /b 1
exit /b 0
:test
"%ZIG%" cc %CFLAGS% tests\test.c %LIBS% -o out\test.exe || exit /b 1
out\test.exe
exit /b %errorlevel%

