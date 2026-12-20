#pragma once
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/opt.h>
#include <libswscale/swscale.h>
#include <libswresample/swresample.h>
#define FRAMES 22
typedef struct {AVFrame *frame; int64_t pts; int id,level; SDL_atomic_t ready;} Picture;
typedef struct {AVCodecContext *video,*audio; SwrContext *swr; int rate,channels,fmt,write,id,level; int64_t last;} Decoder;
typedef struct {const uint8_t *data;int left,size;} Input;
static int64_t seek_mp4(void *arg,int64_t offset,int whence){
    Input *io=arg;
    whence&=~AVSEEK_FORCE;
    if(whence==AVSEEK_SIZE)return io->size;
    if(offset>io->size || offset< -io->size)return -1;
    int current=io->size-io->left;
    int64_t pos=offset+(whence==SEEK_CUR?current:whence==SEEK_END?io->size:0);
    if(pos<0||pos>io->size)return -1;
    io->data+=pos-current;io->left=io->size-pos;return pos;
}
static Picture pictures[FRAMES];
static SDL_AudioDeviceID sound;
static SDL_atomic_t muted,decoderError,decodedAudio,volume,interrupted;
static int displayed,playingHeight,decodeStart;
#ifdef _WIN32
static int verifiedHeight;
#endif
static bool halt_decode(void){return stopped()||SDL_AtomicGet(&interrupted);}
static SDL_Surface *decode_cover(Blob b,bool avatar){
    SDL_Surface *surface=NULL;
    if(b.size<8)return NULL;
    bool png=avatar&&!memcmp(b.data,"\211PNG\r\n\032\n",8);
    if(!png&&(b.data[0]!=255||b.data[1]!=216))return NULL;
    int w=avatar?AVATAR:COVER_W,h=avatar?AVATAR:COVER_H;
    const AVCodec *img=avcodec_find_decoder(png?AV_CODEC_ID_PNG:AV_CODEC_ID_MJPEG);
    if(!img)return NULL;
    AVCodecContext *ctx=avcodec_alloc_context3(img);
    AVPacket *pkt=av_packet_alloc();
    AVFrame *f=av_frame_alloc();
    if(!ctx||!pkt||!f)goto out;
    ctx->max_pixels=1280*720;ctx->thread_count=1;
    if(avcodec_open2(ctx,img,NULL)<0||av_new_packet(pkt,b.size)<0)goto out;
    memcpy(pkt->data,b.data,b.size);
    if(avcodec_send_packet(ctx,pkt)<0 || avcodec_receive_frame(ctx,f)<0)goto out;
    struct SwsContext *sc=sws_getContext(f->width,f->height,f->format,w,h,AV_PIX_FMT_BGRA,SWS_BILINEAR,NULL,NULL,NULL);
    if(sc){
        surface=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_ARGB8888);
        if(surface){
            uint8_t *dst[4]={surface->pixels};int pitch[4]={surface->pitch};
            sws_scale(sc,(const uint8_t *const *)f->data,f->linesize,0,f->height,dst,pitch);
            int r=avatar?w/2:17;
            for(int y=0;y<h;y++){
                Uint32 *p=(Uint32*)((Uint8*)surface->pixels+y*surface->pitch);
                int dy=r-(y<h/2?y:h-1-y);
                for(int x=0;x<w;x++){
                    int dx=r-(x<w/2?x:w-1-x);
                    int alpha=255;
                    if(dx>0&&dy>0){
                        int d=(2*dx-1)*(2*dx-1)+(2*dy-1)*(2*dy-1)-4*r*r;
                        int a=128-64*d/r;
                        alpha=a<0?0:a>255?255:a;
                    }
                    if(png)alpha=alpha*(int)(p[x]>>24)/255;
                    p[x]=(p[x]&0xffffff)|((Uint32)alpha<<24);
                }
            }
            SDL_SetSurfaceBlendMode(surface,SDL_BLENDMODE_BLEND);
        }
        sws_freeContext(sc);
    }
out:
    avcodec_free_context(&ctx);av_frame_free(&f);av_packet_free(&pkt);
    return surface;
}
static int read_ts(void *arg,uint8_t *buf,int n){
    Input *io=arg;
    if(!io->left)return AVERROR_EOF;
    if(n>io->left)n=io->left;
    memcpy(buf,io->data,n);io->left-=n;io->data+=n;return n;
}
static AVCodecContext *codec(enum AVCodecID id,const AVCodecParameters *par){
    const AVCodec *c=avcodec_find_decoder(id);
    if(!c) return NULL;
    AVCodecContext *ctx=avcodec_alloc_context3(c);
    if(!ctx)return NULL;
    if(par && avcodec_parameters_to_context(ctx,par)<0){avcodec_free_context(&ctx);return NULL;}
    ctx->thread_count=id==AV_CODEC_ID_H264?3:1;
    ctx->max_pixels=2048*1152;
    ctx->pkt_timebase=(AVRational){1,90000};
    if(avcodec_open2(ctx,c,NULL)<0) avcodec_free_context(&ctx);
    return ctx;
}
static void pcm(Decoder *d,AVFrame *f){
    if(!sound || f->sample_rate<=0 || f->channels<1||f->channels>8)return;
    if(!d->swr||d->rate!=f->sample_rate||d->channels!=f->channels||d->fmt!=f->format){
        swr_free(&d->swr);d->rate=f->sample_rate;d->channels=f->channels;d->fmt=f->format;
        d->swr=swr_alloc_set_opts(NULL,AV_CH_LAYOUT_STEREO,AV_SAMPLE_FMT_S16,48000,
            f->channel_layout?f->channel_layout:av_get_default_channel_layout(f->channels),f->format,f->sample_rate,0,NULL);
        if(!d->swr||swr_init(d->swr)<0){swr_free(&d->swr);return;}
    }
    int16_t out[16384];uint8_t *ptr=(uint8_t*)out;
    int n=swr_convert(d->swr,&ptr,sizeof out/4,(const uint8_t**)f->extended_data,f->nb_samples);
    if(n<=0)return;
    while(!halt_decode()&&SDL_GetQueuedAudioSize(sound)>192000)SDL_Delay(5);
    int gain=SDL_AtomicGet(&muted)?0:SDL_AtomicGet(&volume);
    if(gain<100)for(int i=0;i<2*n;i++)out[i]=(int16_t)(out[i]*gain/100);
    if(!halt_decode()&&SDL_QueueAudio(sound,out,n*4)==0) SDL_AtomicAdd(&decodedAudio,n);
}
static void picture(Decoder *d,AVFrame *f){
    Picture *p=&pictures[d->write];
    while(SDL_AtomicGet(&p->ready)&&!halt_decode()) SDL_Delay(2);
    if(halt_decode())return;
    if(!p->frame)p->frame=av_frame_alloc();
    if(!p->frame)return;
    int64_t pts=f->best_effort_timestamp;
    p->pts=pts==AV_NOPTS_VALUE?d->last+33:pts/90; d->last=p->pts;
    p->id=d->id;p->level=d->level;
    av_frame_move_ref(p->frame,f);
    SDL_AtomicSet(&p->ready,1);d->write=(d->write+1)%FRAMES;
}
static bool decode_segment(Decoder *d,Blob b,bool mp4){
    Input input={b.data,b.size,b.size};
    AVFormatContext *fmt=avformat_alloc_context();
    uint8_t *buf=av_malloc(32768);
    AVIOContext *io=buf?avio_alloc_context(buf,32768,0,&input,read_ts,NULL,mp4?seek_mp4:NULL):NULL;
    AVPacket *pkt=av_packet_alloc(); AVFrame *f=av_frame_alloc();
    bool video=false;
    if(!fmt||!io||!pkt||!f)goto done;
    fmt->pb=io;fmt->flags|=AVFMT_FLAG_CUSTOM_IO;
    if(avformat_open_input(&fmt,NULL,av_find_input_format(mp4?"mov":"mpegts"),NULL)<0)goto done;
    while(!halt_decode() && av_read_frame(fmt,pkt)>=0){
        AVStream *s=fmt->streams[pkt->stream_index];
        enum AVCodecID id=s->codecpar->codec_id;
        AVCodecContext **dest=id==AV_CODEC_ID_H264?&d->video:id==AV_CODEC_ID_AAC?&d->audio:NULL;
        if(dest && !*dest) *dest=codec(id,mp4?s->codecpar:NULL);
        AVCodecContext *ctx=dest?*dest:NULL;
        if(ctx){
            av_packet_rescale_ts(pkt,s->time_base,ctx->pkt_timebase);
            if(avcodec_send_packet(ctx,pkt)>=0){
                while(!halt_decode()&&avcodec_receive_frame(ctx,f)==0){
                    if(ctx==d->video){picture(d,f);video=true;}else pcm(d,f);
                    av_frame_unref(f);
                }
            }
        }
        av_packet_unref(pkt);
    }
done:
    av_frame_free(&f);av_packet_free(&pkt);avformat_close_input(&fmt);
    if(io){av_freep(&io->buffer);avio_context_free(&io);}else av_free(buf);
    return video;
}
static int decoder(void *arg){
    (void)arg;
    Decoder d={0};
    int cursor=decodeStart,errors=0;
    while(!halt_decode()&&!SDL_AtomicGet(&decoderError)){
        Chunk ch;
        if(!take(&cursor,&ch)){
            if(SDL_AtomicGet(&networkDone))break;
            SDL_Delay(8);continue;
        }
        if(!ch.blob.data){SDL_AtomicSet(&decoderError,1);break;}
        if(ch.reset){avcodec_free_context(&d.video);avcodec_free_context(&d.audio);swr_free(&d.swr);}
        d.id=cursor++;d.level=ch.level;
        if(decode_segment(&d,ch.blob,ch.mp4))errors=0;
        else if(++errors>=3)SDL_AtomicSet(&decoderError,1);
        av_buffer_unref(&ch.owner);
    }
    swr_free(&d.swr);avcodec_free_context(&d.video);avcodec_free_context(&d.audio);
    return 0;
}
static int head;
static int64_t origin;
static Uint32 lastVideo;
static struct SwsContext *scale;
// Keep a reference to the last YUV frame for pause and overlay changes.
static AVFrame *latest;
static bool paint_video(SDL_Surface *screen,AVFrame *f){
    int w=screen->w,h=screen->h;
    if((int64_t)f->width*h>(int64_t)f->height*w)h=w*f->height/f->width;
    else w=h*f->width/f->height;
    w&=~1;h&=~1;
    enum AVPixelFormat pixel=screen->format->Rmask==0xff?AV_PIX_FMT_RGBA:AV_PIX_FMT_BGRA;
    scale=sws_getCachedContext(scale,f->width,f->height,f->format,w,h,pixel,SWS_FAST_BILINEAR,NULL,NULL,NULL);
    if(scale&&screen->format->BytesPerPixel==4){
        if(w!=screen->w||h!=screen->h) SDL_FillRect(screen,NULL,0);
        SDL_LockSurface(screen);
        uint8_t *dst[4]={(uint8_t*)screen->pixels+((screen->h-h)/2)*screen->pitch+((screen->w-w)/2)*4};
        int pitch[4]={screen->pitch};
        sws_scale(scale,(const uint8_t*const*)f->data,f->linesize,0,f->height,dst,pitch);
        SDL_UnlockSurface(screen);
        return true;
    }
    return false;
}
static bool render_frame(SDL_Surface *screen,Uint32 now){
    bool shown=false;
    for(int i=0;i<FRAMES;i++){
        Picture *p=&pictures[head];
        if(!SDL_AtomicGet(&p->ready))break;
        int64_t delay=origin+p->pts-now;
        if(!lastVideo||delay>400||delay< -500||now-lastVideo>550){origin=now-p->pts;delay=0;}
        if(delay>2)break;
        AVFrame *f=p->frame;
        if(delay>=-42||!SDL_AtomicGet(&pictures[(head+1)%FRAMES].ready)){
            if(!latest)latest=av_frame_alloc();
            if(latest&&paint_video(screen,f)){
                av_frame_unref(latest);
                av_frame_move_ref(latest,f);
                shown=true;lastVideo=now;
                displayed=p->id;playingHeight=p->level;
#ifdef _WIN32
                verifiedHeight=latest->height;
#endif
            }else SDL_AtomicSet(&decoderError,1);
        }
        av_frame_unref(p->frame);SDL_AtomicSet(&p->ready,0);head=(head+1)%FRAMES;
        if(shown)break;
    }
    return shown;
}
static void clear_frames(void){
    if(sound) SDL_ClearQueuedAudio(sound);
    for(int i=0;i<FRAMES;i++){av_frame_free(&pictures[i].frame);pictures[i]=(Picture){0};}
    av_frame_free(&latest);
    sws_freeContext(scale);scale=NULL;head=0;lastVideo=0;origin=0;
    SDL_AtomicSet(&decoderError,0);
}
static void clear_player(void){
    clear_frames();release_history();
    displayed=playingHeight=decodeStart=0;
    SDL_AtomicSet(&quality,0);SDL_AtomicSet(&adBreak,0);SDL_AtomicSet(&decoderError,0);
    SDL_AtomicSet(&decodedAudio,0);SDL_AtomicSet(&muted,0);
}
