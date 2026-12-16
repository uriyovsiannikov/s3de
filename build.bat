@echo off
setlocal
cd /d "%~dp0"
if not defined ZIG set "ZIG=zig.exe"
if not exist "%ZIG%" where "%ZIG%" >nul 2>nul || for /d %%D in ("%ProgramFiles%\zig-x86_64-windows-*") do if exist "%%D\zig.exe" set "ZIG=%%D\zig.exe"
if not exist out mkdir out
set "ZIG_GLOBAL_CACHE_DIR=%CD%\out\cache"
set "ZIG_LOCAL_CACHE_DIR=%CD%\out\local"
set "CFLAGS=-target x86_64-windows-gnu -std=c17 -Iinclude -Wall -Wextra -Werror -Os -g0"
if /i "%~1"=="perf" goto perf
if /i "%~1"=="game" goto game
set "ENGINE=s3de"
if /i "%~1"=="bench" (
    set "ENGINE=stress"
    set "CFLAGS=%CFLAGS% -DS3_CAPACITY=32768"
)
set "ALPINE=demo\alpine\ambience.c demo\alpine\props.c demo\alpine\player.c demo\alpine\herd.c demo\alpine\figures.c demo\alpine\valley.c demo\alpine\height.c demo\alpine\forest.c demo\alpine\village.c"
set "LIBS=out\%ENGINE%.lib -ld3d11 -ldxguid -ld3dcompiler_47 -luser32 -lole32 -lwindowscodecs -luuid -lcrypt32 -ld2d1 -ldwrite -lxinput9_1_0"
set "MODULES=animation\pack animation\unpack game\states game\timers game\prefab game\levels game\saves game\controls game\module ui\widgets effects\particles game\events"
set "MODULES=%MODULES% animation\instance animation\track gltf\nodes gltf\clips gltf\skin animation\pose gltf\animated gltf\gltf gltf\access gltf\primitive gltf\buffer gltf\document gltf\json gltf\fields"
set "MODULES=%MODULES% resources\pump resources\refs resources\decode resources\worker"
set "MODULES=%MODULES% physics\overlay physics\bounds physics\bvh physics\raycast physics\overlap physics\dynamics physics\character"
set "MODULES=%MODULES% scene\save scene\load"
set "MODULES=%MODULES% io\archive io\bundle io\map io\write"
set "MODULES=%MODULES% assets\obj assets\obj_faces assets\obj_tokens assets\file assets\binary assets\pack assets\import assets\image"
set "MODULES=%MODULES% core\simd core\accounting core\arena core\jobs core\worker"
set "MODULES=%MODULES% ecs\groups ecs\world ecs\hierarchy"
set "MODULES=%MODULES% ui\draw dx11\box dx11\timing dx11\profile dx11\shadow dx11\textures dx11\animation dx11\mesh dx11\post dx11\post_targets dx11\device dx11\targets dx11\cull_buffers dx11\cache dx11\shaders dx11\hiz dx11\draw dx11\batches dx11\sparks dx11\lines dx11\tiles dx11\graph dx11\frame dx11\readback"
set "MODULES=%MODULES% assets\dds"
set "MODULES=%MODULES% dx11\dds"
set "MODULES=%MODULES% resources\budget"
set "MODULES=%MODULES% dx11\population"
set "MODULES=%MODULES% dx11\population_draw"
set "MODULES=%MODULES% dx11\cascades"
set "MODULES=%MODULES% terrain\grid"
set "MODULES=%MODULES% terrain\stream"
set "MODULES=%MODULES% ecs\columns"
set "MODULES=%MODULES% dx11\instances"
set "MODULES=%MODULES% core\tasks"
set "MODULES=%MODULES% io\iocp"
set "MODULES=%MODULES% core\background"
set "MODULES=%MODULES% terrain\async"
set "MODULES=%MODULES% physics\support"
set "MODULES=%MODULES% physics\gjk"
set "MODULES=%MODULES% physics\epa"
set "MODULES=%MODULES% physics\sweep_convex"
set "MODULES=%MODULES% physics\mass"
set "MODULES=%MODULES% physics\contact"
set "MODULES=%MODULES% physics\joint"
set "MODULES=%MODULES% physics\rigid_move physics\rigid_step"
set "MODULES=%MODULES% physics\ragdoll"
set "MODULES=%MODULES% dx11\skin"
set "MODULES=%MODULES% animation\blend"
set "MODULES=%MODULES% animation\player"
set "MODULES=%MODULES% animation\ik"
set "MODULES=%MODULES% audio\wave"
set "MODULES=%MODULES% audio\mix"
set "MODULES=%MODULES% audio\spatial"
set "MODULES=%MODULES% audio\device"
set "MODULES=%MODULES% ai\navmesh"
set "MODULES=%MODULES% ai\astar ai\follow"
set "MODULES=%MODULES% ai\behavior ai\steering"
set "OBJECTS="
set /a INDEX=0
for %%M in (%MODULES%) do (
    set /a INDEX+=1 >nul
    call "%ZIG%" cc %CFLAGS% -c src\%%M.c -o out\%ENGINE%-%%INDEX%%-%%~nxM.obj || exit /b 1
    call set "OBJECTS=%%OBJECTS%% out\%ENGINE%-%%INDEX%%-%%~nxM.obj"
)
if exist out\%ENGINE%.lib del out\%ENGINE%.lib
"%ZIG%" ar rcs out\%ENGINE%.lib %OBJECTS% || exit /b 1
copy /y shaders\*.hlsl* out\ >nul || exit /b 1
if /i "%~1"=="population" goto population
if /i "%~1"=="bench" goto benchmark
if not exist out\assets mkdir out\assets
"%ZIG%" cc %CFLAGS% tools\pack.c %LIBS% -municode -s -o out\s3pack.exe || exit /b 1
"%ZIG%" cc %CFLAGS% tools\incremental.c -municode -s -o out\current.exe || exit /b 1
out\current.exe out\assets\lantern.s3mesh assets\lantern.obj src\assets\pack.c tools\pack.c || (
    out\s3pack.exe mesh assets\lantern.obj out\assets\lantern.s3mesh || exit /b 1
)
out\current.exe out\assets\paving.s3tex assets\paving.bmp src\assets\pack.c tools\pack.c || (
    out\s3pack.exe texture assets\paving.bmp out\assets\paving.s3tex || exit /b 1
)
out\current.exe out\assets\moth.s3rig assets\moth.gltf src\animation\pack.c src\animation\disk.h tools\pack.c || (
    out\s3pack.exe rig assets\moth.gltf out\assets\moth.s3rig || exit /b 1
)
set "CONTENT=out\assets\lantern.s3mesh out\assets\paving.s3tex out\assets\moth.s3rig"
out\current.exe out\assets\demo.s3pak %CONTENT% src\io\bundle.c || (
    out\s3pack.exe pak out\assets\demo.s3pak %CONTENT% || exit /b 1
)
if /i "%~1"=="shader-test" goto shader-test
if /i "%~1"=="capture" goto capture
if /i "%~1"=="test" goto test
call :game || exit /b 1
set "DEMO=S3DE"
if /i "%~1"=="preview" set "DEMO=S3DE-preview"
"%ZIG%" cc %CFLAGS% demo\main.c demo\alpine\run.c demo\loop.c demo\session.c demo\console.c demo\diagnostics.c demo\scene.c demo\hall.c %ALPINE% demo\flight.c demo\hud.c demo\assets.c demo\surfaces.c demo\input.c %LIBS% -Wl,--subsystem,windows -s -o out\%DEMO%.exe || exit /b 1
exit /b 0
:test
"%ZIG%" cc %CFLAGS% -shared demo\game.c -o out\test1.dll || exit /b 1
"%ZIG%" cc %CFLAGS% -shared demo\game.c -DGAME_SPEED=2 -o out\test2.dll || exit /b 1
set "TESTS=tests\outdoor.c tests\stream.c tests\particles.c tests\animated_glb.c tests\animation.c tests\console.c demo\console.c demo\input.c tests\ui.c tests\game.c tests\test.c tests\physics.c tests\character.c tests\ai.c tests\audio.c tests\motion.c tests\rigid.c tests\convex.c tests\iocp.c tests\tasks.c tests\growth.c tests\scene.c tests\hierarchy.c tests\math.c"
set "TESTS=%TESTS% tests\graphics.c tests\limits.c tests\debug.c tests\culling.c tests\gltf.c tests\reload.c"
set "TESTS=%TESTS% tests\resources.c tests\hdr.c tests\surface.c tests\assets.c tests\binary.c"
"%ZIG%" cc %CFLAGS% %TESTS% %LIBS% -o out\test.exe || exit /b 1
out\test.exe
exit /b %errorlevel%
:capture
"%ZIG%" cc %CFLAGS% tests\capture.c demo\scene.c demo\hall.c %ALPINE% demo\flight.c demo\hud.c demo\assets.c demo\surfaces.c %LIBS% -o out\capture.exe || exit /b 1
out\capture.exe %2 %3
exit /b %errorlevel%
:benchmark
"%ZIG%" cc %CFLAGS% tools\bench.c %LIBS% -o out\bench.exe || exit /b 1
out\bench.exe %2
exit /b %errorlevel%
:shader-test
if not exist out\shader-test mkdir out\shader-test
copy /y shaders\*.hlsl* out\shader-test\ >nul || exit /b 1
"%ZIG%" cc %CFLAGS% tests\shader_reload.c %LIBS% -o out\shader-test\reload.exe || exit /b 1
out\shader-test\reload.exe
exit /b %errorlevel%
:game
"%ZIG%" cc %CFLAGS% -shared demo\game.c -s -o out\game.dll
exit /b %errorlevel%
:perf
call "%~f0" bench %2 || exit /b 1
"%ZIG%" cc %CFLAGS% tools\regression.c -s -o out\regression.exe || exit /b 1
set "METRIC=benchmark"
if /i "%~2"=="gpu" set "METRIC=hardware"
out\regression.exe out\ref-%METRIC%.csv out\%METRIC%.csv
exit /b %errorlevel%
:population
"%ZIG%" cc %CFLAGS% tools\population.c %LIBS% -o out\population.exe || exit /b 1
out\population.exe
exit /b %errorlevel%
