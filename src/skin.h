#pragma once
#include <math.h>
#define BG      0x0b0c15
#define PANEL   0x1d2032
#define LINE    0x373a51
#define WHITE   0xf6f7ff
#define LILAC   0xc3acff
#define GREY    0xb0b4ca
#define MINT    0x63f1d0
#define INK     0x071e20
#define RED     0xe22550
static SDL_Surface *wall;
static Uint32 mix(Uint32 a,Uint32 b,int t){
    unsigned rb=((a&0xff00ff)*(256-t)+(b&0xff00ff)*t)>>8;
    unsigned g=((a&0xff00)*(256-t)+(b&0xff00)*t)>>8;
    return (rb&0xff00ff)|(g&0xff00);
}
static Uint32 rgb(Uint32 c){
    return SDL_MapRGB(screen->format,c>>16,c>>8,c);
}
static void box(int x,int y,int w,int h,Uint32 c){
    if(w>0 && h>0){SDL_Rect r={x,y,w,h};SDL_FillRect(screen,&r,rgb(c));}
}
static Uint32 *pixel(SDL_Surface *s,int x,int y){
    return (Uint32*)((Uint8*)s->pixels+y*s->pitch)+x;
}
static void blend(int x,int y,Uint32 color,int amount){
    if((unsigned)x>=(unsigned)screen->w||(unsigned)y>=(unsigned)screen->h)return;
    Uint32 *p=pixel(screen,x,y);
    *p=0xff000000|mix(*p,color,amount);
}
static void rounded(int x,int y,int w,int h,int radius,Uint32 c){
    if(w<=0||h<=0)return;
    int r=radius;
    if(r*2>w)r=w/2;
    if(r*2>h)r=h/2;
    box(x,y+r,w,h-2*r,c);
    Uint32 color=rgb(c);
    for(int i=0;i<r;i++){
        float f=r-i-0.5f;
        float z=sqrtf((float)r*r-f*f);
        int d=(int)z,k=r-d,frac=(int)((z-d)*256);
        box(x+k,y+i,w-2*k,1,c);
        box(x+k,y+h-i-1,w-2*k,1,c);
        if(k>0 && frac){
            blend(x+k-1,y+i,color,frac);blend(x+w-k,y+i,color,frac);
            blend(x+k-1,y+h-i-1,color,frac);blend(x+w-k,y+h-i-1,color,frac);
        }
    }
}
static void dot(int x,int y,int r,Uint32 c){rounded(x-r,y-r,2*r,2*r,r,c);}
static void symbol(enum Symbol id,int x,int y,int size,Uint32 c){
    int j=size==24?0:size==32?1:size==40?2:3;
    SDL_Rect src={(int)id*64,1500+j*64,size,size},dst={x-size/2,y-size/2,0,0};
    SDL_SetSurfaceColorMod(atlas,c>>16,c>>8,c);
    SDL_BlitSurface(atlas,&src,screen,&dst);
}
static void waveform(int x,int y,int u,Uint32 now){
    int h[]={10,21,32,22,12};
    Uint32 tints[]={0x9277fa,0xb9a2ff,0xf5f2ff,0x93f6e1,0x56e6c6};
    for(int i=0;i<5;i++){
        int v=h[i]*u/10;
        if(now)v=(int)(v*(0.78+0.22*sin(now*.007+i*1.35)));
        rounded(x+i*u*8/5,y-v/2,u,v,u/2,tints[i]);
    }
}
static void brand(void){
    waveform(40,82,9,0);
    text(122,53,2,WHITE,"Ondes");
}
// Draw the soft light and fine wave pattern once in the display's own pixel format.
static void backdrop(void){
    if(!wall){
        wall=SDL_CreateRGBSurfaceWithFormat(0,1920,1080,32,screen->format->format);
        if(!wall){box(0,0,1920,1080,BG);return;}
        SDL_SetSurfaceBlendMode(wall,SDL_BLENDMODE_NONE);
        const Uint32 base=rgb(BG),violet=rgb(0x492a75),sea=rgb(0x104a50),deep=rgb(0x191732);
        for(int y=0;y<1080;y++){
            Uint32 *p=pixel(wall,0,y);
            for(int x=0;x<1920;x++){
                int a=(x-350)*(x-350)/3200+(y+50)*(y+50)/1600;
                int b=(x-1870)*(x-1870)/2200+(y-40)*(y-40)/1200;
                int v=a<256?(256-a)*(256-a)/360:0;
                int t=b<256?(256-b)*(256-b)/400:0;
                Uint32 c=mix(mix(base,violet,v),sea,t);
                if(x<296)c=mix(c,deep,135);
                p[x]=0xff000000|c;
            }
        }
        for(int j=0;j<21;j++){
            Uint32 c=mix(rgb(0x8462ea),rgb(0x50e4d7),j*12);
            for(int x=0;x<296;x++){
                float h=822+j*3.1f+46*sinf(x*.019f+j*.094f)+18*sinf(x*.009f-j*.12f);
                int y=(int)h,alpha=(int)((1-abs(x-144)/177.0f)*(192-j*4));
                for(int k=0;k<2;k++){
                    Uint32 *p=pixel(wall,x,y+k);
                    *p=0xff000000|mix(*p,c,(int)(alpha*(k?h-y:1-h+y)));
                }
            }
        }
    }
    SDL_BlitSurface(wall,NULL,screen,NULL);
}
static int keycap(int x,int cy,const char *s){
    int w=width(4,s)+22;
    rounded(x,cy-17,w,34,10,0x72768b);
    rounded(x+2,cy-15,w-4,30,8,0x202235);
    center(x+w/2,cy-14,4,WHITE,s);
    return x+w;
}
static int control(int x,int cy,int id,const char *key,const char *action){
    if(key)x=keycap(x,cy,key);
    else{
        Uint32 color=id==S_CROSS?0x92beff:id==S_CIRCLE?0xff848e:id==S_TRIANGLE?MINT:id==S_BOX?0xf9a8d7:WHITE;
        dot(x+20,cy,20,0x252739);
        symbol((enum Symbol)id,x+20,cy,32,color);
        x+=40;
    }
    return text(x+12,cy-17,0,0xe2e4f1,action)+42;
}
static void clean_caption(char buf[400],const char *s){
    int n=0;
    while(*s && n<390){
        unsigned c=(unsigned char)*s++;
        if((c==194||c==195)&&(*s&192)==128)c=(c-192)*64+((unsigned char)*s++&63);
        else if(c>=128){
            if(c==226&&(unsigned char)s[0]==128&&s[1])c=(unsigned char)s[1]==153?'\'':'-';
            else c=' ';
            while((*s&192)==128)s++;
        }
        if(c<32 || (c==' '&&(!n||buf[n-1]==' ')))continue;
        if(c>=128){buf[n++]=(char)(192+c/64);c=128+c%64;}
        buf[n++]=c;
    }
    while(n&&buf[n-1]==' ')n--;
    buf[n]=0;
}
static void fit(int x,int y,int limit,int fs,Uint32 col,const char *s,const char *fallback){
    char buf[400];clean_caption(buf,s);
    if(!buf[0])clean_caption(buf,fallback);
    if(width(fs,buf)>limit){
        int i=0,used=width(fs,"...");
        while(buf[i]){
            int j=i;
            unsigned c=(unsigned char)buf[j++];
            if(c==194||c==195)c=(c-192)*64+((unsigned char)buf[j++]&63);
            used+=glyphs[fs][c-32][2];
            if(used>limit)break;
            i=j;
        }
        while(i&&buf[i-1]==' ')i--;
        memcpy(buf+i,"...",4);
    }
    text(x,y,fs,col,buf);
}
