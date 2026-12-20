#pragma once
#include <libavutil/buffer.h>
// The producer and decoder share immutable segment data. Eviction drops
// the cache reference, even if the decoder is still reading the segment.
#define CAPACITY 96
#define WINDOW_MS 120000
#define MAX_BUFFER (64*1024*1024)
typedef struct {Blob blob; bool reset,mp4; int duration,level; AVBufferRef *owner;} Chunk;
static void release_bytes(void *opaque,uint8_t *data){(void)opaque;free(data);}
static struct {
    Chunk c[CAPACITY];
    int first,end,bytes,ms;
} history;
static SDL_mutex *lock;
static SDL_atomic_t requested, jumpTo;
static int choices[MAX_LEVELS],nchoices;
static void publish_levels(const Levels *v){
    SDL_LockMutex(lock);
    nchoices=0;
    for(int i=0;i<v->n;i++){
        int j=nchoices++;
        while(j && choices[j-1]>v->h[i]){choices[j]=choices[j-1];j--;}
        choices[j]=v->h[i];
    }
    SDL_UnlockMutex(lock);
}
static int push(Chunk ch){
    ch.owner=av_buffer_create(ch.blob.data,ch.blob.size,release_bytes,NULL,AV_BUFFER_FLAG_READONLY);
    if(!ch.owner){free(ch.blob.data);return -1;}
    SDL_LockMutex(lock);
    while(history.end>history.first && (history.end-history.first>=CAPACITY ||
        history.ms+ch.duration>WINDOW_MS || history.bytes+ch.blob.size>MAX_BUFFER)){
        Chunk *old=&history.c[history.first++%CAPACITY];
        history.ms-=old->duration;history.bytes-=old->blob.size;
        av_buffer_unref(&old->owner);
    }
    int id=history.end++;
    history.c[id%CAPACITY]=ch;
    history.ms+=ch.duration;history.bytes+=ch.blob.size;
    SDL_UnlockMutex(lock);
    return id;
}
static bool take(int *cursor,Chunk *out){
    SDL_LockMutex(lock);
    bool expired=*cursor<history.first;
    if(expired)*cursor=history.first;
    bool available=*cursor<history.end;
    if(available){
        Chunk *ch=&history.c[*cursor%CAPACITY];
        *out=*ch;
        if(expired)out->reset=true;
        out->owner=av_buffer_ref(ch->owner);
        if(!out->owner)out->blob.data=NULL;
    }
    SDL_UnlockMutex(lock);
    return available;
}
static int move_by(int id,int seconds){
    SDL_LockMutex(lock);
    if(id<history.first)id=history.first;
    if(id>=history.end)id=history.end-1;
    int ms=seconds*1000;
    if(history.end){
        if(ms<0){while(id>history.first && ms<0)ms+=history.c[--id%CAPACITY].duration;}
        else while(id<history.end-1 && ms>0)ms-=history.c[id++%CAPACITY].duration;
    }
    SDL_UnlockMutex(lock);
    return id;
}
static int behind(int id,int *total){
    int ms=0;
    SDL_LockMutex(lock);
    if(id<history.first)id=history.first;
    for(int i=id;i<history.end-1;i++)ms+=history.c[i%CAPACITY].duration;
    *total=history.ms;
    SDL_UnlockMutex(lock);
    return ms;
}
static void release_history(void){
    while(history.first<history.end)av_buffer_unref(&history.c[history.first++%CAPACITY].owner);
    memset(&history,0,sizeof history);nchoices=0;
    SDL_AtomicSet(&jumpTo,0);SDL_AtomicSet(&requested,0);
}
