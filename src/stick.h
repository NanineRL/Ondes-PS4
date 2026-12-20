#pragma once
#ifndef _WIN32
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#endif
static int direction(int x,int y,Uint32 now){
    static int held;
    static Uint32 repeatAt;
    int a=abs(x),b=abs(y),mag=a>b?a:b;
    if(mag<9500){held=0;return 0;}
    if(mag<16000&&!held)return 0;
    int dir=a>b?(x<0?15:16):(y<0?13:14);
    if(held&&abs(a-b)<4300)dir=held;
    if(dir!=held){
        held=dir;repeatAt=now+350;return dir;
    }
    if((Sint32)(now-repeatAt)<0)return 0;
    repeatAt=now+(playing&&!qualityMenu?280:mag>27000?115:185);
    return dir;
}
static int read_stick(SDL_Joystick *pad,Uint32 now){
    if(!pad)return direction(0,0,now);
#ifndef _WIN32
    // SDL-PS4 can omit samples at rest. Read the actual center position.
    static int handle=-1;
    if(handle<0){
        int user;
        if(sceUserServiceGetInitialUser(&user)>=0)handle=scePadGetHandle(user,ORBIS_PAD_PORT_TYPE_STANDARD,0);
    }
    OrbisPadData data={0};
    if(handle>=0&&scePadReadState(handle,&data)>=0&&data.connected)
        return direction(((int)data.leftStick.x-128)*256,((int)data.leftStick.y-128)*256,now);
    handle=-1;return direction(0,0,now);
#else
    return direction(SDL_JoystickGetAxis(pad,0),SDL_JoystickGetAxis(pad,1),now);
#endif
}
