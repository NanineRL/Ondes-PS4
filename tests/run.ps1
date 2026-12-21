param([switch]$Live,[switch]$Benchmark)
$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$true
Set-Location (Split-Path $PSScriptRoot -Parent)
./setup.ps1 -Tests
$sdl='.tools/SDL2-2.30.11'
$ff='.tools/ffmpeg-5.1.2-full_build-shared'
$zig='.tools/zig-windows-x86_64-0.13.0/zig.exe'
Copy-Item "$sdl/lib/x64/SDL2.dll" build
Copy-Item "$ff/bin/*.dll" build
& "$ff/bin/ffmpeg.exe" -v error -f lavfi -i testsrc2=size=852x480:rate=30 -f lavfi -i sine=frequency=500:sample_rate=48000 -t 2 -c:v libx264 -preset ultrafast -c:a aac -f mpegts -y build/pattern.ts
& "$ff/bin/ffmpeg.exe" -v error -i build/pattern.ts -vf scale=640:360 -c:v libx264 -preset ultrafast -c:a copy -f mpegts -y build/low.ts
& $zig cc tests/check.c -o build/check.exe
./build/check.exe
& $zig cc src/main.c third_party/cJSON.c third_party/qrcodegen.c -Ithird_party "-I$sdl/include" "-I$ff/include" "-L$ff/lib" "$sdl/lib/x64/SDL2.lib" -lavformat -lavcodec -lavutil -lswresample -lswscale -ladvapi32 -lwinhttp -Wno-deprecated-declarations -o build/test.exe
$env:SDL_VIDEODRIVER='dummy'
$env:SDL_AUDIODRIVER='dummy'
./build/test.exe --account-test
./build/test.exe --fixture
if($Live){./build/test.exe; ./build/test.exe --update-test}
if($Benchmark){
    foreach($mode in 'copy','direct'){
        $extra=if($mode -eq 'copy'){'-DBASELINE'}else{'-DDIRECT'}
        & $zig cc -O2 $extra tests/render.c third_party/cJSON.c third_party/qrcodegen.c -Ithird_party "-I$sdl/include" "-I$ff/include" "-L$ff/lib" "$sdl/lib/x64/SDL2.lib" -lavformat -lavcodec -lavutil -lswresample -lswscale -ladvapi32 -lwinhttp -Wno-deprecated-declarations -o "build/$mode.exe"
    }
    foreach($mode in 'copy','direct','direct','copy'){
        Write-Output $mode
        & "./build/$mode.exe"
    }
}
