#pragma once
#include "cJSON.h"
#include "http.h"
#include "timeshift.h"
#define COUNT 18
#define COVER_W 480
#define COVER_H 270
#define AVATAR 62
typedef struct {
    char login[26],display[96],title[350],game[120],imageURL[320];
    int viewers;
    SDL_Surface *preview,*portrait;
    SDL_atomic_t ready,portraitReady;
} Channel;
static Channel channels[COUNT];
static SDL_atomic_t countLive, quality, adBreak, networkDone;
static bool world;
static SDL_Surface *decode_cover(Blob b,bool avatar);
static void forget_channels(void){
    for(int i=0;i<COUNT;i++){
        SDL_FreeSurface(channels[i].preview);SDL_FreeSurface(channels[i].portrait);
    }
    memset(channels,0,sizeof channels);
    SDL_AtomicSet(&countLive,0);
}
static char selected[26];
static int target=480;
static char problem[150];
static SDL_atomic_t failed;
static void fail(const char *msg,int code){
    if(stopped()) return;
    if(code) snprintf(problem,sizeof problem,"%s (%d)",msg,code);
    else snprintf(problem,sizeof problem,"%s",msg);
    SDL_AtomicSet(&failed,1);
}
static bool pause_ms(int ms){
    for(int i=0;i<ms&&!stopped();i+=25) SDL_Delay(25);
    return !stopped();
}
static cJSON *item(cJSON *p,const char *s){return cJSON_GetObjectItemCaseSensitive(p,s);}
static cJSON *query(const char *body){
    Blob b=fetch("https://gql.twitch.tv/gql",body,262144);
    cJSON *root=b.data?cJSON_Parse((char*)b.data):NULL;
    free(b.data);
    if(!root) fail(TR("Unable to connect to Twitch","Connexion à Twitch impossible"),b.status);
    return root;
}
// Use a bit per channel so favorites and recent channels can also request
// a single, non-contiguous batch. Publish surfaces after decoding completes.
static int download_art(void *arg){
    unsigned mask=(unsigned)(uintptr_t)arg;
    int n=SDL_AtomicGet(&countLive);
    for(int pass=0;pass<2;pass++){
        for(int i=0;i<n&&!stopped();i++){
            Channel *ch=&channels[i];
            if(!(mask&(1u<<i)))continue;
            bool avatar=pass==1;
            SDL_atomic_t *ready=avatar?&ch->portraitReady:&ch->ready;
            if(SDL_AtomicGet(ready)||(avatar&&!*ch->imageURL))continue;
            char preview[160];
            snprintf(preview,sizeof preview,"https://static-cdn.jtvnw.net/previews-ttv/live_user_%s-480x270.jpg",ch->login);
            Blob b=fetch(avatar?ch->imageURL:preview,NULL,avatar?256*1024:1024*1024);
            if(!stopped()){
                if(b.data){
                    SDL_Surface *img=decode_cover(b,avatar);
                    if(avatar)ch->portrait=img;else ch->preview=img;
                }
                SDL_AtomicSet(ready,1);
            }
            free(b.data);
        }
    }
    SDL_AtomicSet(&networkDone,1);return 0;
}
static int browse(void *unused){
    (void)unused;
    char body[256];
    snprintf(body,sizeof body,"{\"query\":\"{streams(first:%d%s){edges{node{broadcaster{login displayName profileImageURL(width:70)} viewersCount title game{displayName}}}}}\"}",COUNT,world?"":",options:{languages:[FR]}");
    cJSON *r=query(body);
    cJSON *edges=item(item(item(r,"data"),"streams"),"edges"), *e;
    int n=0;
    cJSON_ArrayForEach(e,edges){
        cJSON *node=item(e,"node");
        const char *name=cJSON_GetStringValue(item(item(node,"broadcaster"),"login"));
        if(!name||!valid_name(name))continue;
        strcpy(channels[n].login,name);
        char *display=cJSON_GetStringValue(item(item(node,"broadcaster"),"displayName"));
        char *profile=cJSON_GetStringValue(item(item(node,"broadcaster"),"profileImageURL"));
        snprintf(channels[n].display,sizeof channels[n].display,"%s",display&&*display?display:name);
        const char prefix[]="https://static-cdn.jtvnw.net/jtv_user_pictures/";
        if(profile&&!strncmp(profile,prefix,sizeof prefix-1)&&strlen(profile)<sizeof channels[n].imageURL)
            strcpy(channels[n].imageURL,profile);
        char *title=cJSON_GetStringValue(item(node,"title"));
        char *game=cJSON_GetStringValue(item(item(node,"game"),"displayName"));
        snprintf(channels[n].title,sizeof channels[n].title,"%s",title?title:name);
        snprintf(channels[n].game,sizeof channels[n].game,"%s",game?game:"Twitch");
        cJSON *v=item(node,"viewersCount");channels[n++].viewers=v?v->valueint:0;
        if(n==COUNT)break;
    }
    if(!n&&r)fail(TR("Catalog unavailable. Try searching by name","Liste indisponible. Recherche par nom disponible"),0);
    cJSON_Delete(r);SDL_AtomicSet(&countLive,n);
    return download_art((void*)(uintptr_t)63);
}
static bool escape_param(const char *s,char **dst,size_t *left){
    const char hex[]="0123456789ABCDEF";
    while(*s){
        unsigned char c=(unsigned char)*s++;
        if(*left<4) return false;
        if((c>='a'&&c<='z')||(c>='0'&&c<='9')||(c>='A'&&c<='Z')||strchr("-_.~",c)){
            *(*dst)++=c;(*left)--;
        }else{
            *(*dst)++='%';*(*dst)++=hex[c>>4];*(*dst)++=hex[c&15];(*left)-=3;
        }
    }
    **dst=0;return true;
}
static Levels levels; // Only the stream thread reads these URLs.
static int resolve(char *url,int cap){
    if(!valid_name(selected)){fail(TR("Invalid channel name","Nom de chaîne invalide"),0);return false;}
    char body[512],master[MAX_URL];
    snprintf(body,sizeof body,"{\"query\":\"{streamPlaybackAccessToken(channelName:\\\"%s\\\", params:{platform:\\\"site\\\",playerBackend:\\\"mediaplayer\\\",playerType:\\\"embed\\\"}){value signature}}\"}",selected);
    cJSON *r=query(body);if(!r)return false;
    cJSON *tok=item(item(r,"data"),"streamPlaybackAccessToken");
    const char *sig=cJSON_GetStringValue(item(tok,"signature")), *value=cJSON_GetStringValue(item(tok,"value"));
    int len=snprintf(master,sizeof master,"https://usher.ttvnw.net/api/v2/channel/hls/%s.m3u8?platform=web&p=%u&allow_source=true&playlist_include_framerate=true&multigroup_video=true&supported_codecs=h264&fast_bread=true&sig=",selected,SDL_GetTicks()%1000000);
    char *ptr=master+len;size_t left=sizeof master-len;
    bool ok=sig&&value&&escape_param(sig,&ptr,&left)&&left>8;
    if(ok){memcpy(ptr,"&token=",7);ptr+=7;left-=7;ok=escape_param(value,&ptr,&left);}
    cJSON_Delete(r);
    if(!ok){fail(TR("Stream unavailable","Accès au direct indisponible"),0);return false;}
    Blob b=fetch(master,NULL,524288);
    int h=b.data?variants((char*)b.data,cap,url,&levels):0;
    free(b.data);
    if(!h){
        if(b.status==404)fail(TR("Channel offline or not found","Chaîne hors ligne ou introuvable"),0);
        else if(b.status==403)fail(TR("This stream requires permission","Ce direct nécessite une autorisation"),0);
        else fail(TR("No H.264 stream available","Aucun flux H.264 disponible"),b.status);
        return false;
    }
    publish_levels(&levels);
    return h;
}
static int stream(void *arg){
    (void)arg;
    char url[MAX_URL],map_url[MAX_URL]={0}; int retries=0,stale=0;
    Blob init={0};
    int64_t next=-1;bool reset=false;
    int level=resolve(url,target);
    if(!level)goto finish;
    SDL_AtomicSet(&requested,level);SDL_AtomicSet(&quality,level);
    bool switching=false;
    while(!stopped()){
        int wanted=SDL_AtomicGet(&requested);
        if(wanted!=level){
            for(int i=0;i<levels.n;i++)if(levels.h[i]==wanted){
                strcpy(url,levels.urls[i]);level=wanted;
                switching=true;reset=true;next=-1;stale=retries=0;
                break;
            }
            if(wanted!=level)SDL_AtomicSet(&requested,level);
        }
        Blob b=fetch(url,NULL,1024*1024);
        if(!b.data){
            if(++retries>3){fail(TR("Stream interrupted. Please reopen it","Flux interrompu. Relance le direct"),b.status);break;}
            if(b.status==403){
                level=resolve(url,level);if(!level)break;
                SDL_AtomicSet(&requested,level);reset=true;next=-1;
            }
            pause_ms(750);continue;
        }
        retries=0;
        Playlist p=parse_media((char*)b.data);
        if(p.unsupported){free(b.data);fail(TR("Unsupported stream format","Format du direct non pris en charge"),0);break;}
        int start=0;
        if(p.count && (next<0||next<p.parts[0].seq)){
            start=p.count>2?p.count-2:0; reset=true;
        }
        bool fresh=false;
        for(int i=start;i<p.count&&!stopped();i++){
            Segment s=p.parts[i];
            if(s.seq<next)continue;
            fresh=true; next=s.seq+1;
            if(s.ad){reset=true;SDL_AtomicSet(&adBreak,1);continue;}
            if(SDL_AtomicGet(&requested)!=level)break;
            if(s.map && strcmp(map_url,s.map)){
                free(init.data);
                init=fetch(s.map,NULL,1024*1024);
                if(!init.data){fail(TR("Unable to start video","Initialisation vidéo impossible"),init.status);free(b.data);goto finish;}
                strcpy(map_url,s.map);
            }
            Blob ts={0};
            for(int j=0;j<3&&!stopped();j++){
                ts=fetch(s.url,NULL,12*1024*1024);
                if(ts.data)break;
                pause_ms(250);
            }
            if(!ts.data){fail(TR("Video segment unavailable","Segment vidéo indisponible"),ts.status);free(b.data);goto finish;}
            if(s.map){
                uint8_t *full=malloc(init.size+ts.size);
                if(!full){free(ts.data);free(b.data);fail(TR("Out of memory","Mémoire insuffisante"),0);goto finish;}
                memcpy(full,init.data,init.size);memcpy(full+init.size,ts.data,ts.size);
                free(ts.data);ts.data=full;ts.size+=init.size;
            }
            int id=push((Chunk){ts,reset||s.reset,s.map!=NULL,(int)(s.duration*1000),level,NULL});
            if(id<0){free(b.data);fail(TR("Out of memory","Mémoire insuffisante"),0);goto finish;}
            reset=false;
            if(switching){SDL_AtomicSet(&jumpTo,id+1);switching=false;}
            SDL_AtomicSet(&quality,level);SDL_AtomicSet(&adBreak,0);
        }
        free(b.data);
        if(fresh)stale=0;
        if(p.end||(!fresh&&++stale>30)){fail(p.end?TR("Stream ended","Direct terminé"):TR("Stream stopped responding","Le direct ne répond plus"),0);break;}
        for(int i=0;i<17 && SDL_AtomicGet(&requested)==level && !stopped();i++)SDL_Delay(50);
    }
finish:
    free(init.data);
    SDL_AtomicSet(&networkDone,1);return 0;
}
