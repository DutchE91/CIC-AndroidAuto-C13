/* V13: owned bounded AVC queue. Native writer pulls on its own thread. */
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#ifndef CICAA_HOST_TEST
int access(const char *,int); /* unistd.h clashes with static lock */
#define F_OK 0
#endif
#include "aa_video.h"
#define AV_SLOTS 8
#define AV_LIMIT 262144
#define AV_PARAM 4096
static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t ready=PTHREAD_COND_INITIALIZER;
static av_packet queue[AV_SLOTS];
static unsigned head,count,width,height;
static int opened,error,need_idr,native_live;
/* V16: native DSP decode is opt-in. With it off, validated packets are
 * ACKed and dropped so the AA session stays up without touching the DSP. */
static int drop_mode;
static unsigned char sps[AV_PARAM],pps[AV_PARAM];
static size_t nsps,npps;
static aa_log_fn logger;
void av_packet_free(av_packet *p) { free(p->data); memset(p,0,sizeof *p); }
/* full2r: video ACK backpressure. One slot per accepted AA video message, in order.
 * state 1 = queued for the reader, 2 = written to /cicaa_live at ringpos (ACK once the
 * reader passed it), 3 = done (dropped, refused, config only: ACK at once). aa_core takes
 * the head slot only when it may be ACKed; the phone keeps at most max_unacked in flight. */
#define ACK_SLOTS 64
#define ACK_FORCE_MS 500
typedef struct { unsigned seq, state, ringpos; unsigned long t_ms; } ack_slot;
static pthread_mutex_t ack_lock=PTHREAD_MUTEX_INITIALIZER;
static ack_slot ack_tab[ACK_SLOTS];
static unsigned ack_head,ack_count,ack_seq,ack_overflow;
static unsigned ack_stats[9];   /* see av_ack_get_stats */
static unsigned ack_now_ms(void) {
 struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t);
 return (unsigned)t.tv_sec*1000u+(unsigned)(t.tv_nsec/1000000);
}
void av_ack_reset(void) {
 pthread_mutex_lock(&ack_lock);
 memset(ack_tab,0,sizeof ack_tab);ack_head=ack_count=0;ack_seq=0;ack_overflow=0;
 memset(ack_stats,0,sizeof ack_stats);
 pthread_mutex_unlock(&ack_lock);
}
static unsigned ack_add(unsigned state) {
 unsigned seq;
 pthread_mutex_lock(&ack_lock);
 if(!++ack_seq)ack_seq=1;
 seq=ack_seq;
 if(ack_count<ACK_SLOTS) {
  ack_slot *e=&ack_tab[(ack_head+ack_count)&(ACK_SLOTS-1)];
  ack_count++;
  e->seq=seq;e->state=state;e->ringpos=0;e->t_ms=ack_now_ms();
  if(ack_count>ack_stats[6])ack_stats[6]=ack_count;
 } else {ack_overflow++;seq=0;}   /* table full: ACKed at once by av_ack_take */
 pthread_mutex_unlock(&ack_lock);return seq;
}
void av_ack_done(unsigned seq,int ok,unsigned ringpos) {
 unsigned i;
 if(!seq)return;
 pthread_mutex_lock(&ack_lock);
 for(i=0;i<ack_count;i++) {
  ack_slot *e=&ack_tab[(ack_head+i)&(ACK_SLOTS-1)];
  if(e->seq==seq && e->state==1) {e->state=ok?2:3;e->ringpos=ringpos;break;}
 }
 pthread_mutex_unlock(&ack_lock);
}
static void ack_flush(void) {   /* stream stopped: nothing left will be read */
 unsigned i;
 pthread_mutex_lock(&ack_lock);
 for(i=0;i<ack_count;i++) {ack_slot *e=&ack_tab[(ack_head+i)&(ACK_SLOTS-1)];if(e->state==1)e->state=3;}
 pthread_mutex_unlock(&ack_lock);
}
/* 1 = send one AA video ACK now. flush: ACK the head even if not read yet. */
int av_ack_take(int flush,unsigned *forced_ms) {
 int rc=0;
 *forced_ms=0;
 pthread_mutex_lock(&ack_lock);
 if(ack_overflow) {ack_overflow--;rc=1;ack_stats[0]++;}
 else if(ack_count) {
  unsigned h=ack_head,age=ack_now_ms()-ack_tab[h].t_ms;
  if(ack_tab[h].state==3 || (ack_tab[h].state==2 && av_ring_consumed(ack_tab[h].ringpos)))rc=1;
  else if(flush) {rc=1;ack_stats[2]++;}
  else if(age>ACK_FORCE_MS) {rc=1;ack_stats[1]++;*forced_ms=age;}
  else goto out;
  ack_stats[0]++;ack_stats[7]+=age;if(age>ack_stats[8])ack_stats[8]=age;
  memset(&ack_tab[h],0,sizeof ack_tab[h]);ack_head=(ack_head+1)&(ACK_SLOTS-1);ack_count--;
 }
out:
 pthread_mutex_unlock(&ack_lock);return rc;
}
/* out: acked, forced, flushed, AUs in the ring not yet read, ring backlog KB, pending,
 * max pending, ACK delay sum and max (both since the last call) */
void av_ack_get_stats(unsigned long out[9]) {
 unsigned i,bytes=0;
 pthread_mutex_lock(&ack_lock);
 memcpy(out,ack_stats,sizeof ack_stats);
 out[3]=0;out[5]=ack_count;
 for(i=0;i<ack_count;i++)if(ack_tab[(ack_head+i)&(ACK_SLOTS-1)].state==2)out[3]++;
 ack_stats[7]=0;ack_stats[8]=0;ack_stats[6]=ack_count;
 pthread_mutex_unlock(&ack_lock);
 if(av_ring_unread(&bytes))out[4]=bytes>>10;
}
void av_fail(const char *why) {
 pthread_mutex_lock(&lock); error=1; pthread_cond_broadcast(&ready); pthread_mutex_unlock(&lock);
 if(logger) logger("V13 ADAPTER_ERROR %s",why);
}
static size_t startcode(const unsigned char *p,size_t n,size_t i,size_t *prefix) {
 for(;i+2<n;i++) if(p[i]==0 && p[i+1]==0) {
  if(p[i+2]==1) {*prefix=3;return i;}
  if(i+3<n && p[i+2]==0 && p[i+3]==1) {*prefix=4;return i;}
 }
 *prefix=0;return n;
}
int av_open(aa_log_fn log,unsigned w,unsigned h) {
 pthread_mutex_lock(&lock);
 if(opened || native_live || !w || !h || w>4096 || h>2160) {pthread_mutex_unlock(&lock);return -1;}
 logger=log; width=w; height=h; head=count=0; nsps=npps=0; error=0; need_idr=1; opened=1;
 pthread_mutex_unlock(&lock);
#ifndef CICAA_HOST_TEST
  if(av_native_start(log,width,height)) {av_fail("native start unavailable");av_close();return -1;}
  native_live=1;
#endif
 if(log)log("V13 adapter OPEN %ux%u: Annex-B -> avcC / length4, max queue=%u",w,h,AV_SLOTS);
 return 0;
}
int av_push(int id,const unsigned char *in,size_t n) {
 unsigned char tsps[AV_PARAM],tpps[AV_PARAM]; size_t sn,pn,off,prefix,pos,next,np,len,total=0;
 uint64_t pts=0; int changed=0,saw_params=0,vcl=0,idr=0,rc=-1; av_packet config={0},frame={0};
 if(!in || (id!=0 && id!=1) || n>AV_LIMIT) return -1;
 off=id==0?8:0;if(n<=off)return -1;
 if(id==0) {size_t j;for(j=0;j<8;j++)pts=(pts<<8)|in[j];}
 in+=off;n-=off;
 pthread_mutex_lock(&lock);
 if(!opened || error)goto done;
 sn=nsps;pn=npps;memcpy(tsps,sps,sn);memcpy(tpps,pps,pn);
 pos=startcode(in,n,0,&prefix);if(pos==n)goto done;
 {size_t j;for(j=0;j<pos;j++)if(in[j])goto done;}
 /* Validate whole message and stage parameter changes before touching queue. */
 while(pos<n) {
  size_t begin=pos+prefix;unsigned type;
  next=startcode(in,n,begin,&np);len=next-begin;
  while(len && in[begin+len-1]==0)len--;
  if(!len || (in[begin]&0x80))goto done;
  type=in[begin]&31;if(!type || type>23)goto done;
  if(type==7 || type==8) {
   saw_params=1;
   if(len>AV_PARAM || len<(type==7?4u:2u))goto done;
   if(type==7) {if(sn!=len || memcmp(tsps,in+begin,len))changed=1;memcpy(tsps,in+begin,len);sn=len;}
   else {if(pn!=len || memcmp(tpps,in+begin,len))changed=1;memcpy(tpps,in+begin,len);pn=len;}
  } else {
   if(len>AV_LIMIT-4 || total>AV_LIMIT-4-len)goto done;
   total+=4+len;
   if(type>=1 && type<=5)vcl=1;
   if(type==5)idr=1;
  }
  pos=next;prefix=np;
 }
 if(!vcl && (total || !saw_params))goto done; /* never ACK and discard a standalone SEI/AUD */
 if(vcl && (!sn || !pn || ((need_idr || changed) && !idr)))goto done;
 if(id==1 && vcl)goto done; /* untimestamped media cannot acquire an invented PTS */
 if(changed && sn && pn) {
  config.size=11+sn+pn;config.data=malloc(config.size);if(!config.data)goto done;config.kind=AV_CONFIG;
  config.data[0]=1;memcpy(config.data+1,tsps+1,3);config.data[4]=0xff;config.data[5]=0xe1;
  config.data[6]=(unsigned char)(sn>>8);config.data[7]=(unsigned char)sn;memcpy(config.data+8,tsps,sn);
  config.data[8+sn]=1;config.data[9+sn]=(unsigned char)(pn>>8);config.data[10+sn]=(unsigned char)pn;
  memcpy(config.data+11+sn,tpps,pn);
 }
 if(vcl) {
  size_t used=0;frame.size=total;frame.data=malloc(total);if(!frame.data)goto done;frame.kind=AV_FRAME;frame.pts=pts;
  pos=startcode(in,n,0,&prefix);
  while(pos<n) {
   size_t begin=pos+prefix;unsigned type=in[begin]&31;
   next=startcode(in,n,begin,&np);len=next-begin;while(len && in[begin+len-1]==0)len--;
   if(type!=7 && type!=8) {
    frame.data[used++]=(unsigned char)(len>>24);frame.data[used++]=(unsigned char)(len>>16);
    frame.data[used++]=(unsigned char)(len>>8);frame.data[used++]=(unsigned char)len;
    memcpy(frame.data+used,in+begin,len);used+=len;
   }
   pos=next;prefix=np;
  }
 }
 if(drop_mode) {
  memcpy(sps,tsps,sn);nsps=sn;memcpy(pps,tpps,pn);npps=pn;
  if(frame.data)need_idr=0;
  ack_add(3);
  rc=0;goto done; /* frees config/frame */
 }
 if(count+(config.data?1:0)+(frame.data?1:0)>AV_SLOTS)goto done;
 memcpy(sps,tsps,sn);nsps=sn;memcpy(pps,tpps,pn);npps=pn;
 if(changed)need_idr=1;
 if(config.data) {queue[(head+count++)%AV_SLOTS]=config;config.data=0;}
 if(frame.data) {frame.ack=ack_add(1);queue[(head+count++)%AV_SLOTS]=frame;frame.data=0;need_idr=0;}
 else ack_add(3);   /* parameter sets only: nothing for the reader to take */
 pthread_cond_broadcast(&ready);rc=0;
done:
 av_packet_free(&config);av_packet_free(&frame);
 pthread_mutex_unlock(&lock);return rc;
}
int av_take(av_packet *p,int wait) {
 memset(p,0,sizeof *p);pthread_mutex_lock(&lock);
 while(wait && opened && !error && !count)pthread_cond_wait(&ready,&lock);
 if(!opened || error || !count) {pthread_mutex_unlock(&lock);return 0;}
 *p=queue[head];memset(&queue[head],0,sizeof queue[head]);head=(head+1)%AV_SLOTS;count--;
 pthread_mutex_unlock(&lock);return 1;
}
int av_failed(void) {
 int failed;pthread_mutex_lock(&lock);failed=opened && error;pthread_mutex_unlock(&lock);return failed;
}
void av_close(void) {
 pthread_mutex_lock(&lock);opened=0;pthread_cond_broadcast(&ready);pthread_mutex_unlock(&lock);
#ifndef CICAA_HOST_TEST
 if(native_live) {if(av_native_stop()) {av_fail("native stop did not finish; resources retained");return;}native_live=0;}
#endif
 pthread_mutex_lock(&lock);
 while(count) {av_packet_free(&queue[head]);head=(head+1)%AV_SLOTS;count--;}
 nsps=npps=0;pthread_mutex_unlock(&lock);
 ack_flush();
}
