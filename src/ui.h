#pragma once
#include "font.h"
static SDL_Surface *screen,*atlas;
static const char keys[]="abcdefghijklmnopqrstuvwxyz0123456789_";
static char input[26],saved[24][26],message[120];
static int nsave,row,kx,ky,section,nav,nrecent;
static char recent[12][26];
static bool onRail;
static Uint32 until;
static void notice(const char *s){snprintf(message,sizeof message,"%s",s);until=SDL_GetTicks()+2400;}
static int list_size(void){return section==2?nsave:section==3?nrecent:section==0?SDL_AtomicGet(&countLive):0;}
static const char *name_at(int i){return section==2?saved[i]:section==3?recent[i]:channels[i].login;}
static const char *current(void){return section==1?input:row<list_size()?name_at(row):"";}
static void remember(void){
    int i=0;while(i<nrecent&&strcmp(recent[i],selected))i++;
    if(i==nrecent&&nrecent<12)nrecent++;
    if(i==12)i=11;
    memmove(recent[1],recent[0],i*sizeof recent[0]);
    strcpy(recent[0],selected);
    if(section==3)row=0;
}
static int saved_at(const char *s){
    for(int i=0;i<nsave;i++)if(!strcmp(saved[i],s))return i;
    return -1;
}
static void read_saved(void){
    FILE *f=fopen(SAVE,"rb");if(!f)return;
    char line[64];while(nsave<24&&fgets(line,sizeof line,f)){
        line[strcspn(line,"\r\n")]=0;
        if(valid_name(line)&&saved_at(line)<0)strcpy(saved[nsave++],line);
    }
    fclose(f);
}
static void toggle(const char *s){
    if(!valid_name(s)){notice(TR("Choose a channel or enter its name","Choisis une chaîne ou saisis son nom"));return;}
    int i=saved_at(s);
    if(i<0){
        if(nsave>=24){notice(TR("All 24 favorite slots are full","Tes 24 favoris sont déjà utilisés"));return;}
        strcpy(saved[nsave++],s);notice(TR("Added to favorites","Chaîne ajoutée aux favoris"));
    }else{
        nsave--;if(i<nsave)memmove(saved[i],saved[i+1],(nsave-i)*sizeof saved[0]);
        notice(TR("Removed from favorites","Chaîne retirée des favoris"));
    }
    if(section==2&&row>=nsave)row=nsave?nsave-1:0;
    if(section==2&&!nsave)onRail=true;
    FILE *f=fopen(SAVE,"wb");
    if(!f){notice(TR("Favorites saved for this session only","Favoris en mémoire uniquement"));return;}
    for(i=0;i<nsave;i++)fprintf(f,"%s\n",saved[i]);
    if(fclose(f))notice(TR("Could not save favorites","Échec de l'enregistrement"));
}
static bool load_font(void){
    FILE *f=fopen(ROOT "assets/font.bin","rb");if(!f)return false;
    atlas=SDL_CreateRGBSurfaceWithFormat(0,2048,1750,32,SDL_PIXELFORMAT_ARGB8888);
    if(!atlas){fclose(f);return false;}
    Uint8 buf[4096];
    if(fread(buf,1,4,f)!=4||memcmp(buf,"ONF1",4))goto invalid;
    for(int y=0;y<atlas->h;y++){
        if(fread(buf,1,2,f)!=2)goto invalid;
        size_t bytes=buf[0]+256u*buf[1];
        if((bytes&1)||bytes>sizeof buf||fread(buf,1,bytes,f)!=bytes)goto invalid;
        Uint32 *p=(Uint32*)((Uint8*)atlas->pixels+y*atlas->pitch);
        int x=0;
        for(size_t i=0;i<bytes;i+=2){
            int end=x+buf[i];
            if(end>atlas->w)goto invalid;
            Uint32 color=0x00ffffff|((Uint32)buf[i+1]<<24);
            while(x<end)p[x++]=color;
        }
        if(x!=atlas->w)goto invalid;
    }
    fclose(f);SDL_SetSurfaceBlendMode(atlas,SDL_BLENDMODE_BLEND);return true;
invalid:
    fclose(f);SDL_FreeSurface(atlas);atlas=NULL;return false;
}
static int label(int x,int y,int font,Uint32 color,const char *s,bool draw){
    if(draw) SDL_SetSurfaceColorMod(atlas,color>>16,color>>8,color);
    while(*s){
        unsigned int c=(unsigned char)*s++;
        if((c==194||c==195)&&*s){c=(c-192)*64+((unsigned char)*s++&63);}
        else if(c==226&&*s&&s[1]){s+=2;c='.';}
        if(c<32||c>255)c='?';
        const unsigned short *g=glyphs[font][c-32];
        if(draw){
            SDL_Rect src={g[0],g[1],g[2]+8,g[3]},dst={x-4,y,0,0};
            SDL_BlitSurface(atlas,&src,screen,&dst);
        }
        x+=g[2];
    }
    return x;
}
#define text(x,y,f,c,s) label(x,y,f,c,s,true)
#define width(f,s) label(0,0,f,0,s,false)
static void center(int x,int y,int f,Uint32 c,const char *s){text(x-width(f,s)/2,y,f,c,s);}

#include "skin.h"
#include "directory.h"
#include "catalog.h"
#include "osd.h"
