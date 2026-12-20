#include <windows.h>
#include <winhttp.h>
static HINTERNET session;
static bool fixture;
static int polls,ad_requests,lowRequests;
static Blob simulate(const char *url,const char *body,int limit){
    Blob b={.status=200};
    const char *s=NULL;
    if(strstr(url,"/previews-ttv/"))return b;
    if(body&&strstr(body,"streams("))s="{\"data\":{\"streams\":{\"edges\":[{\"node\":{\"broadcaster\":{\"login\":\"test\"},\"viewersCount\":42}}]}}}";
    else if(body)s="{\"data\":{\"streamPlaybackAccessToken\":{\"value\":\"dummy\",\"signature\":\"dummy\"}}}";
    else if(strstr(url,"usher."))s="#EXTM3U\n#EXT-X-STREAM-INF:RESOLUTION=852x480\nhttps://test.ttvnw.net/main\n#EXT-X-STREAM-INF:RESOLUTION=640x360\nhttps://test.ttvnw.net/low\n";
    else if(strstr(url,"/low")){
        lowRequests++;
        s="#EXTM3U\n#EXT-X-MEDIA-SEQUENCE:20\n#EXTINF:2,live\nhttps://test.ttvnw.net/small1\n#EXTINF:2,live\nhttps://test.ttvnw.net/small2\n";
    }else if(strstr(url,"/main")){
        polls++;
        if(polls<4)s="#EXTM3U\n#EXT-X-MEDIA-SEQUENCE:1\n#EXTINF:2,live\nhttps://test.ttvnw.net/1\n#EXTINF:2,Amazon\nhttps://test.ttvnw.net/ad\n";
        else s="#EXTM3U\n#EXT-X-MEDIA-SEQUENCE:2\n#EXTINF:2,Amazon\nhttps://test.ttvnw.net/ad\n#EXTINF:2,live\nhttps://test.ttvnw.net/2\n#EXTINF:2,live\nhttps://test.ttvnw.net/3\n#EXTINF:2,live\nhttps://test.ttvnw.net/4\n";
    }else if(strstr(url,"/ad")){ad_requests++;return b;}
    else{
        FILE *f=fopen(strstr(url,"/small")?"build/low.ts":"build/pattern.ts","rb");if(!f)return b;
        char block[32768];int n;
        while((n=fread(block,1,sizeof block,f))>0)append(&b,block,n,limit);
        fclose(f);return b;
    }
    append(&b,s,strlen(s),limit);return b;
}
static bool init_net(void){
    session=WinHttpOpen(L"Mozilla/5.0 (PLAYSTATION 4 14.02) AppleWebKit/605.1.15 Ondes/1.40",WINHTTP_ACCESS_TYPE_NO_PROXY,NULL,NULL,0);
    if(session) WinHttpSetTimeouts(session,4000,6000,6000,8000);
    return !!session;
}
static void end_net(void){if(session)WinHttpCloseHandle(session);}
static Blob transfer(const char *url,const char *body,int limit,bool update,FILE *dest){
    if(fixture&&!update)return simulate(url,body,limit);
    Blob b={0}; WCHAR wide[8192],host[256];
    if(!MultiByteToWideChar(CP_UTF8,0,url,-1,wide,8192))return b;
    URL_COMPONENTS uc={0};uc.dwStructSize=sizeof uc;uc.dwHostNameLength=255;uc.lpszHostName=host;uc.dwUrlPathLength=(DWORD)-1;
    if(!WinHttpCrackUrl(wide,0,0,&uc))return b;
    HINTERNET c=WinHttpConnect(session,host,uc.nPort,0);
    if(!c) return b;
    HINTERNET r=WinHttpOpenRequest(c,body?L"POST":L"GET",uc.lpszUrlPath,NULL,NULL,NULL,WINHTTP_FLAG_SECURE);
    int l=body?(int)strlen(body):0;
    DWORD size=sizeof b.status,n;
    if(r&&WinHttpSendRequest(r,body?L"Client-ID: kimne78kx3ncx6brgo4mv6wki5h1ko\r\nContent-Type: application/json\r\n":NULL,body?-1L:0,(void*)body,l,l,0)&&
        WinHttpReceiveResponse(r,NULL)&&WinHttpQueryHeaders(r,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,NULL,&b.status,&size,NULL)&&b.status==200){
        char buf[32768];
        while(!(update?SDL_AtomicGet(&cancelUpdate):stopped())){
            if(!WinHttpReadData(r,buf,sizeof buf,&n)){free(b.data);b=(Blob){0};break;}
            if(!n) break;
            if(!receive_bytes(&b,buf,n,limit,dest)){free(b.data);b=(Blob){0};break;}
        }
    }
    if(r)WinHttpCloseHandle(r);
    WinHttpCloseHandle(c); return b;
}
