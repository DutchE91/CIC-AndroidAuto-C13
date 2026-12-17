#ifndef AA_VIDEO_H
#define AA_VIDEO_H
#include <stddef.h>
#include <stdint.h>
#include "aa_core.h"
enum { AV_CONFIG=1, AV_FRAME=2 };
typedef struct { unsigned char *data; size_t size; uint64_t pts; int kind; unsigned ack; } av_packet;
int av_open(aa_log_fn log,unsigned width,unsigned height);
int av_push(int id,const unsigned char *data,size_t size);
int av_take(av_packet *packet,int wait);
void av_packet_free(av_packet *packet);
void av_close(void);
int av_failed(void);
void av_fail(const char *reason);
int av_native_start(aa_log_fn log,unsigned width,unsigned height);
int av_native_stop(void);
void av_native_release(void);
int av_native_want_idr(void);
/* full2r: video ACK backpressure. Each accepted AA video message gets an ACK slot;
 * aa_core sends the AA ACK only once cicaalive has read the frame from /cicaa_live. */
void av_ack_reset(void);
void av_ack_done(unsigned seq, int ok, unsigned ringpos);
int av_ack_take(int flush, unsigned *forced_ms);
void av_ack_get_stats(unsigned long out[9]);   /* acked forced flushed read(AUs) backlogKB pending max_pending delay_sum delay_max */
int av_ring_consumed(unsigned pos);
int av_ring_unread(unsigned *bytes);
#endif
