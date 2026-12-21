#pragma once
static Channel *lookup(const char *s){
    int n=SDL_AtomicGet(&countLive);
    for(int i=0;i<n;i++)if(!strcmp(channels[i].login,s))return &channels[i];
    return NULL;
}
static void sidebar(void){
    const char *sections[]={TR("Home","Accueil"),TR("Search","Recherche"),TR("Favorites","Favoris"),TR("Recent","Récents"),TR("Update","Mise à jour"),TR("Account","Compte"),TR("Settings","Réglages")};
    brand();
    box(295,36,1,996,0x292a40);
    for(int i=0;i<7;i++){
        int y=255+i*97;
        bool active=onRail&&nav==i;
        Uint32 color=active?INK:section==i?MINT:GREY;
        if(active||i==section){
            rounded(34,y-36,232,72,19,active?MINT:0x20363e);
            if(!active)rounded(34,y-18,5,36,2,MINT);
        }
        if(i==6){for(int j=0;j<3;j++){box(60,y-10+j*10,32,3,color);dot(66+(j%2)*17,y-9+j*10,4,color);}}
        else if(i==5){dot(76,y-8,8,color);rounded(62,y+3,28,12,6,color);}
        else symbol(i==4?S_DOWN:(enum Symbol)i,76,y,32,color);
        if(i==4)box(65,y+13,22,3,color);
        text(110,y-17,0,color,sections[i]);
    }
    if(ustate()==U_READY||ustate()==U_SAVED||ustate()==U_FETCH){
        rounded(48,891,200,43,16,0x263346);
        dot(71,913,6,MINT);
        text(89,899,4,MINT,ustate()==U_READY?TR("Available","Disponible"):ustate()==U_FETCH?TR("Downloading","En cours"):TR("Downloaded","Téléchargée"));
    }
    text(55,125,4,LILAC,"PS4   /   v1.53");
    if(nsave){
        char n[8];snprintf(n,sizeof n,"%d",nsave);
        center(235,435,4,onRail&&nav==2?INK:GREY,n);
    }
    keycap(67,1005,"R3");text(139,988,0,GREY,"Menu");
}
static void heading(void){
    const char *titles[]={TR("Live now","En direct"),TR("Find a channel","Rechercher une chaîne"),TR("My favorites","Mes favoris"),TR("Recently watched","Derniers directs"),TR("Updates","Mises à jour"),TR("Twitch account","Compte Twitch"),TR("Settings","Réglages")};
    text(342,49,2,WHITE,titles[section]);
    if(section==6)return;
    if(section==5){text(1510,65,0,LILAC,TR("Twitch   /   Sign in","Twitch   /   Connexion"));return;}
    if(section==0&&auth()==SIGNED_IN){
        const char *names[]={TR("French","Français"),TR("Global","Monde"),TR("Following","Suivis"),TR("For you","Pour toi")};
        keycap(739,81,"L1");
        for(int i=0;i<4;i++)center(860+i*151,63,0,feed==i?WHITE:GREY,names[i]);
        rounded(829+feed*151,108,62,4,2,MINT);keycap(1441,81,"R1");
    }else if(section==0){
        keycap(843,81,"L1");
        center(1008,63,0,world?GREY:WHITE,TR("French","En français"));
        center(1189,63,0,world?WHITE:GREY,TR("Global","Monde"));
        rounded(world?1158:977,108,62,4,2,MINT);
        keycap(1292,81,"R1");
    }
    if(section==4){text(1620,65,0,LILAC,"GitHub Releases");return;}
    char s[20];snprintf(s,sizeof s,"%dp",target);
    keycap(1554,81,"L2");symbol(S_SCREEN,1653,81,32,LILAC);
    text(1682,64,0,WHITE,s);keycap(1795,81,"R2");
}
static void portrait(int x,int y,const char *login,Channel *ch){
    if(ch&&SDL_AtomicGet(&ch->portraitReady)&&ch->portrait){
        SDL_Rect dst={x-AVATAR/2,y-AVATAR/2,0,0};
        SDL_BlitSurface(ch->portrait,NULL,screen,&dst);return;
    }
    Uint32 colors[]={0x534098,0x186c66,0x914360,0x275285,0x714395};
    char initial[2]={login[0]>='a'&&login[0]<='z'?login[0]-32:login[0],0};
    dot(x,y,AVATAR/2,colors[(unsigned)login[0]%5]);center(x,y-20,1,WHITE,initial);
}
static void live_badge(int x,int y){
    rounded(x,y,117,36,10,RED);dot(x+17,y+18,5,WHITE);text(x+31,y+4,4,WHITE,TR("LIVE","DIRECT"));
}
// Hold the start and end of the selected title. Only this line moves.
static Uint32 focusSince;
static int focusId=-1;
static bool scrolling;
static void card_title(int x,int y,const char *title,const char *login,bool focus,Uint32 now){
    const int limit=COVER_W-80;
    if(focus){
        char line[400];clean_caption(line,title);
        int overflow=width(1,line)-limit;
        if(overflow>0){
            int travel=overflow*16;
            int t=(int)((now-focusSince)%(travel+4400));
            if(t>=1800 && t<travel+3600){
                int offset=(t-1800)/16;
                scrolling=offset<overflow;
                if(offset>overflow)offset=overflow;
                SDL_Rect old,mask={x-1,y,limit+2,41};
                SDL_GetClipRect(screen,&old);
                SDL_SetClipRect(screen,&mask);
                text(x-offset,y,1,WHITE,line);
                SDL_SetClipRect(screen,&old);
                return;
            }
        }
    }
    fit(x,y,limit,1,WHITE,title,login);
}
static void card(int i,int x,int y,Uint32 now){
    const char *login=name_at(i);
    Channel *ch=lookup(login);
    bool focus=i==row&&!onRail;
    const int w=COVER_W,h=COVER_H;
    if(focus){
        rounded(x-14,y-14,w+28,h+119,28,0x273148);
        for(int k=0;k<76;k++)box(x-14,y+h+k,w+28,1,mix(0x173b40,0x273148,k*256/75));
        rounded(x-13,y-13,w+26,h+26,29,0x145057);
        rounded(x-8,y-8,w+16,h+16,24,MINT);
        rounded(x-3,y-3,w+6,h+6,19,BG);
    }
    if(ch&&SDL_AtomicGet(&ch->ready)&&ch->preview){
        SDL_Rect dst={x,y,w,h};SDL_BlitSurface(ch->preview,NULL,screen,&dst);
    }else{
        Uint32 c[]={0x252044,0x1c2d40,0x332139,0x152e36};
        rounded(x,y,w,h,17,c[(unsigned)login[0]%4]);
        waveform(x+192,y+126,13,ch?now:0);
        center(x+w/2,y+161,0,WHITE,login);
    }
    Listing *favStatus=section==2?favorite_info(login):NULL;
    if(ch&&(!favStatus||favStatus->live!=0)){
        char audience[40];int n=ch->viewers;
        if(n>=1000)snprintf(audience,sizeof audience,"%d %03d",n/1000,n%1000);
        else snprintf(audience,sizeof audience,"%d",n);
        live_badge(x+15,y+15);
        rounded(x+15,y+h-52,width(4,audience)+59,37,11,0x0d0e18);
        symbol(S_EYE,x+36,y+h-33,24,WHITE);text(x+57,y+h-47,4,WHITE,audience);
    }
    if(section==2){
        Listing *f=favorite_info(login);
        if(!ch&&f&&f->live==1)live_badge(x+15,y+15);
        else if(!ch||(f&&f->live==0))text(x+20,y+18,0,GREY,f&&f->live==0?TR("Offline","Hors ligne"):TR("Status unavailable","Statut indisponible"));
    }
    if(saved_at(login)>=0){dot(x+w-37,y+37,23,BG);symbol(S_STAR,x+w-37,y+37,24,0xff94be);}
    if(focus){dot(x+w-47,y+h-46,29,INK);dot(x+w-47,y+h-46,26,MINT);symbol(S_PLAY,x+w-46,y+h-46,24,INK);}
    portrait(x+31,y+325,login,ch);
    card_title(x+79,y+285,ch?ch->title:login,login,focus,now);
    if(ch){
        const char *display=ch->display;
        for(const unsigned char *p=(const unsigned char*)display;*p;p++)if(*p>127){display=login;break;}
        int len=width(0,display);
        if(len<=238){
            text(x+79,y+327,0,focus?MINT:LILAC,display);
            dot(x+95+len,y+345,3,0x72738d);
            fit(x+111+len,y+327,w-112-len,0,GREY,ch->game,"Twitch");
        }else fit(x+79,y+327,w-80,0,focus?MINT:LILAC,display,login);
    }else{
        Listing *f=section==2?favorite_info(login):NULL;
        fit(x+79,y+327,w-80,0,GREY,f&&*f->game?f->game:login,login);
    }
}
static void keyboard(Uint32 now){
    const char *value=input;
    int x=391,y=193;
    rounded(x,y,1406,111,25,LINE);rounded(x+2,y+2,1402,107,23,0x1a1b2c);
    symbol(S_FIND,x+52,y+55,40,MINT);
    fit(x+100,y+34,1160,1,*value?WHITE:GREY,*value?value:TR("Twitch username without @","Identifiant Twitch sans @"),"");
    if(*input&&!onRail&&now%1100<650)box(x+106+width(1,input),y+37,3,36,MINT);
    char n[12];snprintf(n,sizeof n,"%d / %d",(int)strlen(value),25);
    text(x+1292,y+38,0,GREY,n);
    for(int i=0;i<40;i++){
        int cx=x+i%8*178,cy=353+i/8*96;
        bool active=!onRail&&i==ky*8+kx;
        Uint32 paper=active?MINT:i==39?0x7952d4:i>=37?0x302a49:PANEL;
        Uint32 ink=active?INK:WHITE;
        if(active)rounded(cx-6,cy-6,172,102,24,0x214644);
        rounded(cx,cy,160,90,18,paper);
        char key[2]={i<37?keys[i]:0,0};
        if(i==37)symbol(S_ERASE,cx+80,cy+45,40,ink);
        else if(i==39){text(cx+33,cy+24,1,ink,TR("Play","Lire"));symbol(S_GO,cx+111,cy+45,32,ink);}
        else center(cx+80,cy+24,1,ink,i==38?TR("Clear","Vider"):key);
    }
}
static void search_matches(void){
    if(!*input)return;
    for(int i=0;i<suggestionCount;i++){
        int x=365+i*373;Listing *entry=&suggestions[i];
        bool active=!onRail&&suggestionFocus==i;
        rounded(x,854,358,88,16,active?MINT:PANEL);
        SDL_Rect dst={x+10,868,62,62};
        if(entry->avatar)SDL_BlitSurface(entry->avatar,NULL,screen,&dst);
        else portrait(x+42,898,entry->login,lookup(entry->login));
        fit(x+84,860,260,0,active?INK:WHITE,entry->login,entry->login);
        text(x+84,905,4,active?INK:MINT,entry->live==1?TR("LIVE","DIRECT"):entry->live==0?TR("Offline","Hors ligne"):TR("Favorite","Favori"));
    }
    if(!suggestionCount&&strlen(input)>=3)text(380,870,0,GREY,auth()==SIGNED_IN?TR("No matches yet","Aucun résultat pour le moment"):TR("Sign in to search Twitch","Connecte-toi pour rechercher sur Twitch"));
}
static void empty_page(Uint32 now){
    int x=1095;
    bool loading=section==0&&!SDL_AtomicGet(&failed);
    if(loading)waveform(x-66,435,18,now);
    else{
        dot(x,435,70,0x292344);symbol(section==2?S_HEART:section==3?S_HISTORY:S_SCREEN,x,435,56,LILAC);
    }
    center(x,545,1,WHITE,section==2?TR("No favorites yet","Aucun favori"):section==3?TR("No recent channels","Aucune chaîne récente"):loading?TR("Loading streams...","Chargement des directs..."):problem);
    if(section==2)center(x,603,0,GREY,TR("Press Square to save a channel here.","Appuie sur Carré pour garder une chaîne ici."));
    if(section==3)center(x,603,0,GREY,TR("Channels you watch during this session appear here.","Tu retrouveras ici les chaînes regardées pendant cette session."));
    if(!section&&!loading)center(x,603,0,GREY,TR("Press L3 to try again.","Appuie sur L3 pour réessayer."));
}
static void footer(Uint32 now){
    box(342,957,1510,1,0x343448);
    if(now<until){
        symbol(S_CHECK,367,1005,32,MINT);text(403,988,0,WHITE,message);return;
    }
    if(section==6&&!onRail){
        int p=control(342,1005,S_CROSS,NULL,TR("Change","Changer"));
        control(p,1005,S_CIRCLE,NULL,"Menu");return;
    }
    if(section==5&&!onRail){
        int a=auth();
        int p=control(342,1005,S_CROSS,NULL,a==SIGNED_IN?TR("Following","Suivis"):a==WAIT_CODE||a==REQUEST_CODE?TR("Cancel","Annuler"):TR("Sign in","Connexion"));
        p=control(p,1005,S_CIRCLE,NULL,TR("Back","Retour"));
        if(a==SIGNED_IN)control(p,1005,S_BOX,NULL,TR("Sign out","Déconnexion"));
        return;
    }
    if(section==1&&!onRail){
        int p=control(342,1005,S_CROSS,NULL,TR("Type","Saisir"));
        p=control(p,1005,0,"R1",TR("Results","Résultats"));
        p=control(p,1005,S_BOX,NULL,TR("Delete","Effacer"));
        p=control(p,1005,0,"L2",TR("Clear all","Tout effacer"));
        p=control(p,1005,0,"R2",TR("Play","Lire"));
        control(p,1005,S_CIRCLE,NULL,TR("Back","Retour"));return;
    }
    if(section==4&&!onRail){
        int pos=control(342,1005,S_CROSS,NULL,ustate()==U_FETCH?TR("Cancel","Annuler"):ustate()==U_READY?TR("Download","Télécharger"):TR("Check","Vérifier"));
        control(pos,1005,S_CIRCLE,NULL,"Menu");return;
    }
    int x=control(342,1005,S_CROSS,NULL,onRail?TR("Open","Ouvrir"):section==1?TR("Type","Saisir"):TR("Watch","Regarder"));
    x=control(x,1005,S_CIRCLE,NULL,onRail?TR("Back","Retour"):section==1?TR("Delete","Effacer"):"Menu");
    if(!onRail)x=control(x,1005,S_BOX,NULL,TR("Favorite","Favori"));
    x=control(x,1005,S_TRIANGLE,NULL,section==1?TR("Home","Accueil"):TR("Search","Recherche"));
    if(!onRail)control(x,1005,0,section==1?"OPTIONS":"L3",section==1?TR("Play","Lire"):TR("Refresh","Actualiser"));
    int n=list_size();
    if(n>6){
        int pages=(n+5)/6,active=row/6;
        int pos=1848-((pages-1)*23+45);
        for(int i=0;i<pages;i++){
            int len=i==active?45:11;
            rounded(pos,1000,len,10,5,i==active?MINT:0x52566f);
            pos+=len+12;
        }
    }
}
static void account_view(Uint32 now){
    int a=auth();
    char detail[160];strcpy(detail,TR("Watch channels you follow and discover similar streams.","Retrouve tes chaînes suivies et découvre des directs similaires."));
    if(a==SIGNED_IN)snprintf(detail,sizeof detail,TR("Signed in as %s","Connecté avec le compte %s"),loginName);
    if(a==WAIT_CODE)strcpy(detail,TR("Enter this code at twitch.tv/activate","Saisie manuelle sur twitch.tv/activate"));
    if(a==AUTH_ERROR)strcpy(detail,TR("Code expired or sign-in failed. Please try again.","Code expiré, accès refusé ou connexion impossible. Réessaie."));
    rounded(362,214,1458,576,38,0x191b32);
    if(a==WAIT_CODE&&qrReady){
        int n=qrcodegen_getSize(qr),scale=400/(n+8),side=(n+8)*scale;
        int x=585-side/2,y=490-side/2;
        rounded(x,y,side,side,16,WHITE);
        for(int j=0;j<n;j++)for(int i=0;i<n;i++)
            if(qrcodegen_getModule(qr,i,j))box(x+(i+4)*scale,y+(j+4)*scale,scale,scale,0);
    }else{
    dot(590,484,147,0x302a54);dot(590,484,117,0x15172a);
    waveform(527,484,18,a==REQUEST_CODE?now:0);
    }
    text(810,287,0,LILAC,a==WAIT_CODE&&qrReady?TR("SCAN WITH YOUR PHONE","SCANNE AVEC TON TÉLÉPHONE"):TR("TWITCH   /   VIEW FOLLOWED CHANNELS","TWITCH   /   LECTURE DES SUIVIS"));
    text(808,353,2,WHITE,a==WAIT_CODE?publicCode:a==SIGNED_IN?TR("Your streams","Tes directs"):a==REQUEST_CODE?TR("Signing in...","Connexion..."):TR("Your account","Ton compte"));
    text(810,462,0,WHITE,detail);
    if(a==WAIT_CODE){
        int left=(Sint32)(codeEnd-now)/1000;
        snprintf(detail,sizeof detail,TR("Code expires in %d min %02d s","Code valable encore %d min %02d s"),left>0?left/60:0,left>0?left%60:0);
    }else strcpy(detail,a==SIGNED_IN?TR("Use L1 and R1 to switch feeds on Home.","L1 et R1 changent de fil à l'accueil."):TR("Closing the app signs you out.","La connexion prend fin à la fermeture de l'application."));
    if(a==OFFLINE_ACCOUNT||a==AUTH_ERROR)snprintf(detail,sizeof detail,"L1   %s   [%s]",TR("Stay signed in","Rester connecté"),staySigned?TR("On","Oui"):TR("Off","Non"));
    text(810,518,0,GREY,detail);
    rounded(810,620,455,84,24,onRail?LINE:MINT);
    symbol(S_CROSS,858,662,32,onRail?WHITE:INK);
    text(900,642,1,onRail?WHITE:INK,a==SIGNED_IN?TR("View following","Voir mes suivis"):a==WAIT_CODE||a==REQUEST_CODE?TR("Cancel","Annuler"):TR("Sign in","Se connecter"));
}
static void update_view(Uint32 now){
    int state=ustate();
    bool available=state==U_READY||state==U_FETCH||state==U_SAVED;
    char title[100];strcpy(title,TR("Checking GitHub...","Recherche sur GitHub..."));
    if(available)snprintf(title,sizeof title,"Ondes %d.%02d",remote.number/100,remote.number%100);
    if(state==U_CURRENT)strcpy(title,TR("Ondes is up to date","Ondes est à jour"));
    if(state==U_ERROR||state==U_IDLE)strcpy(title,TR("Update check unavailable","Vérification indisponible"));
    rounded(362,214,1458,576,38,0x343556);
    rounded(364,216,1454,572,36,0x17192d);
    for(int i=0;i<3;i++)dot(602,489,162-31*i,i==0?0x232241:i==1?0x322c58:0x15172a);
    waveform(539,489,18,state==U_FETCH||state==U_CHECK?now:0);
    text(845,286,0,LILAC,TR("INSTALLED VERSION    1.53","VERSION INSTALLÉE    1.53"));
    text(841,351,2,WHITE,title);
    char detail[180];strcpy(detail,TR("Ondes also checks for updates at startup.","La vérification se fait aussi au démarrage."));
    if(state==U_READY)snprintf(detail,sizeof detail,TR("Update available    ·    %.1f MiB","Nouvelle version disponible    ·    %.1f Mio"),remote.size/1048576.0);
    if(state==U_ERROR)snprintf(detail,sizeof detail,"%s",updateError);
    if(state==U_FETCH)snprintf(detail,sizeof detail,TR("Downloading    %d %%","Téléchargement    %d %%"),SDL_AtomicGet(&percent));
    if(state==U_SAVED)snprintf(detail,sizeof detail,TR("Verified PKG    ·    %s","PKG vérifié    ·    %s"),remote.path);
    text(845,451,0,GREY,detail);
    if(state==U_FETCH){
        rounded(845,518,827,9,4,LINE);
        rounded(845,518,827*SDL_AtomicGet(&percent)/100,9,4,MINT);
    }
    if(state==U_SAVED){
        text(845,530,0,WHITE,TR("Close Ondes and open Package Installer in GoldHEN.","Ferme Ondes, puis ouvre Package Installer dans GoldHEN."));
        text(845,574,0,WHITE,TR("Select /data/pkg as the source and install the file.","Choisis la source interne /data/pkg et installe le fichier."));
    }else if(state!=U_CHECK){
        rounded(845,596,436,85,24,onRail?LINE:MINT);
        symbol(S_CROSS,894,639,32,onRail?WHITE:INK);
        text(937,619,1,onRail?WHITE:INK,state==U_FETCH?TR("Cancel","Annuler"):state==U_READY?TR("Download","Télécharger"):TR("Check again","Vérifier à nouveau"));
    }
    text(367,844,0,GREY,"Source    github.com/NanineRL/Ondes-PS4");
}
// A moving title only touches its own strip. Keep the six images in place.
static void advance_title(Uint32 now){
    int x=342+row%3*514+79,y=160+row%6/3*405+285;
    for(int k=0;k<41;k++)
        box(x-1,y+k,COVER_W-78,1,mix(0x173b40,0x273148,(15+k)*256/75));
    const char *login=current();
    Channel *ch=lookup(login);
    scrolling=false;
    card_title(x,y,ch?ch->title:login,login,true,now);
}
static void home(Uint32 now){
    int next=onRail?-1:section*100+row;
    if(next!=focusId){focusSince=now;focusId=next;}
    scrolling=false;
    backdrop();sidebar();heading();
    if(section==6){
        char qualityText[20];snprintf(qualityText,sizeof qualityText,"%dp",resolutions[preferredQuality]);
        const char *homeNames[]={TR("French","En français"),TR("Favorites","Favoris"),TR("Following","Suivis"),TR("For you","Pour toi")};
        const char *fields[]={TR("Start screen","Écran au démarrage"),TR("Preferred quality","Qualité préférée"),TR("Language","Langue")};
        const char *values[]={homeNames[preferredHome],qualityText,TR("English","Français (FR)")};
        for(int i=0;i<3;i++){
            int y=230+i*175;bool active=!onRail&&row==i;
            rounded(360,y,1430,135,22,active?MINT:PANEL);
            text(415,y+42,1,active?INK:WHITE,fields[i]);
            text(1250,y+42,1,active?INK:LILAC,values[i]);
        }
        text(380,815,0,GREY,preferredHome>=2?TR("Sign in at startup to open this feed.","Au démarrage, connecte ton compte pour ouvrir ce fil."):TR("Changes are saved automatically.","Les changements sont enregistrés automatiquement."));
    }else if(section==5)account_view(now);
    else if(section==4)update_view(now);
    else if(section==1){keyboard(now);search_matches();}
    else if(!list_size())empty_page(now);
    else for(int i=0;i<6&&row/6*6+i<list_size();i++)
        card(row/6*6+i,342+i%3*514,160+i/3*405,now);
    footer(now);
}
