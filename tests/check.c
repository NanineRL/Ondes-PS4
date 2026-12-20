#include <assert.h>
#define ONDES_TEST
#include "../src/hls.h"
#define URL "https://x.ttvnw.net/v.ts\n"
int main(void){
    assert(valid_name("abc_42") && !valid_name("a\"") && !valid_name(""));
    assert(cdn(URL)&& !cdn("http://x.ttvnw.net/a")&&!cdn("https://x.ttvnw.net.bad/a"));
    char master[]="#EXTM3U\n#EXT-X-STREAM-INF:RESOLUTION=1280x720,CODECS=\"avc1\"\n" URL
        "#EXT-X-STREAM-INF:RESOLUTION=854x480,CODECS=\"avc1\"\n" URL
        "#EXT-X-STREAM-INF:RESOLUTION=960x540,CODECS=\"av01\"\n" URL;
    char out[MAX_URL];assert(choose(master,540,out)==480);
    char tags[]="#EXTM3U\r\n#EXT-X-MEDIA-SEQUENCE:420\r\n"
       "#EXT-X-DATERANGE:ID=\"stitched-ad-1\",START-DATE=\"2026-03-01T00:00:00.500Z\",DURATION=4.0\n"
       "#EXT-X-PROGRAM-DATE-TIME:2026-02-28T23:59:58.500Z\n#EXTINF:2,live\n" URL
       "#EXTINF:2,live\n" URL "#EXTINF:2,live\n" URL "#EXTINF:2,live\n" URL
       "#EXTINF:2,Amazon\n" URL "#EXT-X-CUE-OUT:2\n#EXTINF:2,\n" URL
       "#EXT-X-CUE-IN\n#EXT-X-DISCONTINUITY\n#EXTINF:2,live\n" URL "#EXT-X-ENDLIST\n";
    Playlist p=parse_media(tags);
    assert(!p.unsupported && p.end && p.count==7 && p.parts[6].reset);
    for(int i=0;i<7;i++){
        assert(p.parts[i].seq==420+i);
        assert(p.parts[i].ad==(i==1||i==2||i==4||i==5));
    }
    char bad[]="#EXT-X-KEY:METHOD=AES-128\n#EXTINF:2,\n" URL;
    assert(parse_media(bad).unsupported);
    char fragmented[]="#EXT-X-MAP:URI=\"https://edge.ttvnw.net/init.mp4\"\n#EXTINF:2,live\n" URL;
    p=parse_media(fragmented);
    assert(!p.unsupported&&p.count==1&&!strcmp(p.parts[0].map,"https://edge.ttvnw.net/init.mp4"));
    puts("OK - HLS, UTC, ads, resume, channel validation, quality, restricted formats");
}
