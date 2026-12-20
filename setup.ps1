param([switch]$Tests)
$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$true
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force .tools,build | Out-Null
function Install-LocalArchive($Uri,$Name,$Hash,$Check,[switch]$Pac){
    if(Test-Path -LiteralPath ".tools/$Check"){return}
    $file=".tools/$Name"
    curl.exe -fsSL --retry 2 $Uri -o $file
    if((Get-FileHash $file).Hash -ne $Hash){throw "SHA256 incorrect pour $Name"}
    if($Pac){tar -xf $file -C .tools opt}else{tar -xf $file -C .tools}
    if(!(Test-Path -LiteralPath ".tools/$Check")){throw "Fichier absent après extraction de $Name"}
}
Install-LocalArchive 'https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/download/v0.5.4/toolchain-llvm-18.tar.gz' 'sdk.tar.gz' '3C7CD5BB593CA74FA1C13FD59F3938DC0FC07985167F7275063019E63ABE4526' 'OpenOrbis/PS4Toolchain/bin/windows/create-fself.exe'
$packages=@{
    'ffmpeg-5.0-5'=@('84AC95ED3F66AEAD48B21EC8B2213A58C06C82E0168450FAE9E0E49EBA7AECFB','libavcodec.a')
    'bzip2-1.0.6-3'=@('DE5E4B3441326B47C9E57693D7E86BC837070C6AF4581D60CCDBDB6230F3FFCB','libbz2.a')
    'zlib-1.3.1-2'=@('2B082D25F34D923E2FD35E0B5F29B19E142E263DA4380665BB0E80F0A6378700','libz.a')
}
foreach($key in $packages.Keys){
    $name="ps4-openorbis-$key-any.pkg.tar.xz"
    $check='opt/pacbrew/ps4/openorbis/usr/lib/'+$packages[$key][1]
    Install-LocalArchive "https://pacman.mydedibox.fr/pacbrew/packages/$name" $name $packages[$key][0] $check -Pac
}
if($Tests){
    Install-LocalArchive 'https://ziglang.org/download/0.13.0/zig-windows-x86_64-0.13.0.zip' 'zig.zip' 'D859994725EF9402381E557C60BB57497215682E355204D754EE3DF75EE3C158' 'zig-windows-x86_64-0.13.0/zig.exe'
    Install-LocalArchive 'https://github.com/GyanD/codexffmpeg/releases/download/5.1.2/ffmpeg-5.1.2-full_build-shared.zip' 'ff.zip' 'BBFA11CD2FA7EEE47CA23A32F0AE8743D65BB9D37A8E3847B8CD23ACCFCC2A31' 'ffmpeg-5.1.2-full_build-shared/bin/ffmpeg.exe'
    Install-LocalArchive 'https://github.com/libsdl-org/SDL/releases/download/release-2.30.11/SDL2-devel-2.30.11-VC.zip' 'sdl.zip' '6E524B5F0E3ECD9FE3B439336B5E7C3FE597E8823E8E62C8E3074D335E9CA7D9' 'SDL2-2.30.11/lib/x64/SDL2.lib'
}
