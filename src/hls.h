#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#define MAX_URL 8192
#define MAX_SEG 96
typedef struct {char *url; int64_t seq; double time, duration; bool ad, reset; char *map;} Segment;
typedef struct {Segment parts[MAX_SEG]; int count; bool end,unsupported;} Playlist;

static bool valid_name(const char *s){
    size_t n=strlen(s);
    return n && n<=25 && strspn(s,"abcdefghijklmnopqrstuvwxyz0123456789_")==n;
}
static bool cdn(const char *url){
    if(strncmp(url,"https://",8) || strlen(url)>=MAX_URL) return false;
    const char *host=url+8;
    size_t n=strspn(host,"abcdefghijklmnopqrstuvwxyz0123456789.-");
    return host[n]=='/' && ((n>10&&!strncmp(host+n-10,".ttvnw.net",10))||
        (n>15&&!strncmp(host+n-15,".cloudfront.net",15))||
        (n>10&&!strncmp(host+n-10,".twitch.tv",10)));
}
#define MAX_LEVELS 12
typedef struct {int n,h[MAX_LEVELS];char urls[MAX_LEVELS][MAX_URL];} Levels;
static int variants(char *list,int cap,char *out,Levels *levels){
    if(levels)levels->n=0;
    char *ctx=NULL;
    int h=0, best=0;
    for(char *l=strtok_r(list,"\r\n",&ctx);l;l=strtok_r(NULL,"\r\n",&ctx)){
        if(!strncmp(l,"#EXT-X-STREAM-INF:",18)){
            int w=0; h=0; char *res=strstr(l,"RESOLUTION=");
            if(res && (!strstr(l,"CODECS=")||strstr(l,"avc1")) && !strstr(l,"portrait"))
                sscanf(res,"RESOLUTION=%dx%d",&w,&h);
        } else if(*l!='#'){
            if(h>0 && h<=1080 && cdn(l)){
                if(levels && levels->n<MAX_LEVELS){
                    int i=0;while(i<levels->n && levels->h[i]!=h)i++;
                    if(i==levels->n){levels->h[i]=h;strcpy(levels->urls[i],l);levels->n++;}
                }
            }
            if(h>0 && h<=1080 && cdn(l) && (!best || (h<=cap && h>best) || (best>cap && h<best))){
                strcpy(out,l); best=h;
            }
            h=0;
        }
    }
    return best;
}
#ifdef ONDES_TEST
static int choose(char *s,int cap,char *out){return variants(s,cap,out,NULL);}
#endif
// UTC seconds on a continuous Gregorian calendar. Only differences are used.
static double stamp(const char *s){
    int y,m,d,h,min; double sec;
    if(!s || sscanf(s,"%d-%d-%dT%d:%d:%lf",&y,&m,&d,&h,&min,&sec)!=6) return 0;
    if(y<1970||y>2200||m<1||m>12||d<1||d>31||h<0||h>23||min<0||min>59||!(sec>=0&&sec<=61)) return 0;
    if(m<=2){y--;m+=12;}
    return ((365*y+y/4-y/100+y/400+(153*(m-3)+2)/5+d)*86400.0+h*3600+min*60)+sec;
}
static const char *attr(const char *line,const char *key){
    const char *p=strstr(line,key);
    return p?p+strlen(key):NULL;
}
static Playlist parse_media(char *list){
    Playlist p={0};
    struct {double start,end;} ads[32];
    int na=0; bool cue=false,reset=false,amazon=false;char *map=NULL;
    int64_t seq=0; double t=0,dur=0;
    char *ctx=NULL;
    for(char *l=strtok_r(list,"\r\n",&ctx);l;l=strtok_r(NULL,"\r\n",&ctx)){
        if(!strncmp(l,"#EXT-X-MEDIA-SEQUENCE:",22)) seq=strtoll(l+22,NULL,10);
        else if(!strncmp(l,"#EXT-X-PROGRAM-DATE-TIME:",25)) t=stamp(l+25);
        else if(!strncmp(l,"#EXT-X-DATERANGE:",17) &&
             (strstr(l,"CLASS=\"twitch-stitched-ad\"")||strstr(l,"ID=\"stitched-ad-"))){
            double a=stamp(attr(l,"START-DATE=\"")), b=stamp(attr(l,"END-DATE=\""));
            const char *v=attr(l,",DURATION=");
            if(!v) v=attr(l,"PLANNED-DURATION=");
            if(b<=a && v) b=a+strtod(v,NULL);
            if(a && b>a && na<32){ads[na].start=a; ads[na++].end=b;}
            else cue=true;
        }else if(!strncmp(l,"#EXT-X-CUE-OUT",14)) cue=true;
        else if(!strncmp(l,"#EXT-X-CUE-IN",13)) cue=false;
        else if(!strcmp(l,"#EXT-X-DISCONTINUITY")) reset=true;
        else if(!strncmp(l,"#EXT-X-MAP:",11)){
            map=strstr(l,"URI=\"");
            if(map)map+=5;
            char *end=map?strchr(map,'"'):NULL;
            if(!end||strstr(l,"BYTERANGE=")){p.unsupported=true;break;}
            *end=0;
            if(!cdn(map)){p.unsupported=true;break;}
        }else if(!strncmp(l,"#EXT-X-KEY:",11)&&!strstr(l,"METHOD=NONE")) p.unsupported=true;
        else if(!strcmp(l,"#EXT-X-ENDLIST")) p.end=true;
        else if(!strncmp(l,"#EXTINF:",8)){
            dur=strtod(l+8,NULL);amazon=strstr(l,"Amazon")!=NULL;
        }else if(*l!='#' && dur>0 && p.count<MAX_SEG){
            if(!cdn(l) || dur>60 || seq<0 || seq>=INT64_MAX-1){p.unsupported=true;break;}
            p.parts[p.count++]=(Segment){l,seq++,t,dur,cue||amazon,reset,map};
            if(t) t+=dur;
            dur=0; reset=false; amazon=false;
        }
    }
    for(int i=0;i<p.count;i++){
        Segment *s=&p.parts[i];
        for(int j=0;j<na;j++)
            if(!s->time || (s->time<ads[j].end-0.001 && s->time+s->duration>ads[j].start+0.001)) s->ad=true;
    }
    return p;
}
