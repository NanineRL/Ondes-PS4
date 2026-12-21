static int authPolls;
static bool denyTest,offlineTest;
static Blob mock_account(const char *url,const char *body,const char *bearer){
    Blob b={.status=200};
    const char *json="{}";
    if(body&&strstr(url,"/device")&&strstr(body,"user%3Aread%3Afollows"))
        json="{\"expires_in\":1800,\"interval\":1,\"user_code\":\"EXEMPLE\",\"device_code\":\"abc\"}";
    if(body&&strstr(url,"/token")&&strstr(body,"device_code=abc"))
        json=denyTest?"{\"message\":\"access_denied\"}":authPolls++?"{\"access_token\":\"mock\",\"refresh_token\":\"mockrefresh\"}":"{\"message\":\"authorization_pending\"}";
    if(body&&strstr(body,"grant_type=refresh_token")&&strstr(body,"refresh_token=mockrefresh"))json="{\"access_token\":\"mock\",\"refresh_token\":\"mockrefresh\"}";
    if(bearer&&strstr(url,"/search/channels"))json="{\"data\":[{\"broadcaster_login\":\"alpha\",\"is_live\":true}]}";
    if(bearer&&!strcmp(bearer,"mock")){
        if(strstr(url,"/validate"))json="{\"client_id\":\"uz8ftojd6j1ytnl17c76pr6y5ot8om\",\"user_id\":\"42\",\"login\":\"tester\",\"scopes\":[\"user:read:follows\"]}";
        if(strstr(url,"/streams/followed?first=100&user_id=42"))json="{\"data\":[{\"user_login\":\"alpha\",\"user_name\":\"Alpha\",\"game_id\":\"7\",\"game_name\":\"Art\",\"title\":\"Atelier\",\"viewer_count\":12}]}";
        if(offlineTest&&strstr(url,"/streams/followed?"))json="{\"data\":[]}";
        if(strstr(url,"/channels/followed?"))json="{\"data\":[{\"broadcaster_id\":\"123\"}]}";
        if(strstr(url,"/channels?broadcaster_id=123"))json="{\"data\":[{\"game_id\":\"7\"}]}";
        if(strstr(url,"/streams?first=100&game_id=7"))json="{\"data\":[{\"user_login\":\"alpha\",\"user_name\":\"Alpha\",\"game_id\":\"7\",\"game_name\":\"Art\",\"title\":\"Atelier\",\"viewer_count\":12},{\"user_login\":\"beta\",\"user_name\":\"Beta\",\"game_id\":\"7\",\"game_name\":\"Art\",\"title\":\"Atelier\",\"viewer_count\":12}]}";
    }
    append(&b,json,(int)strlen(json),512*1024);return b;
}
