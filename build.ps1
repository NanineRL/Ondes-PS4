$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$true
Set-Location $PSScriptRoot
$env:DOTNET_ROLL_FORWARD='Major'
$sdk=(Resolve-Path '.tools/OpenOrbis/PS4Toolchain').Path
$av=(Resolve-Path '.tools/opt/pacbrew/ps4/openorbis/usr').Path
$env:OO_PS4_TOOLCHAIN=$sdk
$env:Path="C:\Program Files\LLVM\bin;$sdk\bin\windows;"+$env:Path
$titleID='ONDE00001'
$contentID="IV0000-$($titleID)_00-ONDESLIVE0000001"
$stage='build/pkg'
New-Item -ItemType Directory -Force $stage,"$stage/sce_sys/about","$stage/sce_module","$stage/assets",dist | Out-Null
Copy-Item assets/icon0.png "$stage/sce_sys/"
Copy-Item assets/font.bin "$stage/assets/"
Copy-Item "$sdk/samples/SDL2/sce_sys/about/right.sprx" "$stage/sce_sys/about/"
Copy-Item "$sdk/samples/SDL2/sce_module/*.prx" "$stage/sce_module/"
$flags=@('--target=x86_64-pc-freebsd12-elf','-O2','-fPIC','-funwind-tables','-std=gnu11','-Wall','-Wextra','-isysroot',$sdk,'-isystem',"$sdk/include",'-isystem',"$av/include",'-Ithird_party','-c')
clang @flags -DNDEBUG third_party/qrcodegen.c -o build/qr.o
clang @flags src/main.c -o build/main.o
clang @flags third_party/cJSON.c -o build/cJSON.o
ld.lld -m elf_x86_64 -pie --script "$sdk/link.x" --eh-frame-hdr -L "$sdk/lib" -L "$av/lib" "$sdk/lib/crt1.o" build/main.o build/qr.o build/cJSON.o -lSDL2 -lavformat -lavcodec -lswresample -lswscale -lavutil -lbz2 -lz -lc -lkernel -lSceSaveData -lSceUserService -lSceVideoOut -lSceAudioOut -lScePad -lSceSysmodule -lSceNet -lSceSsl -lSceHttp "$sdk/lib/libclang_rt.builtins-x86_64.a" -o build/ondes.elf
Push-Location $stage
try{
    create-fself.exe -in ../ondes.elf -out ../ondes.oelf --eboot eboot.bin --paid 0x3800000000000011
    $sfo='sce_sys/param.sfo'
    PkgTool.Core.exe sfo_new $sfo
    foreach($k in 'APP_TYPE','ATTRIBUTE','DOWNLOAD_DATA_SIZE','SYSTEM_VER'){
        $v=if($k -eq 'APP_TYPE'){1}else{0}
        PkgTool.Core.exe sfo_setentry $sfo $k --type Integer --maxsize 4 --value $v
    }
    $entries=@{APP_VER=@(8,'01.53');VERSION=@(8,'01.53');CATEGORY=@(4,'gd');CONTENT_ID=@(48,$contentID);TITLE=@(128,'Ondes - Twitch');TITLE_ID=@(12,$titleID)}
    foreach($k in $entries.Keys){
        PkgTool.Core.exe sfo_setentry $sfo $k --type Utf8 --maxsize $entries[$k][0] --value $entries[$k][1]
    }
    create-gp4.exe -out pkg.gp4 "--content-id=$contentID" --files "eboot.bin sce_sys/about/right.sprx sce_sys/param.sfo sce_sys/icon0.png sce_module/libc.prx sce_module/libSceFios2.prx assets/font.bin"
    PkgTool.Core.exe pkg_build pkg.gp4 .
    PkgTool.Core.exe pkg_validate "$contentID.pkg"
    Copy-Item "$contentID.pkg" "../../dist/Ondes-PS4.pkg"
}finally{Pop-Location}
Get-FileHash dist/Ondes-PS4.pkg
