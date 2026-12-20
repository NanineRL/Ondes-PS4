/* Time the 720p YUV to 1080p display path alone. No I/O or audio. */
#define main ondes_main
#include "../src/main.c"
#undef main
int main(void){
    if(SDL_Init(SDL_INIT_TIMER))return 1;
    screen=SDL_CreateRGBSurfaceWithFormat(0,1920,1080,32,SDL_PIXELFORMAT_BGR888);
    SDL_Surface *output=screen;
#ifdef BASELINE
    output=SDL_CreateRGBSurfaceWithFormat(0,1920,1080,32,screen->format->format);
    SDL_SetSurfaceBlendMode(output,SDL_BLENDMODE_NONE);
#endif
    AVFrame *src=av_frame_alloc();
    if(!src||!screen||!output)return 2;
    src->width=1280;src->height=720;src->format=AV_PIX_FMT_YUV420P;
    if(av_frame_get_buffer(src,32)<0)return 3;
    for(int k=0;k<3;k++)for(int y=0;y<(k?360:720);y++)
        memset(src->data[k]+src->linesize[k]*y,(y+k*31)%220+16,k?640:1280);
    int index=0;
    for(int run=0;run<6;run++){
        Uint64 start=SDL_GetPerformanceCounter();
        for(int i=0;i<100;i++){
            Picture *p=&pictures[head];
            if(!p->frame)p->frame=av_frame_alloc();
            if(av_frame_ref(p->frame,src)<0)return 4;
            p->pts=++index*33;
            SDL_AtomicSet(&p->ready,1);
            if(!render_frame(output,p->pts))return 5;
            if(output!=screen)SDL_BlitSurface(output,NULL,screen,NULL);
        }
        double elapsed=(SDL_GetPerformanceCounter()-start)*10.0/SDL_GetPerformanceFrequency();
        if(run)printf("%.3f ms/frame\n",elapsed);
    }
    unsigned checksum=0;
    for(int y=0;y<screen->h;y++)for(int x=0;x<screen->w;x++)
        checksum=checksum*31u+*pixel(screen,x,y);
    printf("Pixels %08x\n",checksum);
    av_frame_free(&src);clear_frames();
    if(output!=screen)SDL_FreeSurface(output);
    SDL_FreeSurface(screen);SDL_Quit();return 0;
}
