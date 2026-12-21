#pragma once
#include "qrcodegen.h"
static uint8_t qr[qrcodegen_BUFFER_LEN_FOR_VERSION(8)];
#include "session.h"
static bool qrReady,staySigned;
static SDL_atomic_t vaultFailed;
static char refreshKey[REFRESH_SIZE];
#define ID_BASE "https://id.twitch.tv/oauth2/"
#define HELIX "https://api.twitch.tv/helix/"
#define FOLLOW_SCOPE "user%%3Aread%%3Afollows"
#define ALNUM "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
enum {OFFLINE_ACCOUNT,REQUEST_CODE,WAIT_CODE,SIGNED_IN,AUTH_ERROR};
static SDL_atomic_t authState;
static SDL_Thread *authThread;
static const char clientID[]="uz8ftojd6j1ytnl17c76pr6y5ot8om";
static char token[256],loginName[26],userID[32],publicCode[20];
static Uint32 codeEnd;
static int feed; // 0 French, 1 worldwide, 2 followed, 3 similar
static int auth(void){return SDL_AtomicGet(&authState);}
static const char *field(cJSON *r,const char *key){
    const char *str=cJSON_GetStringValue(item(r,key));return str?str:"";
}
static bool allowed(const char *s,const char *set,size_t max){
    return *s&&strlen(s)<max&&strspn(s,set)==strlen(s);
}
static SDL_SpinLock tokenLock;
static void copy_token(char *out){
    SDL_AtomicLock(&tokenLock);strcpy(out,token);SDL_AtomicUnlock(&tokenLock);
}
static cJSON *account_json(const char *url,const char *form){
    char bearer[sizeof token];copy_token(bearer);
    Blob b=request(url,form,512*1024,false,NULL,clientID,form?NULL:bearer);
    cJSON *r=b.data?cJSON_Parse((char*)b.data):NULL;free(b.data);
    return r;
}
static bool validate_account(bool first){
    cJSON *r=account_json(ID_BASE "validate",NULL);
    const char *uid=field(r,"user_id"),*name=field(r,"login");
    bool ok=!strcmp(clientID,field(r,"client_id"))&&valid_name(name)&&
        allowed(uid,"0123456789",sizeof userID)&&
        cJSON_GetArraySize(item(r,"scopes"))==1&&
        cJSON_IsString(cJSON_GetArrayItem(item(r,"scopes"),0))&&
        !strcmp(cJSON_GetArrayItem(item(r,"scopes"),0)->valuestring,"user:read:follows");
    if(ok&&first){strcpy(userID,uid);strcpy(loginName,name);}
    else if(ok)ok=!strcmp(uid,userID);
    cJSON_Delete(r);return ok;
}
static bool auth_sleep(unsigned ms){
    Uint32 start=SDL_GetTicks();
    while(SDL_GetTicks()-start<ms){
        if(SDL_AtomicGet(&cancelAuth))return false;
        SDL_Delay(50);
    }
    return !SDL_AtomicGet(&cancelAuth);
}
static int auth_error(void){SDL_AtomicSet(&authState,AUTH_ERROR);return 0;}
static int finish_login(cJSON *r,bool first){
    const char *access=field(r,"access_token"),*refresh=field(r,"refresh_token");
    if(!allowed(access,ALNUM "-._~",sizeof token))return auth_error();
    SDL_AtomicLock(&tokenLock);strcpy(token,access);SDL_AtomicUnlock(&tokenLock);
    if(!validate_account(first))return auth_error();
    if(staySigned){
        bool ok=*refresh&&strlen(refresh)<sizeof refreshKey;
        if(ok){strcpy(refreshKey,refresh);ok=vault(refreshKey,true);}
        SDL_AtomicSet(&vaultFailed,!ok);
    }
    SDL_AtomicSet(&authState,SIGNED_IN);return 0;
}
static void renew_access(bool first){
    char form[2100];
    int n=snprintf(form,sizeof form,"client_id=%s&grant_type=refresh_token&refresh_token=",clientID);
    char *ptr=form+n;size_t left=sizeof form-n;
    if(!escape_param(refreshKey,&ptr,&left)){auth_error();return;}
    *ptr=0;
    cJSON *r=account_json(ID_BASE "token",form);
    finish_login(r,first);cJSON_Delete(r);memset(form,0,sizeof form);
}
static int monitor_session(void){
    while(auth_sleep(3500000)){
        if(validate_account(false))continue;
        if(!staySigned||!*refreshKey)return auth_error();
        renew_access(false);
        if(auth()!=SIGNED_IN)return 0;
    }
    return 0;
}
static int restore_session(void *unused){
    (void)unused;renew_access(true);
    return auth()==SIGNED_IN?monitor_session():0;
}
static int sign_in(void *unused){
    (void)unused;
    char form[650];
    snprintf(form,sizeof form,"client_id=%s&scopes=" FOLLOW_SCOPE,clientID);
    cJSON *r=account_json(ID_BASE "device",form);
    int seconds=item(r,"expires_in")?item(r,"expires_in")->valueint:0;
    int delay=item(r,"interval")?item(r,"interval")->valueint:0;
    const char *device=field(r,"device_code"),*code=field(r,"user_code");
    if(!allowed(device,ALNUM "-_",256)||!allowed(code,ALNUM "-",sizeof publicCode)||
       seconds<1||seconds>7200||delay<1||delay>120){cJSON_Delete(r);return auth_error();}
    // Only the public activation code goes into the QR, never the device token.
    char link[160];uint8_t scratch[sizeof qr];
    snprintf(link,sizeof link,"https://www.twitch.tv/activate?public=true&device-code=%s",code);
    qrReady=qrcodegen_encodeText(link,scratch,qr,qrcodegen_Ecc_MEDIUM,1,8,qrcodegen_Mask_AUTO,true);
    strcpy(publicCode,code);codeEnd=SDL_GetTicks()+seconds*1000;
    snprintf(form,sizeof form,"client_id=%s&scopes=" FOLLOW_SCOPE "&device_code=%s"
        "&grant_type=urn%%3Aietf%%3Aparams%%3Aoauth%%3Agrant-type%%3Adevice_code",clientID,device);
    cJSON_Delete(r);SDL_AtomicSet(&authState,WAIT_CODE);
    while(auth_sleep(delay*1000)){
        if((Sint32)(codeEnd-SDL_GetTicks())<=0)return auth_error();
        r=account_json(ID_BASE "token",form);
        const char *access=field(r,"access_token");
        if(allowed(access,ALNUM "-._~",sizeof token)){
            finish_login(r,true);cJSON_Delete(r);
            return auth()==SIGNED_IN?monitor_session():0;
        }
        const char *msg=field(r,"message");
        bool pending=!strcmp(msg,"authorization_pending");
        if(!strcmp(msg,"slow_down")){delay+=5;pending=true;}
        cJSON_Delete(r);
        if(!pending)return auth_error();
    }
    return 0;
}
// The caller joins any reader of the private feed before clearing credentials.
static void clear_account(void){
    SDL_AtomicSet(&cancelAuth,1);
    if(authThread)SDL_WaitThread(authThread,NULL);
    authThread=NULL;
    memset(token,0,sizeof token);*userID=*loginName=*publicCode=0;
    SDL_AtomicSet(&authState,OFFLINE_ACCOUNT);SDL_AtomicSet(&cancelAuth,0);
}
// Fall back to the last categories of followed channels when all are offline.
static cJSON *offline_categories(void){
    char url[512];
    snprintf(url,sizeof url,HELIX "channels/followed?first=10&user_id=%s",userID);
    cJSON *r=account_json(url,NULL),*e;
    strcpy(url,HELIX "channels?");
    int count=0;
    cJSON_ArrayForEach(e,item(r,"data")){
        const char *id=field(e,"broadcaster_id");
        if(!allowed(id,"0123456789",24))continue;
        if(count)strcat(url,"&");
        strcat(url,"broadcaster_id=");strcat(url,id);
        if(++count==10)break;
    }
    if(!count)return r;
    cJSON_Delete(r);return account_json(url,NULL);
}
static int personal_feed(void *unused){
    (void)unused;
    char url[512];
    snprintf(url,sizeof url,HELIX "streams/followed?first=100&user_id=%s",userID);
    cJSON *following=account_json(url,NULL),*rows=item(following,"data"),*other=NULL,*e;
    int n=0;
    if(!cJSON_IsArray(rows))goto done;
    if(feed==3){
        if(!cJSON_GetArraySize(rows)){
            cJSON_Delete(following);following=offline_categories();rows=item(following,"data");
            if(!cJSON_IsArray(rows))goto done;
        }
        // Ask for live alternatives in up to five distinct followed categories.
        strcpy(url,HELIX "streams?first=100");
        int games=0;const char *ids[5];
        cJSON_ArrayForEach(e,rows){
            const char *id=field(e,"game_id");
            if(!allowed(id,"0123456789",24)||!strcmp(id,"0"))continue;
            char param[48];snprintf(param,sizeof param,"&game_id=%s",id);
            int j=0;while(j<games&&strcmp(ids[j],id))j++;
            if(j<games)continue;
            ids[games]=id;
            strcat(url,param);if(++games==5)break;
        }
        if(!games){fail(TR("No categories found in your follows","Aucune catégorie trouvée dans tes suivis"),0);goto done;}
        other=account_json(url,NULL);rows=item(other,"data");
    }
    cJSON_ArrayForEach(e,rows){
        const char *name=field(e,"user_login");
        if(!valid_name(name))continue;
        bool skip=false;
        if(other){
            cJSON *f;
            cJSON_ArrayForEach(f,item(following,"data"))
                if(!strcmp(name,field(f,"user_login"))||!strcmp(name,field(f,"broadcaster_login"))){skip=true;break;}
        }
        if(skip)continue;
        Channel *ch=&channels[n++];
        strcpy(ch->login,name);
        snprintf(ch->display,sizeof ch->display,"%s",field(e,"user_name"));
        snprintf(ch->title,sizeof ch->title,"%s",field(e,"title"));
        snprintf(ch->game,sizeof ch->game,"%s",field(e,"game_name"));
        cJSON *v=item(e,"viewer_count");ch->viewers=v?v->valueint:0;
        if(n==COUNT)break;
    }
done:
    if(!n&&!SDL_AtomicGet(&failed))fail(!cJSON_IsArray(rows)?TR("Twitch unavailable. Check your account.","Twitch indisponible. Vérifie ton compte."):feed==2?
        TR("No followed channels are live","Aucune chaîne suivie en direct"):TR("No suggestions right now","Aucune suggestion pour le moment"),0);
    cJSON_Delete(other);cJSON_Delete(following);SDL_AtomicSet(&countLive,n);
    return download_art((void*)(uintptr_t)63);
}
