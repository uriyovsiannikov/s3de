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
set "HARBOR=demo\harbor\scene.c demo\harbor\motion.c demo\harbor\assets.c demo\harbor\wood.c demo\harbor\pier.c demo\harbor\boats.c demo\harbor\banks.c"
set "ALPINE=demo\alpine\foliage.c demo\alpine\ambience.c demo\alpine\props.c demo\alpine\player.c demo\alpine\herd.c demo\alpine\figures.c demo\alpine\valley.c demo\alpine\height.c demo\alpine\forest.c demo\alpine\village.c"
set "LIBS=out\%ENGINE%.lib -ld3d11 -ldxguid -ld3dcompiler_47 -lcabinet -luser32 -lapi-ms-win-core-synch-l1-2-0 -lole32 -lwindowscodecs -luuid -lcrypt32 -ld2d1 -ldwrite -lxinput9_1_0"
set "MODULES=runtime\document runtime\frame runtime\game runtime\camera runtime\audio runtime\bind runtime\terrain runtime\play"
set "MODULES=%MODULES% ai\navmesh ai\astar ai\follow ai\behavior ai\steering"
set "MODULES=%MODULES% animation\pack animation\unpack animation\instance animation\track animation\pose animation\blend"
set "MODULES=%MODULES% animation\player animation\ik"
set "MODULES=%MODULES% assets\obj assets\obj_faces assets\obj_tokens assets\file assets\binary assets\pack assets\import"
set "MODULES=%MODULES% assets\material assets\geometry assets\catalog assets\catalog_disk assets\cook assets\image assets\dds"
set "MODULES=%MODULES% audio\wave audio\mix audio\spatial audio\device"
set "MODULES=%MODULES% core\simd core\bounds8 core\accounting core\arena core\jobs core\worker core\tasks core\background"
set "MODULES=%MODULES% dx11\box dx11\uploads dx11\timing dx11\profile dx11\shadow dx11\textures dx11\animation dx11\mesh dx11\post"
set "MODULES=%MODULES% dx11\post_targets dx11\device dx11\targets dx11\cull_buffers dx11\cache dx11\shaders dx11\hiz dx11\draw"
set "MODULES=%MODULES% dx11\batches dx11\sparks dx11\lines dx11\tiles dx11\graph dx11\frame dx11\readback dx11\dds"
set "MODULES=%MODULES% dx11\resolution dx11\probes dx11\material dx11\geometry dx11\population dx11\population_draw dx11\cascades dx11\instances dx11\skin"
set "MODULES=%MODULES% ecs\groups ecs\world ecs\hierarchy ecs\columns"
set "MODULES=%MODULES% effects\particles"
set "MODULES=%MODULES% game\states game\timers game\prefab game\levels game\saves game\controls game\module game\events"
set "MODULES=%MODULES% gltf\nodes gltf\clips gltf\skin gltf\animated gltf\gltf gltf\access gltf\primitive gltf\buffer"
set "MODULES=%MODULES% gltf\document gltf\json gltf\fields"
set "MODULES=%MODULES% io\archive io\mount io\bundle io\compress io\map io\write io\iocp"
set "MODULES=%MODULES% physics\overlay physics\bounds physics\bvh physics\raycast physics\overlap physics\dynamics"
set "MODULES=%MODULES% physics\character physics\support physics\gjk physics\epa physics\sweep_convex physics\mass"
set "MODULES=%MODULES% physics\fracture physics\vehicle physics\soft physics\manifold physics\contact physics\joint physics\pairs physics\rigid_move physics\rigid_step physics\ragdoll"
set "MODULES=%MODULES% resources\pump resources\refs resources\decode resources\worker resources\budget resources\pressure"
set "MODULES=%MODULES% script\compiler script\pack script\vm script\reload scene\probes scene\document scene\capture scene\legacy scene\paths scene\project scene\files scene\save scene\load"
set "MODULES=%MODULES% terrain\regions terrain\district terrain\land terrain\grid terrain\stream terrain\async"
set "MODULES=%MODULES% ui\widgets ui\draw"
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
if /i "%~1"=="scale" goto scale
if /i "%~1"=="population" goto population
if /i "%~1"=="bench" goto benchmark
if not exist out\assets mkdir out\assets
"%ZIG%" cc %CFLAGS% tools\pack.c %LIBS% -municode -s -o out\s3pack.exe || exit /b 1
"%ZIG%" cc %CFLAGS% tools\content.c tools\pine.c %LIBS% -municode -s -o out\content.exe || exit /b 1
out\content.exe || exit /b 1
copy /y assets\beacon.s3s out\assets\ >nul || exit /b 1
if /i "%~1"=="harbor" goto harbor
if /i "%~1"=="shader-test" goto shader-test
if /i "%~1"=="capture" goto capture
if /i "%~1"=="test" goto test
"%ZIG%" cc %CFLAGS% tools\shaders.c %LIBS% -s -o out\shaders.exe || exit /b 1
out\shaders.exe || exit /b 1
if /i "%~1"=="editor" goto studio
if /i "%~1"=="editor-test" goto studio
if /i "%~1"=="player" goto studio
if /i not "%~1"=="diagnostics" goto studio
call :game || exit /b 1
set "DEMO=S3DE-diagnostics"
"%ZIG%" cc %CFLAGS% demo\main.c demo\quick.c demo\harbor\run.c %HARBOR% demo\alpine\run.c demo\loop.c demo\session.c demo\console.c demo\diagnostics.c demo\scene.c demo\hall.c %ALPINE% demo\flight.c demo\hud.c demo\assets.c demo\surfaces.c demo\input.c %LIBS% -Wl,--subsystem,windows -s -o out\%DEMO%.exe || exit /b 1
exit /b 0
:test
"%ZIG%" cc %CFLAGS% -shared demo\game.c -o out\test1.dll || exit /b 1
"%ZIG%" cc %CFLAGS% -shared demo\game.c -DGAME_SPEED=2 -o out\test2.dll || exit /b 1
set "TESTS="
set "TESTS=%TESTS% tests\nature.c tests\outdoor.c tests\stream.c tests\particles.c tests\animated_glb.c tests\animation.c tests\console.c"
set "TESTS=%TESTS% demo\console.c demo\input.c tests\ui.c tests\script.c tests\game.c tests\test.c tests\physics.c"
set "TESTS=%TESTS% tests\character.c tests\ai.c tests\audio.c tests\motion.c tests\pairs.c tests\mechanics.c tests\rigid.c tests\convex.c"
set "TESTS=%TESTS% tests\iocp.c tests\tasks.c tests\growth.c tests\scene.c tests\hierarchy.c tests\math.c"
set "TESTS=%TESTS% tests\graphics.c tests\limits.c tests\debug.c tests\culling.c tests\gltf.c tests\reload.c"
set "TESTS=%TESTS% tests\catalog.c tests\resources.c tests\hdr.c tests\lens.c tests\regions.c tests\probes.c tests\material.c tests\surface.c tests\assets.c tests\binary.c"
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
"%ZIG%" cc %CFLAGS% tools\population.c tools\geometry.c %LIBS% -o out\population.exe || exit /b 1
out\population.exe
exit /b %errorlevel%

:scale
"%ZIG%" cc %CFLAGS% tools\scale.c tools\timeline.c %ALPINE% %LIBS% -lpsapi -o out\scale.exe || exit /b 1
out\scale.exe driver || exit /b 1
out\scale.exe
exit /b %errorlevel%

:harbor
"%ZIG%" cc %CFLAGS% tools\harbor.c %HARBOR% %LIBS% -o out\harbor.exe || exit /b 1
out\harbor.exe
exit /b %errorlevel%

:studio
set "CFLAGS=%CFLAGS% -DUNICODE -D_UNICODE"
set "SHARED=%HARBOR% %ALPINE% demo\scene.c demo\hall.c demo\assets.c demo\surfaces.c demo\flight.c demo\runtime\controllers.c demo\runtime\capture.c demo\runtime\generated.c demo\runtime\driver.c"
set "EXAMPLES=demo\runtime\starter.c demo\runtime\examples.c demo\quick.c"
if /i "%~1"=="editor" goto players
if /i "%~1"=="editor-test" goto players
if /i "%~1"=="player" goto players
set "DEMO=S3DE"
if /i "%~1"=="preview" set "DEMO=S3DE-preview"
"%ZIG%" cc %CFLAGS% -DS3_SAMPLES -DS3_LAUNCHER %SHARED% %EXAMPLES% player\main.c %LIBS% -s -Wl,--subsystem,windows -o out\%DEMO%.exe || exit /b 1
"out\%DEMO%.exe" --samples || exit /b 1
exit /b 0
:players
"%ZIG%" cc %CFLAGS% player\main.c %LIBS% -s -Wl,--subsystem,windows -o out\Player.exe || exit /b 1
"%ZIG%" cc %CFLAGS% -DS3_SAMPLES %SHARED% player\main.c %LIBS% -s -Wl,--subsystem,windows -o out\SamplePlayer.exe || exit /b 1
if /i "%~1"=="player" exit /b 0
if not exist out\Workspace mkdir out\Workspace
for %%F in (lantern.obj paving.bmp beacon.s3s moth.gltf) do if not exist out\Workspace\%%F copy /y assets\%%F out\Workspace\ >nul
copy /y editor\viewport\*.fx out\ >nul || exit /b 1
set "STUDIO=%EXAMPLES% editor\main.c"
for %%D in (core ui panels viewport gizmos assets commands project build icons tools tests) do (
    for %%F in (editor\%%D\*.c) do call set "STUDIO=%%STUDIO%% %%F"
)
"%ZIG%" cc %CFLAGS% %SHARED% %STUDIO% %LIBS% -lpsapi -lgdi32 -lshell32 -lcomdlg32 -s -Wl,--subsystem,windows -o "out\S3DE Editor.exe" || exit /b 1
"out\S3DE Editor.exe" --samples || exit /b 1
if /i "%~1"=="editor-test" (
    "out\S3DE Editor.exe" --smoke || exit /b 1
    "out\S3DE Editor.exe" --maps-test --samples || exit /b 1
    "out\S3DE Editor.exe" --window-test || exit /b 1
)
exit /b 0
