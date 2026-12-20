#pragma once
#define CLIENT_ID "kimne78kx3ncx6brgo4mv6wki5h1ko"
#define AGENT "Mozilla/5.0 (PLAYSTATION 4 14.02) AppleWebKit/605.1.15 Ondes/1.51"
typedef struct {uint8_t *data; int size,status;} Blob;
static bool append(Blob *b,const void *buf,int n,int limit){
    if(n<=0 || n>limit-b->size) return false;
    void *p=realloc(b->data,(size_t)b->size+n+1);
    if(!p) return false;
    b->data=p;memcpy(b->data+b->size,buf,n);b->size+=n;b->data[b->size]=0;
    return true;
}
static SDL_atomic_t cancelAuth,cancelUpdate,percent;
static bool receive_bytes(Blob *b,const void *buf,int n,int limit,FILE *dest){
    if(!dest)return append(b,buf,n,limit);
    if(n<=0||n>limit-b->size||fwrite(buf,1,n,dest)!=(size_t)n)return false;
    b->size+=n;
    SDL_AtomicSet(&percent,(int)((int64_t)b->size*100/limit));
    return true;
}
#ifdef _WIN32
#include "../tests/winhttp_test.h"
#else
#include <orbis/Net.h>
#include <orbis/Http.h>
#include <orbis/Ssl.h>
#include <orbis/Sysmodule.h>
static int http=-1,pool=-1,ssl=-1;
static bool init_net(void){
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_NET);
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_SSL);
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_HTTP);
    sceNetInit();
    pool=sceNetPoolCreate("ondes",512*1024,0);
    ssl=sceSslInit(2*1024*1024);
    if(pool<0 || ssl<0) return false;
    http=sceHttpInit(pool,ssl,4*1024*1024);
    return http>=0;
}
static void end_net(void){
    if(http>=0) sceHttpTerm(http);
    if(ssl>=0) sceSslTerm(ssl);
    if(pool>=0) sceNetPoolDestroy(pool);
}
static Blob request(const char *url,const char *body,int limit,bool update,FILE *dest,const char *client,const char *bearer){
    Blob b={0}; int c=-1,r=-1,n;
    int t=sceHttpCreateTemplate(http,AGENT,ORBIS_HTTP_VERSION_1_1,1);
    if(t<0) return b;
    sceHttpSetResolveTimeOut(t,4000000);
    sceHttpSetConnectTimeOut(t,6000000);
    sceHttpSetSendTimeOut(t,6000000);
    sceHttpSetRecvTimeOut(t,8000000);
    if(dest||client)sceHttpSetAutoRedirect(t,dest?1:0);
    c=sceHttpCreateConnectionWithURL(t,url,0);
    if(c<0) goto done;
    size_t len=body?strlen(body):0;
    r=sceHttpCreateRequestWithURL(c,body?ORBIS_METHOD_POST:ORBIS_METHOD_GET,url,len);
    if(r<0) goto done;
    if(client){
        if(body&&sceHttpAddRequestHeader(r,"Content-Type","application/x-www-form-urlencoded",0)<0)goto done;
        if(bearer){
            char header[320];snprintf(header,sizeof header,"Bearer %s",bearer);
            if(sceHttpAddRequestHeader(r,"Authorization",header,0)<0||sceHttpAddRequestHeader(r,"Client-Id",client,0)<0)goto done;
        }
    }else if(body){
        if(sceHttpAddRequestHeader(r,"Client-ID",CLIENT_ID,0)<0||
           sceHttpAddRequestHeader(r,"Content-Type","application/json",0)<0) goto done;
    }
    if(sceHttpSendRequest(r,body,len)<0 || sceHttpGetStatusCode(r,&b.status)<0 || (b.status!=200&&!(client&&b.status==400))) goto done;
    uint8_t buf[32768];
    while(!(client?SDL_AtomicGet(&cancelAuth):update?SDL_AtomicGet(&cancelUpdate):stopped())){
        n=sceHttpReadData(r,buf,sizeof buf);
        if(n==0) goto done;
        if(!receive_bytes(&b,buf,n,limit,dest)) break;
    }
    free(b.data);b=(Blob){0};
done:
    if(r>=0) sceHttpDeleteRequest(r);
    if(c>=0) sceHttpDeleteConnection(c);
    sceHttpDeleteTemplate(t);
    return b;
}
#endif
static Blob transfer(const char *url,const char *body,int limit,bool update,FILE *dest){
    return request(url,body,limit,update,dest,NULL,NULL);
}
static Blob fetch(const char *url,const char *body,int limit){return transfer(url,body,limit,false,NULL);}
