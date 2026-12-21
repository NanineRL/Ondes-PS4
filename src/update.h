#pragma once
#include <libavutil/sha.h>
#include <sys/stat.h>
#define VERSION_NO 153
#define REPO "NanineRL/Ondes-PS4"
#define LATEST "https://api.github.com/repos/" REPO "/releases/latest"
#ifdef _WIN32
#define PKGDIR "build"
#else
#define PKGDIR "/data/pkg"
#endif
#define TEMPFILE PKGDIR "/Ondes-download.part"
enum {U_IDLE,U_CHECK,U_CURRENT,U_READY,U_FETCH,U_SAVED,U_ERROR,U_CANCEL};
static SDL_atomic_t updateState;
static SDL_Thread *updater;
typedef struct {int number,size;char url[256],hash[65],path[100];} Release;
static Release remote;
static const char *updateError;
static int ustate(void){return SDL_AtomicGet(&updateState);}
static int update_state(int state){SDL_AtomicSet(&updateState,state);return 0;}
static bool parse_release(cJSON *r,Release *out){
    const char *tag=cJSON_GetStringValue(item(r,"tag_name"));
    if(!tag||strlen(tag)!=5||tag[0]!='v'||tag[2]!='.'||tag[1]<'1'||tag[1]>'9'||
        strspn(tag+3,"0123456789")!=2||cJSON_IsTrue(item(r,"draft"))||cJSON_IsTrue(item(r,"prerelease")))return false;
    out->number=(tag[1]-48)*100+atoi(tag+3);
    snprintf(out->url,sizeof out->url,"https://github.com/" REPO "/releases/download/%s/Ondes-PS4.pkg",tag);
    snprintf(out->path,sizeof out->path,PKGDIR "/Ondes-%s.pkg",tag);
    cJSON *a;
    cJSON_ArrayForEach(a,item(r,"assets")){
        const char *url=cJSON_GetStringValue(item(a,"browser_download_url"));
        const char *sha=cJSON_GetStringValue(item(a,"digest"));
        cJSON *bytes=item(a,"size");
        if(!url||strcmp(url,out->url)||!sha||strncmp(sha,"sha256:",7)||strlen(sha)!=71||
           strspn(sha+7,"0123456789abcdef")!=64||!cJSON_IsNumber(bytes)||bytes->valueint<4096||bytes->valueint>128*1024*1024)continue;
        out->size=bytes->valueint;strcpy(out->hash,sha+7);return true;
    }
    return false;
}
static bool verified(const char *path,const Release *rel){
    FILE *f=fopen(path,"rb");if(!f)return false;
    struct AVSHA *sha=av_sha_alloc();
    if(!sha){fclose(f);return false;}
    av_sha_init(sha,256);
    uint8_t buf[32768],hash[32];size_t n,total=0;
    while((n=fread(buf,1,sizeof buf,f))>0){
        if(!total&&(n<100||memcmp(buf,"\x7f""CNT",4)||
            memcmp(buf+64,"IV0000-ONDE00001_00-ONDESLIVE0000001",36)))break;
        total+=n;if(total>(size_t)rel->size)break;
        av_sha_update(sha,buf,n);
    }
    bool ok=feof(f)&&!ferror(f)&&total==(size_t)rel->size;
    fclose(f);av_sha_final(sha,hash);av_free(sha);
    char hex[65];for(int i=0;i<32;i++)snprintf(hex+i*2,3,"%02x",hash[i]);
    return ok&&!strcmp(hex,rel->hash);
}
static int update_fail(const char *s){updateError=s;return update_state(U_ERROR);}
static int check_worker(void *arg){
    (void)arg;
    Blob b=transfer(LATEST,NULL,256*1024,true,NULL);
    cJSON *r=b.data?cJSON_Parse((char*)b.data):NULL;free(b.data);
    Release rel={0};bool ok=parse_release(r,&rel);cJSON_Delete(r);
    if(!ok)return update_fail(TR("GitHub unavailable or release incomplete.","GitHub indisponible ou version incomplète."));
    remote=rel;
    if(rel.number<=VERSION_NO)return update_state(U_CURRENT);
    return update_state(verified(rel.path,&rel)?U_SAVED:U_READY);
}
static int download_worker(void *arg){
    (void)arg;
#ifndef _WIN32
    mkdir(PKGDIR,0777);
#endif
    FILE *f=fopen(TEMPFILE,"wb");
    if(!f)return update_fail(TR("Cannot create file in /data/pkg.","Impossible de créer le fichier dans /data/pkg."));
    Blob b=transfer(remote.url,NULL,remote.size,true,f);
    bool ok=!fclose(f)&&b.status==200&&b.size==remote.size&&verified(TEMPFILE,&remote);
    if(SDL_AtomicGet(&cancelUpdate)){remove(TEMPFILE);return update_state(U_READY);}
#ifdef _WIN32
    if(ok)ok=MoveFileExA(TEMPFILE,remote.path,MOVEFILE_REPLACE_EXISTING)!=0;
#else
    if(ok)ok=rename(TEMPFILE,remote.path)==0;
#endif
    if(!ok){
        remove(TEMPFILE);return update_fail(TR("Download or SHA-256 verification failed.","Échec du téléchargement ou du contrôle SHA-256."));
    }
    return update_state(U_SAVED);
}
static void run_update(bool download){
    int state=ustate();
    if(state==U_CHECK||state==U_FETCH||state==U_CANCEL)return;
    if(updater)SDL_WaitThread(updater,NULL);
    SDL_AtomicSet(&cancelUpdate,0);SDL_AtomicSet(&percent,0);
    update_state(download?U_FETCH:U_CHECK);
    updater=SDL_CreateThreadWithStackSize(download?download_worker:check_worker,"github",1024*1024,NULL);
    if(!updater)update_fail(TR("Update check unavailable.","Vérification indisponible."));
}
