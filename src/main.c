#define SDL_MAIN_HANDLED
#ifdef _WIN32
#include <SDL.h>
#define ROOT ""
#define SAVE "build/ondes-favoris.txt"
#else
#include <SDL2/SDL.h>
#define ROOT "/app0/"
#define SAVE "/data/ondes-favoris.txt"
#endif
#include "hls.h"
static SDL_atomic_t cancel;
static bool stopped(void){return SDL_AtomicGet(&cancel)!=0;}
static SDL_atomic_t french;
#define TR(en,fr) (SDL_AtomicGet(&french)?(fr):(en))
#include "twitch.h"
#include "video.h"
#include "update.h"
#include "account.h"
#ifdef _WIN32
static const char *settingsPath="build/ondes-settings.txt";
#else
static const char *settingsPath="/data/ondes-settings.txt";
#endif
static const int resolutions[]={360,480,720,1080};

static int preferredHome,preferredQuality=1;
static void load_settings(void){
    int h,q,lang=1;
    FILE *f=fopen(settingsPath,"r");
    if(!f)return;
    if(fscanf(f,"%d %d %d",&h,&q,&lang)>=2&&h>=0&&h<4&&q>=0&&q<4){
        preferredHome=h;preferredQuality=q;SDL_AtomicSet(&french,lang==1);
    }
    fclose(f);
}
static bool save_settings(int h,int q,int lang){
    char temp[256];snprintf(temp,sizeof temp,"%s.tmp",settingsPath);
    FILE *f=fopen(temp,"w");
    if(!f)return false;
    bool ok=fprintf(f,"%d %d %d\n",h,q,lang)>0;
    if(fclose(f)!=0)ok=false;
#ifdef _WIN32
    if(ok)ok=MoveFileExA(temp,settingsPath,MOVEFILE_REPLACE_EXISTING)!=0;
#else
    if(ok)ok=rename(temp,settingsPath)==0;
#endif
    if(!ok){remove(temp);return false;}
    preferredHome=h;preferredQuality=q;SDL_AtomicSet(&french,lang==1);target=resolutions[q];return true;
}
#include "ui.h"

static SDL_Thread *netThread,*videoThread;
static bool playing,quitting,leaving,online;
#include "stick.h"
static bool recorded;
static void join(void);
static void refresh(void){
    if(!online){fail(TR("Network unavailable","Réseau indisponible"),0);return;}
    forget_channels();row=0;focusId=-1;
    SDL_AtomicSet(&cancel,0);SDL_AtomicSet(&failed,0);SDL_AtomicSet(&networkDone,0);
    SDL_AtomicSet(&countLive,0);
    netThread=SDL_CreateThreadWithStackSize(feed>=2?personal_feed:browse,"chaines",1024*1024,NULL);
    if(!netThread)fail(TR("Unable to load channels","Chargement impossible"),0);
}
static void join(void){
    if(netThread)SDL_WaitThread(netThread,NULL);
    if(videoThread)SDL_WaitThread(videoThread,NULL);
    netThread=videoThread=NULL;
}
static unsigned missing_art(void){
    unsigned mask=0;
    int start=row/6*6,n=list_size();
    for(int i=start;i<n&&i<start+6;i++){
        Channel *ch=lookup(name_at(i));
        if(ch&&(!SDL_AtomicGet(&ch->ready)||(*ch->imageURL&&!SDL_AtomicGet(&ch->portraitReady))))
            mask|=1u<<(ch-channels);
    }
    return mask;
}
static void request_visible_art(void){
    if(!SDL_AtomicGet(&networkDone))return;
    unsigned mask=missing_art();
    if(!mask)return;
    join();
    SDL_AtomicSet(&networkDone,0);
    netThread=SDL_CreateThreadWithStackSize(download_art,"apercus",1024*1024,(void*)(uintptr_t)mask);
    if(!netThread)SDL_AtomicSet(&networkDone,1);
}
static void start(void){
    const char *name=current();
    if(!valid_name(name)){notice(TR("Enter a channel name","Saisis le nom d'une chaîne"));return;}
    if(!online){notice(TR("Network unavailable","Réseau indisponible"));return;}
    strcpy(selected,name);
    SDL_AtomicSet(&cancel,1);join();
    paused=qualityMenu=recorded=false;until=0;
    SDL_AtomicSet(&interrupted,0);
    if(sound)SDL_PauseAudioDevice(sound,0);
    playing=true;infoUntil=SDL_GetTicks()+5000;
    SDL_AtomicSet(&failed,0);SDL_AtomicSet(&cancel,0);SDL_AtomicSet(&networkDone,0);
    netThread=SDL_CreateThreadWithStackSize(stream,"direct",2*1024*1024,NULL);
    videoThread=SDL_CreateThreadWithStackSize(decoder,"video",4*1024*1024,NULL);
    if(!netThread||!videoThread){SDL_AtomicSet(&cancel,1);SDL_AtomicSet(&decoderError,1);}
}
static void seek_to(int id){
    if(id<0)return;
    SDL_AtomicSet(&interrupted,1);
    if(videoThread)SDL_WaitThread(videoThread,NULL);
    clear_frames();decodeStart=displayed=id;SDL_AtomicSet(&interrupted,0);
    videoThread=SDL_CreateThreadWithStackSize(decoder,"video",4*1024*1024,NULL);
    if(!videoThread)SDL_AtomicSet(&decoderError,1);
    infoUntil=SDL_GetTicks()+3500;
}
static void toggle_pause(void){
    if(!lastVideo&&!paused)return;
    Uint32 now=SDL_GetTicks();
    if(sound)SDL_PauseAudioDevice(sound,!paused);
    if(!paused){paused=true;pausedAt=now;}
    else{
        paused=false;
        if(lastVideo){origin+=now-pausedAt;lastVideo=now;}
        if(move_by(displayed,0)>displayed){
            seek_to(move_by(displayed,0));notice(TR("Resuming from the earliest available point","Reprise au début de la mémoire disponible"));
        }
    }
}
static void quality_button(int b){
    SDL_LockMutex(lock);
    int n=nchoices,req=SDL_AtomicGet(&requested);
    if(n==0){SDL_UnlockMutex(lock);return;}
    if(!qualityMenu){
        pick=0;
        for(int i=0;i<n;i++)if(choices[i]==req)pick=i;
    }
    if(b==4||b==13)pick=(pick+n-1)%n;
    if(b==5||b==14)pick=(pick+1)%n;
    if(b==9)qualityMenu=!qualityMenu;
    if(b==1)qualityMenu=false;
    if(b==0||b==4||b==5){
        target=choices[pick];
        SDL_AtomicSet(&requested,target);qualityMenu=false;
    }
    SDL_UnlockMutex(lock);
}
static void live_button(int b){
    if(b==12){infoUntil=SDL_GetTicks()<infoUntil?0:SDL_GetTicks()+5000;return;}
    infoUntil=SDL_GetTicks()+3800;
    if(qualityMenu||b==9||b==4||b==5){quality_button(b);return;}
    if(b==1){leaving=true;SDL_AtomicSet(&cancel,1);}
    if(b==0)toggle_pause();
    if(b==2)toggle(selected);
    if(b==3)SDL_AtomicSet(&muted,!SDL_AtomicGet(&muted));
    if(b==13||b==14){
        int v=SDL_AtomicGet(&volume)+(b==13?5:-5);
        SDL_AtomicSet(&volume,v<0?0:v>100?100:v);SDL_AtomicSet(&muted,0);
    }
    if(b==15||b==16||b==18||b==19){
        int id=move_by(displayed,b==19?180:b==18?-30:b==15?-10:10);
        if(b==19&&paused)toggle_pause();
        if(id>=0 && id!=displayed)seek_to(id);
        else if(id>=0)notice(b==15||b==18?TR("Start of available playback","Début de la mémoire disponible"):TR("Already live","Déjà en direct"));
    }
}
static void switch_feed(int id){
    SDL_AtomicSet(&cancel,1);join();
    feed=id;world=id==1;refresh();
}
static void account_button(int b){
    int state=auth();
    if(b==1){onRail=true;nav=section;return;}
    if((state==OFFLINE_ACCOUNT||state==AUTH_ERROR)&&b==4){
        if(staySigned&&!vault("",true)){notice(TR("Could not clear saved session","Effacement de session impossible"));return;}
        staySigned=!staySigned;
        return;
    }
    if(state==SIGNED_IN&&b==2&&staySigned){
        if(!vault("",true)){notice(TR("Could not clear saved session","Effacement de session impossible"));return;}
        staySigned=false;memset(refreshKey,0,sizeof refreshKey);
    }
    if(state==SIGNED_IN&&b==0){section=nav=0;switch_feed(preferredHome==3?3:2);return;}
    if(state==SIGNED_IN&&b!=2)return;
    if(b!=0&&state!=SIGNED_IN)return;
    if(feed>=2)switch_feed(0);
    clear_account();
    if(state==SIGNED_IN||state==WAIT_CODE||state==REQUEST_CODE)return;
    if(!online){notice(TR("Network unavailable","Réseau indisponible"));return;}
    SDL_AtomicSet(&authState,REQUEST_CODE);
    authThread=SDL_CreateThreadWithStackSize(sign_in,"twitch-auth",1024*1024,NULL);
    if(!authThread)auth_error();
}
static void button(int b){
    if(leaving)return;
    if(playing){live_button(b);return;}
    if(b==3){section=nav=section==1?0:1;row=0;onRail=false;return;}
    if(b==12){onRail=!onRail;nav=section;return;}
    if(onRail){
        if(b==13)nav=(nav+6)%7;
        if(b==14)nav=(nav+1)%7;
        if(b==0||b==16){section=nav;row=0;onRail=false;}
        if(b==1)onRail=false;
        return;
    }
    if(section==6){
        if(b==13)row=(row+2)%3;
        if(b==14)row=(row+1)%3;
        if(b==1){onRail=true;nav=section;}
        if(b==0||b==15||b==16){
            int step=b==15?3:1;
            int h=row==0?(preferredHome+step)%4:preferredHome;
            int q=row==1?(preferredQuality+step)%4:preferredQuality;
            int lang=SDL_AtomicGet(&french) ^ (row==2);
            if(!save_settings(h,q,lang))notice(TR("Unable to save settings","Enregistrement impossible"));
        }
        return;
    }
    if(section==5){account_button(b);return;}
    if(section==4){
        int state=ustate();
        if(b==1){onRail=true;nav=section;}
        if(b==0&&state==U_READY)run_update(true);
        else if(b==0&&state==U_FETCH)SDL_AtomicSet(&cancelUpdate,1);
        else if(b==0||b==11)run_update(false);
        return;
    }
    if(section==2&&b==11){lastSection=-1;return;}
    if(b==11||((b==4||b==5)&&section==0)){
        int modes=auth()==SIGNED_IN?4:2;
        switch_feed((feed+(b==11?0:b==4?modes-1:1))%modes);return;
    }
    if(section==1){
        if(strcmp(input,lastQuery))local_matches();
        if(b==5&&suggestionCount){suggestionFocus=(suggestionFocus+1)%suggestionCount;return;}
        if(suggestionFocus>=0){
            if(b==0){strcpy(input,suggestions[suggestionFocus].login);suggestionFocus=-1;start();return;}
            if(b==15||b==16){suggestionFocus=(suggestionFocus+suggestionCount+(b==15?-1:1))%suggestionCount;return;}
            suggestionFocus=-1;if(b==1||b==14)return;
        }
        if(b==2){if(*input)input[strlen(input)-1]=0;return;}
        if(b==18){*input=0;return;}
        if(b==19){start();return;}
    }
    if(b==18||b==19){
        const int defaults[]={360,480,720,1080};
        int i=0;
        while(i<3 && defaults[i]<target)i++;
        if(b==18)i=(i+3)%4;
        else if(defaults[i]<=target)i=(i+1)%4;
        target=defaults[i];return;
    }
    if(b==2){toggle(current());return;}
    if(b==9){start();return;}
    if(b==1){
        onRail=true;nav=section;return;
    }
    if(section!=1){
        int n=list_size();
        if(b==15&&row%3==0){onRail=true;nav=section;return;}
        if(b==15&&row)row--;
        if(b==16&&row+1<n)row++;
        if(b==13&&row>=3)row-=3;
        if(b==14&&row/3+1<=(n-1)/3)row=row+3<n?row+3:n-1;
        if(b==0)start();
        return;
    }
    if(b==13)ky=(ky+4)%5;
    if(b==14)ky=(ky+1)%5;
    if(b==15){if(kx==0){onRail=true;nav=section;}else kx--;}
    if(b==16)kx=(kx+1)%8;
    if(b==0){
        int k=ky*8+kx;
        if(k==39){start();return;}
        if(k==38){input[0]=0;return;}
        if(k==37){if(*input)input[strlen(input)-1]=0;return;}
        size_t len=strlen(input);
        if(len<25){input[len]=keys[k];input[len+1]=0;}
    }
}

int main(int argc,char **argv){
    (void)argc;(void)argv;
    av_log_set_level(AV_LOG_ERROR);
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK|SDL_INIT_TIMER))return 1;
    SDL_Window *window=SDL_CreateWindow("Ondes",SDL_WINDOWPOS_UNDEFINED,SDL_WINDOWPOS_UNDEFINED,1920,1080,0);
    if(!window)return 2;
    screen=SDL_GetWindowSurface(window);
    if(!screen||!load_font())return 3;
    lock=SDL_CreateMutex();SDL_AtomicSet(&volume,100);
    if(!lock)return 4;
    SDL_Joystick *pad=SDL_JoystickOpen(0);
    if(!SDL_InitSubSystem(SDL_INIT_AUDIO)){
        SDL_AudioSpec want={0};want.freq=48000;want.format=AUDIO_S16SYS;want.channels=2;want.samples=1024;
        sound=SDL_OpenAudioDevice(NULL,0,&want,NULL,0);
        if(sound) SDL_PauseAudioDevice(sound,0);
    }
#ifdef _WIN32
    fixture=argc>1&&!strcmp(argv[1],"--fixture");
#endif
#ifdef _WIN32
    if(argc>1&&!strcmp(argv[1],"--device-test")){
        online=init_net();section=nav=5;
        home(SDL_GetTicks());SDL_SaveBMP(screen,"build/signin.bmp");
        button(0);
        for(int i=0;i<2000&&auth()==REQUEST_CODE;i++)SDL_Delay(10);
        bool ok=auth()==WAIT_CODE&&*publicCode&&qrReady;
        clear_account();end_net();
        if(ok)puts("OK - Twitch issued a device code, login cancelled");
        return ok?0:29;
    }
    if(argc>1&&!strcmp(argv[1],"--account-test")){
        fixture=true;online=true;section=nav=5;
        vaultName="Ondes-PS4/AutomatedTest";vault("",true);
        button(4);if(!staySigned)return 30;
        button(0);
        for(int i=0;i<100&&auth()==REQUEST_CODE;i++)SDL_Delay(10);
        if(auth()!=WAIT_CODE)return 22;
        home(SDL_GetTicks());SDL_SaveBMP(screen,"build/account.bmp");
        for(int i=0;i<400&&auth()==WAIT_CODE;i++)SDL_Delay(10);
        if(auth()!=SIGNED_IN||!vault(refreshKey,false))return 23;
        clear_account();authThread=SDL_CreateThread(restore_session,"restore-test",NULL);
        for(int i=0;i<200&&auth()!=SIGNED_IN;i++)SDL_Delay(10);
        if(auth()!=SIGNED_IN)return 31;
        section=1;strcpy(input,"alp");directory_tick(1000);directory_tick(1500);
        for(int i=0;i<100&&!SDL_AtomicGet(&directoryDone);i++)SDL_Delay(10);
        directory_tick(1600);
        if(suggestionCount!=1||strcmp(suggestions[0].login,"alpha")||suggestions[0].live!=1)return 32;
        home(SDL_GetTicks());SDL_SaveBMP(screen,"build/search-results.bmp");
        section=2;nsave=2;strcpy(saved[0],"beta");strcpy(saved[1],"alpha");
        directory_tick(2000);directory_tick(2400);
        for(int i=0;i<100&&!SDL_AtomicGet(&directoryDone);i++)SDL_Delay(10);
        directory_tick(2500);
        if(strcmp(saved[0],"alpha")||favorite_info("alpha")->live!=1||favorite_info("beta")->live!=0)return 33;
        section=nav=5;
        button(0);join();
        if(feed!=2||list_size()!=1||strcmp(current(),"alpha"))return 24;
        button(5);join();
        if(feed!=3||list_size()!=1||strcmp(current(),"beta"))return 25;
        home(SDL_GetTicks());SDL_SaveBMP(screen,"build/similar.bmp");
        offlineTest=true;button(11);join();
        if(feed!=3||list_size()!=2)return 28;
        section=nav=5;button(2);join();
        if(auth()!=OFFLINE_ACCOUNT||*token||feed||vault(refreshKey,false))return 26;
        denyTest=true;button(0);
        for(int i=0;i<250&&auth()!=AUTH_ERROR;i++)SDL_Delay(10);
        if(auth()!=AUTH_ERROR)return 27;
        clear_account();puts("OK - simulated login, pending, follows, suggestions, logout and denied access");return 0;
    }
    if(argc>1&&!strcmp(argv[1],"--update-test")){
        if(!init_net())return 11;
        check_worker(NULL);
        if(ustate()!=U_CURRENT&&ustate()!=U_READY&&ustate()!=U_SAVED)return 12;
        section=4;home(SDL_GetTicks());SDL_SaveBMP(screen,"build/update.bmp");
        printf("GitHub version %d / %d bytes\n",remote.number,remote.size);
        update_state(U_READY);home(SDL_GetTicks());SDL_SaveBMP(screen,"build/update-ready.bmp");
        update_state(U_FETCH);download_worker(NULL);
        if(ustate()!=U_SAVED)return 13;
        remote.hash[0]=remote.hash[0]=='0'?'1':'0';
        if(verified(remote.path,&remote))return 14;
        puts("Download OK, invalid hash rejected");return 0;
    }
#endif
    load_settings();target=resolutions[preferredQuality];
    section=nav=preferredHome==1?2:preferredHome>=2?5:0;
    read_saved();online=init_net();refresh();
    if(online
#ifdef _WIN32
       &&!fixture
#endif
       &&vault(refreshKey,false)){
        staySigned=true;SDL_AtomicSet(&authState,REQUEST_CODE);
        authThread=SDL_CreateThreadWithStackSize(restore_session,"restore",1024*1024,NULL);
        if(!authThread)auth_error();
    }
    if(online
#ifdef _WIN32
        &&!fixture
#endif
    )run_update(false);
    Uint32 redraw=0;
    int prevUpdate=-1,prevAuth=-1;
    bool wasLoading=true;
#ifdef _WIN32
    int frames=0;Uint32 began=SDL_GetTicks();int result=1;
#endif
    while(!quitting){
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_QUIT)quitting=true;
            if(e.type==SDL_JOYBUTTONDOWN){button(e.jbutton.button);redraw=0;}
            if(e.type==SDL_JOYDEVICEADDED&&!pad)pad=SDL_JoystickOpen(e.jdevice.which);
            if(e.type==SDL_JOYDEVICEREMOVED&&pad&&SDL_JoystickInstanceID(pad)==e.jdevice.which){
                SDL_JoystickClose(pad);pad=NULL;
            }
        }
        Uint32 now=SDL_GetTicks();
        if(!playing&&online)directory_tick(now);
        if(SDL_AtomicSet(&vaultFailed,0))notice(TR("Session could not be saved","Session non enregistrée"));
        int dir=read_stick(pad,now);
        if(dir){button(dir);redraw=0;}
        if(prevUpdate!=ustate()){prevUpdate=ustate();redraw=0;}
        if(prevAuth!=auth()){
            prevAuth=auth();redraw=0;
            if(prevAuth==SIGNED_IN&&!playing&&section==5&&!onRail){section=nav=0;switch_feed(preferredHome==3?3:2);}
            if(prevAuth==AUTH_ERROR)notice(TR("Sign in to Twitch again","Connexion Twitch à renouveler"));
        }
        if(!playing&&feed>=2&&auth()!=SIGNED_IN)switch_feed(0);
        bool dirty=false;
        if(leaving){
            status(TR("Returning home","Retour à l'accueil"),now);SDL_UpdateWindowSurface(window);
            if(sound) SDL_PauseAudioDevice(sound,1);
            join();clear_player();playing=leaving=paused=qualityMenu=false;SDL_AtomicSet(&failed,0);SDL_AtomicSet(&cancel,0);
            int count=SDL_AtomicGet(&countLive);
            if(!count)refresh();
            focusId=-1;redraw=0;continue;
        }
        if(!playing){
            if(now>=redraw){
                request_visible_art();
                bool loading=!SDL_AtomicGet(&networkDone);
                if(redraw&&scrolling&&!loading&&!wasLoading&&!onRail&&row<list_size()&&
                   focusId==section*100+row&&(!until||now>until+350))advance_title(now);
                else home(now);
                wasLoading=loading;dirty=true;
                redraw=now+(scrolling?23:loading?85:section==4&&ustate()==U_FETCH?100:section==1?220:350);
                if(until>now&&until<redraw)redraw=until;
            }
        }else{
            int change=SDL_AtomicSet(&jumpTo,0);
            if(change)seek_to(change-1);
            bool got=(!paused||!lastVideo)&&render_frame(screen,now);
            if(got&&!recorded){remember();recorded=true;}
            if(got&&paused)pausedAt=now;
            if(got||(lastVideo && (paused || now-lastVideo<=900) && now>=redraw)){
                if(!got&&latest)paint_video(screen,latest);
                if(paused||qualityMenu||now<infoUntil)overlay(now);
                dirty=true;redraw=now+(paused?350:120);
                if(until>now&&until<redraw)redraw=until;
            }else if((!lastVideo||(!paused&&now-lastVideo>900))&&now>=redraw){
                const char *s=SDL_AtomicGet(&adBreak)?TR("Ad break","Pause publicitaire filtrée"):lastVideo?TR("Resuming stream...","Reprise du direct..."):TR("Connecting to stream...","Connexion au direct...");
                if(SDL_AtomicGet(&failed))s=problem;
                if(SDL_AtomicGet(&decoderError))s=TR("Playback failed. Try a lower quality","Décodage impossible. Essaie une qualité inférieure");
                status(s,now);
                if(qualityMenu)overlay(now);
                dirty=true;redraw=now+80;
            }
#ifdef _WIN32
            if(got)frames++;
#endif
        }
        if(dirty)SDL_UpdateWindowSurface(window);
#ifdef _WIN32
#include "../tests/smoke.h"
#endif
        SDL_Delay(playing?2:10);
    }
    SDL_AtomicSet(&cancelUpdate,1);
    SDL_AtomicSet(&cancel,1);join();clear_player();
    if(updater)SDL_WaitThread(updater,NULL);
    if(directoryThread)SDL_WaitThread(directoryThread,NULL);
    release_list(suggestions,suggestionCount);release_list(incoming,incomingCount);
    clear_account();end_net();
    if(sound)SDL_CloseAudioDevice(sound);
    if(pad)SDL_JoystickClose(pad);
    forget_channels();SDL_DestroyMutex(lock);SDL_FreeSurface(atlas);SDL_FreeSurface(wall);SDL_DestroyWindow(window);SDL_Quit();
#ifdef _WIN32
    return result;
#else
    return 0;
#endif
}
