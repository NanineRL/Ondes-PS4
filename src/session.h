#pragma once
#define REFRESH_SIZE 512
#ifdef _WIN32
#include <wincred.h>
static const char *vaultName="Ondes-PS4/Twitch";
static bool vault(char *value,bool write){
    if(write){
        if(!*value)return CredDeleteA(vaultName,CRED_TYPE_GENERIC,0)||GetLastError()==ERROR_NOT_FOUND;
        CREDENTIALA c={0};
        c.Type=CRED_TYPE_GENERIC;c.TargetName=(char*)vaultName;c.Persist=CRED_PERSIST_LOCAL_MACHINE;
        c.CredentialBlob=(BYTE*)value;c.CredentialBlobSize=(DWORD)strlen(value);
        return CredWriteA(&c,0)!=0;
    }
    PCREDENTIALA c=NULL;
    if(!CredReadA(vaultName,CRED_TYPE_GENERIC,0,&c))return false;
    bool ok=c->CredentialBlobSize>0&&c->CredentialBlobSize<REFRESH_SIZE;
    if(ok){memcpy(value,c->CredentialBlob,c->CredentialBlobSize);value[c->CredentialBlobSize]=0;}
    CredFree(c);return ok;
}
#else
#include <orbis/SaveData.h>
#include <orbis/UserService.h>
#include <errno.h>
static bool vault(char *value,bool write){
    static bool initialized;
    if(!initialized){
        sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_SAVE_DATA);
        if(sceSaveDataInitialize3(0)<0)return false;
        initialized=true;
    }
    OrbisSaveDataDirName dir={"OndesAccount"};
    OrbisSaveDataMount2 mount={0};
    OrbisSaveDataMountResult result={0};
    if(sceUserServiceGetInitialUser(&mount.userId)<0)return false;
    mount.dirName=&dir;mount.blocks=ORBIS_SAVE_DATA_BLOCKS_MIN2;
    mount.mountMode=write?(ORBIS_SAVE_DATA_MOUNT_MODE_RDWR|ORBIS_SAVE_DATA_MOUNT_MODE_CREATE2):ORBIS_SAVE_DATA_MOUNT_MODE_RDONLY;
    if(sceSaveDataMount2(&mount,&result)<0)return false;
    char path[80],tmp[88];
    snprintf(path,sizeof path,"%.16s/session",result.mountPathName);
    snprintf(tmp,sizeof tmp,"%s.tmp",path);
    bool ok=false;
    if(write&&!*value){remove(tmp);ok=remove(path)==0||errno==ENOENT;}
    else{
        FILE *f=fopen(write?tmp:path,write?"wb":"rb");
        if(f){
            if(write)ok=fputs(value,f)>=0;
            else{size_t n=fread(value,1,REFRESH_SIZE,f);ok=n&&n<REFRESH_SIZE&&!ferror(f);if(ok)value[n]=0;}
            if(fclose(f))ok=false;
            if(write){if(ok)ok=rename(tmp,path)==0;if(!ok)remove(tmp);}
        }
    }
    OrbisSaveDataMountPoint point={0};memcpy(&point,result.mountPathName,sizeof result.mountPathName);
    return sceSaveDataUmount(&point)>=0&&ok;
}
#endif
