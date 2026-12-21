#pragma once
typedef struct {char login[26],game[120];int live;SDL_Surface *avatar;} Listing;
static Listing suggestions[4],favoritesInfo[24],incoming[24];
static int suggestionCount,suggestionFocus=-1,incomingCount,jobSection,lastSection=-1;
static char jobQuery[26],lastQuery[26],jobNames[24][26],jobToken[256];
static int jobCount;
static Uint32 due;
static SDL_Thread *directoryThread;
static SDL_atomic_t directoryDone;
static void release_list(Listing *list,int count){
    for(int i=0;i<count;i++){SDL_FreeSurface(list[i].avatar);memset(list+i,0,sizeof *list);}
}
static Listing *favorite_info(const char *name){
    for(int i=0;i<24;i++)if(!strcmp(name,favoritesInfo[i].login))return &favoritesInfo[i];
    return NULL;
}
static void local_matches(void){
    release_list(suggestions,suggestionCount);suggestionCount=0;suggestionFocus=-1;
    if(!*input)return;
    for(int pass=0;pass<2;pass++){
        int n=pass?SDL_AtomicGet(&countLive):nsave;
        for(int i=0;i<n&&suggestionCount<4;i++){
            const char *name=pass?channels[i].login:saved[i];
            if(!strstr(name,input))continue;
            int k=0;while(k<suggestionCount&&strcmp(suggestions[k].login,name))k++;
            if(k<suggestionCount)continue;
            Listing *entry=&suggestions[suggestionCount++];strcpy(entry->login,name);
            Listing *fav=favorite_info(name);entry->live=pass?1:fav?fav->live:-1;
        }
    }
}
static int directory_worker(void *arg){
    (void)arg;
    if(jobSection==1){
        char url[200];snprintf(url,sizeof url,HELIX "search/channels?first=4&query=%s",jobQuery);
        Blob b=request(url,NULL,128*1024,false,NULL,clientID,jobToken);
        cJSON *r=b.data?cJSON_Parse((char*)b.data):NULL,*e;free(b.data);
        cJSON_ArrayForEach(e,item(r,"data")){
            const char *id=field(e,"broadcaster_login");
            if(!valid_name(id)||incomingCount==4)continue;
            Listing *entry=&incoming[incomingCount++];strcpy(entry->login,id);
            entry->live=cJSON_IsTrue(item(e,"is_live"));
            const char *img=field(e,"thumbnail_url");
            const char prefix[]="https://static-cdn.jtvnw.net/jtv_user_pictures/";
            if(!strncmp(img,prefix,sizeof prefix-1)){
                Blob art=fetch(img,NULL,256*1024);
                if(art.data)entry->avatar=decode_cover(art,true);
                free(art.data);
            }
        }
        cJSON_Delete(r);
    }else{
        char body[6000]="{\"query\":\"{";
        for(int i=0;i<jobCount;i++){
            char fragment[190];snprintf(fragment,sizeof fragment," f%d:user(login:\\\"%s\\\"){stream{game{displayName}}}",i,jobNames[i]);
            strcat(body,fragment);
        }
        strcat(body,"}\"}");
        Blob b=fetch("https://gql.twitch.tv/gql",body,sizeof body*4);cJSON *r=b.data?cJSON_Parse((char*)b.data):NULL;free(b.data);
        for(int i=0;i<jobCount;i++){
            char alias[10];snprintf(alias,sizeof alias,"f%d",i);
            cJSON *stream=item(item(item(r,"data"),alias),"stream");
            Listing *entry=&incoming[incomingCount++];strcpy(entry->login,jobNames[i]);
            entry->live=cJSON_IsObject(stream)?1:cJSON_IsNull(stream)?0:-1;
            snprintf(entry->game,sizeof entry->game,"%s",field(item(stream,"game"),"displayName"));
        }
        cJSON_Delete(r);
    }
    SDL_AtomicSet(&directoryDone,1);return 0;
}
static void directory_tick(Uint32 now){
    bool changed=section!=lastSection||strcmp(input,lastQuery);
    if(changed){
        if(section==1)local_matches();
        lastSection=section;strcpy(lastQuery,input);due=now+350;
    }
    if(directoryThread&&SDL_AtomicGet(&directoryDone)){
        SDL_WaitThread(directoryThread,NULL);directoryThread=NULL;
        if(jobSection==section&&section==1&&!strcmp(jobQuery,input)){
            for(int i=0;i<incomingCount;i++){
                int k=0;while(k<suggestionCount&&strcmp(suggestions[k].login,incoming[i].login))k++;
                if(k==4)continue;
                if(k==suggestionCount)suggestionCount++;
                SDL_FreeSurface(suggestions[k].avatar);suggestions[k]=incoming[i];incoming[i].avatar=NULL;
            }
        }else if(jobSection==2&&section==2){
            char focus[26]="";if(row<nsave)strcpy(focus,saved[row]);
            memcpy(favoritesInfo,incoming,sizeof favoritesInfo);
            for(int i=1;i<nsave;i++){
                int j=i;Listing *cur=favorite_info(saved[i]);
                while(j&&cur&&cur->live==1){
                    Listing *prev=favorite_info(saved[j-1]);if(prev&&prev->live==1)break;
                    char tmp[26];strcpy(tmp,saved[j]);strcpy(saved[j],saved[j-1]);strcpy(saved[j-1],tmp);j--;
                }
            }
            if(saved_at(focus)>=0)row=saved_at(focus);
        }
        release_list(incoming,incomingCount);incomingCount=0;memset(jobToken,0,sizeof jobToken);
    }
    if(directoryThread||!due||(Sint32)(now-due)<0)return;
    due=0;jobSection=section;
    if(section==1&&strlen(input)>=3&&auth()==SIGNED_IN){
        strcpy(jobQuery,input);copy_token(jobToken);
    }else if(section==2&&nsave){memcpy(jobNames,saved,sizeof saved);jobCount=nsave;due=now+60000;}
    else return;
    SDL_AtomicSet(&directoryDone,0);
    directoryThread=SDL_CreateThreadWithStackSize(directory_worker,"directory",1024*1024,NULL);
}
