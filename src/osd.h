#pragma once
static bool paused,qualityMenu;
static int pick;
static Uint32 pausedAt,infoUntil;
static void shade(void){
    if(screen->format->BytesPerPixel!=4)return;
    SDL_LockSurface(screen);
    for(int y=0;y<screen->h;y++){
        int g=y<585?0:(y-585)*246/370;
        if(g>246)g=246;
        if(paused||qualityMenu)g+=((256-g)*64)>>8;
        if(!g)continue;
        Uint32 *p=pixel(screen,0,y);
        Uint32 base=rgb(0x080912);
        for(int x=0;x<screen->w;x++)p[x]=0xff000000|mix(p[x],base,g);
    }
    SDL_UnlockSurface(screen);
}
static void quality_panel(int requestedHeight){
    SDL_LockMutex(lock);
    int n=nchoices,opts[MAX_LEVELS];memcpy(opts,choices,sizeof opts);
    SDL_UnlockMutex(lock);
    if(!n)return;
    if(pick>=n)pick=n-1;
    int x=1330,y=70,step=n<=8?68:47,h=170+n*step;
    rounded(x,y,510,h,28,0x53566b);
    rounded(x+2,y+2,506,h-4,26,0x111320);
    symbol(S_SCREEN,x+53,y+54,32,LILAC);
    text(x+88,y+33,1,WHITE,TR("Video quality","Qualité vidéo"));
    for(int i=0;i<n;i++){
        int yy=y+92+i*step,cy=yy+(step-6)/2;
        if(i==pick)rounded(x+22,yy,466,step-6,14,MINT);
        char s[32];snprintf(s,sizeof s,"%dp",opts[i]);
        text(x+51,cy-17,0,i==pick?INK:WHITE,s);
        if(opts[i]>=720)text(x+152,cy-14,4,i==pick?INK:LILAC,opts[i]>=1080?"FULL HD":"HD");
        if(opts[i]==requestedHeight)symbol(S_CHECK,x+449,cy,32,i==pick?INK:MINT);
    }
    box(x+29,y+h-64,452,1,LINE);
    symbol(S_CROSS,x+54,y+h-35,24,0x92beff);
    text(x+79,y+h-49,4,GREY,TR("Apply and return to live","Appliquer et revenir au direct"));
}
static void overlay(Uint32 now){
    shade();
    int total=0,lag=behind(displayed,&total);
    int req=SDL_AtomicGet(&requested),vol=SDL_AtomicGet(&volume);
    int h=playingHeight?playingHeight:SDL_AtomicGet(&quality);
    char info[150];
    Channel *ch=lookup(selected);
    if(paused&&!qualityMenu){
        dot(960,482,62,0x101324);dot(960,482,57,MINT);
        symbol(S_PAUSE,960,482,56,INK);
    }
    if(lag>2500){
        snprintf(info,sizeof info,"- %d:%02d",lag/60000,lag/1000%60);
        rounded(85,713,117,36,10,0x4c3393);center(143,717,4,WHITE,info);
    }else live_badge(85,713);
    snprintf(info,sizeof info,"%dp",h);
    text(225,715,0,WHITE,info);
    if(paused)text(345,715,0,MINT,TR("Paused","En pause"));
    portrait(118,815,selected,ch);
    fit(174,768,970,2,WHITE,ch?ch->display:selected,selected);
    if(req&&req!=SDL_AtomicGet(&quality))snprintf(info,sizeof info,TR("Switching to %dp...","Passage en %dp..."),req);
    else if(now<until)snprintf(info,sizeof info,"%s",message);
    else snprintf(info,sizeof info,"%s%s",ch?ch->game:"Twitch",saved_at(selected)>=0?TR("   ·   Favorite","   ·   En favoris"):"");
    fit(175,833,950,0,0xe2e1f3,info,"Twitch");
    bool silent=!sound||SDL_AtomicGet(&muted)||vol==0;
    symbol(silent?S_MUTE:S_SOUND,1485,831,40,WHITE);
    rounded(1528,827,190,8,4,0x7d7e89);
    if(!silent)rounded(1528,827,190*vol/100,8,4,MINT);
    snprintf(info,sizeof info,"%d %%",silent?0:vol);text(1744,813,0,WHITE,info);
    int length=total>0?1740*(total-lag)/total:1740;
    rounded(90,900,1740,8,4,0x63657c);
    for(int i=0;i<length;i+=6)box(90+i,900,length-i<6?length-i:6,8,mix(0x9875ff,MINT,i*256/1740));
    dot(90+length,904,12,WHITE);
    int x=control(85,983,S_CROSS,NULL,paused?TR("Resume","Reprendre"):"Pause");
    x=control(x,983,0,"OPTIONS",TR("Quality","Qualité"));
    x=control(x,983,S_LEFT_RIGHT,NULL,"10 s");
    x=control(x,983,S_UP_DOWN,NULL,"Volume");
    x=control(x,983,0,"R2",TR("Live","Direct"));
    x=control(x,983,S_TRIANGLE,NULL,TR("Sound","Son"));
    x=control(x,983,S_BOX,NULL,TR("Favorite","Favori"));
    control(x,983,S_CIRCLE,NULL,TR("Back","Retour"));
    if(qualityMenu)quality_panel(req);
}
static void status(const char *s,Uint32 now){
    backdrop();brand();
    bool error=SDL_AtomicGet(&failed)||SDL_AtomicGet(&decoderError);
    if(!error)waveform(875,374,24,now);
    else symbol(S_SCREEN,960,374,56,LILAC);
    center(960,467,1,LILAC,selected);
    center(960,538,2,WHITE,s);
    if(!error&&SDL_AtomicGet(&adBreak))center(960,632,0,GREY,TR("Playback will resume automatically","Le direct reprendra automatiquement"));
    control(810,985,S_CIRCLE,NULL,TR("Back to channels","Retour aux chaînes"));
}
