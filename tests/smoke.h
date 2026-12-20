static int phase,freezeCount,initialLevel,secondHeight;
static Uint32 markTime;
#define CHECK_TEST(expr) do{if(!(expr)){fprintf(stderr,"Failed at %d: %s\n",__LINE__,#expr);goto test_done;}}while(0)
if(now-began>55000){fprintf(stderr,"Timeout in phase %d / %d frames\n",phase,frames);break;}
if(!playing && SDL_AtomicGet(&networkDone)){
    CHECK_TEST(list_size()>0);
    CHECK_TEST(!direction(3000,0,10)&&direction(29000,0,20)==16&&!direction(28000,0,100));
    CHECK_TEST(direction(28000,0,400)==16&&!direction(0,0,430));
    CHECK_TEST(direction(0,-26000,450)==13&&!direction(0,0,490));
    settingsPath="build/test-settings.txt";
    button(12);button(13);button(0);CHECK_TEST(section==6);
    button(16);button(14);button(16);CHECK_TEST(preferredHome==1&&target==720);
    preferredHome=preferredQuality=0;load_settings();CHECK_TEST(preferredHome==1&&preferredQuality==2);
    home(now);SDL_SaveBMP(screen,"build/settings.bmp");
    button(14);button(0);CHECK_TEST(SDL_AtomicGet(&french));
    SDL_AtomicSet(&french,0);load_settings();CHECK_TEST(SDL_AtomicGet(&french));
    button(0);button(13);CHECK_TEST(!SDL_AtomicGet(&french));
    button(15);button(13);button(15);remove(settingsPath);
    button(12);button(13);button(0);CHECK_TEST(section==5);
    button(12);button(13);button(0);CHECK_TEST(section==4);
    button(12);button(14);button(14);button(14);button(0);CHECK_TEST(section==0);
    row=0;home(now);
    if(fixture){
        strcpy(channels[0].title,"Une longue émission avec des invités et des jeux en direct");
        home(now+2800);
        CHECK_TEST(scrolling);
        advance_title(now+2900);
        CHECK_TEST(scrolling);
        SDL_Rect clip;SDL_GetClipRect(screen,&clip);
        CHECK_TEST(clip.w==screen->w&&clip.h==screen->h);
        button(12);home(now+2900);
        CHECK_TEST(!scrolling);
        button(12);home(now+3000);
        CHECK_TEST(!scrolling);
    }
    if(!fixture){
        SDL_SaveBMP(screen,"build/home.bmp");
        int previews=0,avatars=0;
        for(int i=0;i<list_size();i++){
            previews+=channels[i].preview!=NULL;
            avatars+=channels[i].portrait!=NULL;
        }
        printf("Loaded %d previews and %d portraits / %d channels\n",previews,avatars,list_size());
        CHECK_TEST(previews>0 && previews<=6 && avatars<=6);
        if(list_size()>6){
            CHECK_TEST(!SDL_AtomicGet(&channels[6].ready));
            button(14);button(14);CHECK_TEST(row==6);
            request_visible_art();
            join();
            CHECK_TEST(SDL_AtomicGet(&channels[6].ready)&&!missing_art());
            if(list_size()>12)CHECK_TEST(!SDL_AtomicGet(&channels[12].ready));
            button(13);button(13);CHECK_TEST(row==0&&!missing_art());
            puts("OK - next page on demand, first page cached");
        }
    }
    button(3);button(0);CHECK_TEST(section==1 && !strcmp(input,"a"));
    button(2);CHECK_TEST(!input[0]);button(0);button(0);button(2);CHECK_TEST(!strcmp(input,"a"));
    button(18);CHECK_TEST(!input[0]);button(1);CHECK_TEST(onRail);button(1);home(now);SDL_SaveBMP(screen,"build/search.bmp");
    button(3);button(12);button(14);button(14);button(0);CHECK_TEST(section==2);
    home(now);SDL_SaveBMP(screen,"build/favorites.bmp");
    button(12);button(13);button(13);button(0);CHECK_TEST(section==0);
    button(19);CHECK_TEST(target==720);button(18);CHECK_TEST(target==480);
    if(argc>1&&valid_name(argv[1])){section=1;strcpy(input,argv[1]);}
    button(9);
    printf("Opening: %s\n",selected);fflush(stdout);
}
if(playing&&(SDL_AtomicGet(&failed)||SDL_AtomicGet(&decoderError))){
    fprintf(stderr,"Playback failed: %s / decode=%d\n",problem,SDL_AtomicGet(&decoderError));break;
}
if(playing && phase==0 && frames>=34){
    initialLevel=playingHeight;freezeCount=frames;
    button(0);CHECK_TEST(paused&&SDL_GetAudioDeviceStatus(sound)==SDL_AUDIO_PAUSED);
    button(14);CHECK_TEST(SDL_AtomicGet(&volume)==95);button(13);
    button(3);CHECK_TEST(SDL_AtomicGet(&muted));button(3);
    button(9);CHECK_TEST(qualityMenu);
    markTime=now;phase++;
}else if(phase==1 && now-markTime>=600){
    CHECK_TEST(frames==freezeCount && playingHeight==verifiedHeight);
    if(fixture)SDL_SaveBMP(screen,"build/player.bmp");
    else SDL_SaveBMP(screen,"build/live-menu.bmp");
    button(1);button(0);CHECK_TEST(!paused&&!qualityMenu&&!leaving);
    CHECK_TEST(SDL_GetAudioDeviceStatus(sound)==SDL_AUDIO_PLAYING);
    phase++;
}else if(phase==2 && frames>=101 && displayed>0){
    button(15);CHECK_TEST(displayed==0);phase++;
}else if(phase==3 && frames>=113){
    button(19);CHECK_TEST(displayed>0);phase++;
}else if(phase==4 && frames>=130){
    button(9);
    CHECK_TEST(nchoices>=2);
    button(pick?13:14);
    secondHeight=choices[pick];CHECK_TEST(initialLevel!=secondHeight);
    button(0);CHECK_TEST(!qualityMenu && SDL_AtomicGet(&requested)==secondHeight);
    phase++;
}else if(phase==5 && playingHeight==secondHeight && lastVideo){
    CHECK_TEST(verifiedHeight==secondHeight);
    printf("Switched %dp -> %dp at frame %d\n",initialLevel,verifiedHeight,frames);
    freezeCount=frames;
    phase++;
}else if(phase==6 && frames-freezeCount>35){
    CHECK_TEST(SDL_AtomicGet(&decodedAudio)>96000&&nrecent==1);
    button(1);CHECK_TEST(leaving);
    join();clear_player();playing=leaving=false;home(now);
    if(fixture){
        CHECK_TEST(ad_requests==0 && polls>=4 && lowRequests>0);
        for(int i=0;i<80;i++){
            Blob b={malloc(1),1,200};b.data[0]=i;
            CHECK_TEST(push((Chunk){b,false,false,2000,480,NULL})==i);
        }
        int cursor=0,total=0;
        Chunk remaining;
        CHECK_TEST(take(&cursor,&remaining)&&remaining.reset&&cursor==20);
        CHECK_TEST(remaining.blob.data[0]==20);
        CHECK_TEST(remaining.blob.data==history.c[20].blob.data);
        CHECK_TEST(move_by(0,0)==20 && move_by(79,-10)==74 && move_by(24,180)==79);
        CHECK_TEST(behind(20,&total)==118000 && total==120000);
        release_history();
        CHECK_TEST(remaining.blob.data[0]==20);
        av_buffer_unref(&remaining.owner);
        printf("OK - 160 s simulated, 120 s retained, expired position recovered\n");
    }
    printf("OK - %d frames, pause, volume, mute, seek, live edge, quality, menu. Ad requests: %d\n",frames,ad_requests);
    result=0;
    test_done: break;
}
#undef CHECK_TEST
