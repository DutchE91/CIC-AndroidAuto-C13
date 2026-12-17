/* CarPlay-style video backend (AAP_CPL_STYLE, test build 1.1.2-cpl1).
 *
 * Replaces aa_video_native.c. The phone's H.264 (avcC + length4 access units from the
 * V13 adapter queue) goes to CarPlay's libcicplay.so (installed by cic_cpl in
 * /mnt/hbdebug/cpl). libcicplay writes the /cicaa_live ring for CarPlay's cicaalive,
 * puts the RGB-route session id (SEI) into the stream and offers the DSP clock block,
 * so CarPlay's DSP image decodes into the Carmine L1 surfaces instead of the PAL output
 * that the IBA/DVD route captures through VP1 (the capture HmiMain switches off on C13).
 * The plugin starts the RGB route and takes L1 (cicplay_rgb_start / cicplay_l1_take).
 *
 * libcicplay API (reverse engineered from cic_cpl 2026.12.11, no headers published):
 *   int   cpr_prepare(void)              0 = mailbox + BAR2 of the CPL DSP image found
 *   void  cpr_set_stream_on(int)
 *   void* video_open(void)               ring + key-frame poller + session/SEI
 *   int   video_configure(void*, int 0, const void* avcC, unsigned len)
 *   int   video_frame_length4(void*, const void* au, unsigned len)
 *   void  video_close(void*)
 *   void  video_dsp_set_key_frame_request(void (*)(void*), void*)
 *   void (*cp_log_sink)(const char*)     data symbol: log lines (stderr when 0)
 * Producer never blocks HmiMain: libcicplay drops when the reader is slow. */
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <pthread.h>
#include <dlfcn.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include "aa_video.h"
#include "aap_paths.h"

typedef int   (*fn_v_i)(void);
typedef void  (*fn_i_v)(int);
typedef void* (*fn_open)(void);
typedef int   (*fn_cfg)(void*, int, const void*, unsigned);
typedef int   (*fn_frame)(void*, const void*, unsigned);
typedef void  (*fn_close)(void*);
typedef void  (*fn_kfcb)(void*);
typedef void  (*fn_setkf)(fn_kfcb, void*);
typedef void  (*fn_sink)(const char*);

static struct {
    void *lib;
    fn_v_i prepare; fn_i_v stream_on; fn_open open; fn_cfg configure; fn_frame frame;
    fn_close close; fn_setkf set_kf; fn_sink *log_sink;
    pthread_t thread; int live; aa_log_fn log; void *h;
    volatile int want_idr, configured, need_idr;
    unsigned long frames, dropped_wait_idr, refused;
    unsigned long long last_idr_ms; unsigned long idr_granted, restarts;
    volatile unsigned long long want_ms, backlog_ms; unsigned long backlog_ignored;   /* full2r */
    volatile unsigned *ring; unsigned long long ring_try_ms; unsigned long ring_bad;
} c;
#define IDR_GAP_MS 30000ULL  /* AA has no cheap key-frame request: a focus toggle restarts the stream */
#define IDR_SETTLE_MS 50ULL  /* a request must stand this long: a backlog line may still cancel it */
#define BACKLOG_MS 500ULL    /* key-frame requests this close to "rgb.dsp.backlog" are ignored */
/* /cicaa_live as cicaalive / libcicplay lay it out: magic, data size, write pos, read pos,
 * reader attached; then the data area. Mapped read-only: we only look at the positions. */
#define RING_MAGIC 0x4c495631u   /* "1VIL" */
#define RING_SIZE  0x200000u
#define RING_MAP   0x250
static unsigned long long now_ms(void)
{
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    return (unsigned long long)t.tv_sec * 1000ULL + (unsigned long long)(t.tv_nsec / 1000000);
}

/* full2r: the DSP side reports "rgb.dsp.backlog" while it catches up. A key-frame
 * request in that window is a symptom of the backlog, not a lost picture: a focus
 * toggle would only restart the stream and make it worse. */
static void sink(const char *line)
{
    if (strstr(line, "rgb.dsp.backlog")) {
        unsigned long long n = now_ms();
        c.backlog_ms = n;
        if (c.want_idr && n - c.want_ms < BACKLOG_MS) { c.want_idr = 0; c.backlog_ignored++; }
    }
    if (c.log) c.log("cpl: %s", line);
}
static void key_frame_wanted(void *u)
{
    unsigned long long n = now_ms(); (void)u;
    if (c.backlog_ms && n - c.backlog_ms < BACKLOG_MS) { c.backlog_ignored++; return; }
    c.want_ms = n; c.want_idr = 1;
}

/* full2r: read-only view of the /cicaa_live ring, for the video ACK (av_ring_consumed) */
static void ring_open(void)
{
    unsigned long long n = now_ms();
    int fd; volatile unsigned *m;
    if (c.ring || (c.ring_try_ms && n - c.ring_try_ms < 1000)) return;
    c.ring_try_ms = n;
    fd = shm_open("/cicaa_live", O_RDONLY, 0);
    if (fd < 0) return;
    m = (volatile unsigned *)mmap(0, RING_MAP, PROT_READ, MAP_SHARED, fd, 0);
    close(fd);
    if (m == (volatile unsigned *)MAP_FAILED) return;
    if (m[0] != RING_MAGIC || m[1] != RING_SIZE) {
        munmap((void *)m, RING_MAP);
        if (++c.ring_bad == 1) c.log("CPL video: /cicaa_live has another layout: video ACK without backpressure");
    } else {
        c.ring = m;
        c.log("CPL video: /cicaa_live mapped read-only: video ACK once the reader took the frame");
    }
}
static void ring_close(void)
{
    if (c.ring) munmap((void *)c.ring, RING_MAP);
    c.ring = 0; c.ring_try_ms = 0;
}
static unsigned ring_dist(unsigned a, unsigned b) { if (b >= a) return b - a; return b + RING_SIZE - a; }
/* 1 once the reader passed ring position pos (or nothing to wait for) */
int av_ring_consumed(unsigned pos)
{
    volatile unsigned *r = c.ring;
    unsigned w, rd;
    if (!r || !r[4]) return 1;
    w = r[2]; rd = r[3];
    if (w >= RING_SIZE || rd >= RING_SIZE || pos >= RING_SIZE) return 1;
    return ring_dist(rd, w) <= ring_dist(pos, w);
}
/* bytes written to the ring and not read yet */
int av_ring_unread(unsigned *bytes)
{
    volatile unsigned *r = c.ring;
    unsigned w, rd;
    if (!r) return 0;
    w = r[2]; rd = r[3];
    if (w >= RING_SIZE || rd >= RING_SIZE) return 0;
    *bytes = ring_dist(rd, w);
    return 1;
}

static int frame_is_idr(const unsigned char *d, size_t len)
{
    size_t o = 0;
    while (o + 4 < len) {
        uint32_t l = ((uint32_t)d[o] << 24) | ((uint32_t)d[o+1] << 16) | ((uint32_t)d[o+2] << 8) | d[o+3];
        if (o + 4 + l > len || !l) break;
        if ((d[o+4] & 31) == 5) return 1;
        o += 4 + l;
    }
    return 0;
}

static int lib_load(aa_log_fn log)
{
    if (c.lib) return 0;
    c.lib = dlopen(AAP_CPL_LIB, RTLD_NOW | RTLD_GLOBAL);
    if (!c.lib) { log("CPL video: %s not loadable (cic_cpl installed?)", AAP_CPL_LIB); return -1; }
    c.prepare   = (fn_v_i)dlsym(c.lib, "cpr_prepare");
    c.stream_on = (fn_i_v)dlsym(c.lib, "cpr_set_stream_on");
    c.open      = (fn_open)dlsym(c.lib, "video_open");
    c.configure = (fn_cfg)dlsym(c.lib, "video_configure");
    c.frame     = (fn_frame)dlsym(c.lib, "video_frame_length4");
    c.close     = (fn_close)dlsym(c.lib, "video_close");
    c.set_kf    = (fn_setkf)dlsym(c.lib, "video_dsp_set_key_frame_request");
    c.log_sink  = (fn_sink*)dlsym(c.lib, "cp_log_sink");
    if (!(c.prepare && c.stream_on && c.open && c.configure && c.frame && c.close && c.set_kf)) {
        log("CPL video: libcicplay.so lacks the video exports (other version?)");
        c.lib = 0; return -1;
    }
    return 0;
}

static void *worker(void *u)
{
    av_packet p; (void)u;
    while (av_take(&p, 1)) {
        if (p.kind == AV_CONFIG) {
            int rc = c.configure(c.h, 0, p.data, (unsigned)p.size);
            c.log("CPL video: avcC %u bytes -> video_configure rc=%d", (unsigned)p.size, rc);
            if (rc == 0) c.configured = 1;
            c.need_idr = 1;
        } else if (p.kind == AV_FRAME) {
            c.frames++;
            if (c.need_idr && !frame_is_idr(p.data, p.size)) {
                c.dropped_wait_idr++; c.want_ms = now_ms(); c.want_idr = 1;
                av_ack_done(p.ack, 0, 0);
            } else {
                c.need_idr = 0;
                ring_open();
                if (c.frame(c.h, p.data, (unsigned)p.size) < 0) {
                    if ((++c.refused % 100) == 1) c.log("CPL video: frame refused (%lu so far)", c.refused);
                } else if (c.ring && c.ring[4] && c.ring[2] < RING_SIZE) {
                    av_ack_done(p.ack, 1, c.ring[2]);   /* ACK once the reader passed the frame's end */
                    goto next;
                }
                av_ack_done(p.ack, 0, 0);
            }
        } else if (p.ack) av_ack_done(p.ack, 0, 0);
next:
        av_packet_free(&p);
    }
    return 0;
}

int av_native_start(aa_log_fn log, unsigned w, unsigned h)
{
    int rc;
    if (c.live) return -1;
    c.log = log;
    if (c.h) {   /* phone restarted its stream: same libcicplay handle = same RGB/DSP session */
        c.need_idr = 1; c.want_idr = 0; c.restarts++;   /* the restart brings an IDR */
        if (pthread_create(&c.thread, 0, worker, 0)) return -1;
        c.live = 1;
        log("CPL video: phone stream restart %lu, libcicplay session kept, stream %ux%u", c.restarts, w, h);
        return 0;
    }
    if (lib_load(log)) return -1;
    if (c.log_sink && !*c.log_sink) *c.log_sink = sink;
    rc = c.prepare();
    if (rc != 0) { log("CPL video: cpr_prepare %d: CarPlay DSP image not linked (dspload)?", rc); return -1; }
    c.stream_on(1);
    c.want_idr = 0; c.configured = 0; c.need_idr = 1;
    c.frames = c.dropped_wait_idr = c.refused = 0;
    c.last_idr_ms = 0; c.idr_granted = c.restarts = 0;
    c.want_ms = c.backlog_ms = 0; c.backlog_ignored = 0; c.ring_bad = 0;
    ring_close();
    c.set_kf(key_frame_wanted, 0);
    c.h = c.open();
    if (!c.h) { log("CPL video: video_open failed"); c.set_kf(0, 0); c.stream_on(0); return -1; }
    if (pthread_create(&c.thread, 0, worker, 0)) {
        c.close(c.h); c.h = 0; c.set_kf(0, 0); c.stream_on(0); return -1;
    }
    c.live = 1;
    log("CPL video: libcicplay route ready, stream %ux%u", w, h);
    return 0;
}

int av_native_stop(void)
{
    if (!c.live) return 0;
    if (pthread_join(c.thread, 0)) return -1;   /* av_close() already woke av_take */
    c.live = 0;   /* handle kept: the phone may restart its stream (av_native_release ends it) */
    c.log("CPL video: phone stream stopped (%lu frames so far), libcicplay session kept", c.frames);
    return 0;
}

/* end of the AA session: close the libcicplay handle (RGB/DSP stream session) */
void av_native_release(void)
{
    if (c.live || !c.h) return;
    c.configured = 0;
    c.set_kf(0, 0);
    ring_close();
    c.close(c.h); c.h = 0;
    c.stream_on(0);
    c.log("CPL video: stopped (%lu frames, %lu skipped before IDR, %lu refused, %lu phone restarts, %lu key-frame toggles, %lu backlog key-frame requests ignored)",
          c.frames, c.dropped_wait_idr, c.refused, c.restarts, c.idr_granted, c.backlog_ignored);
    if (c.log_sink && *c.log_sink == sink) *c.log_sink = 0;
}

/* aa_core asks: should we poke the phone for a new IDR (cicaalive or the DSP asked)? */
int av_native_want_idr(void)
{
    unsigned long long n;
    if (!c.want_idr) return 0;
    n = now_ms();
    if (n - c.want_ms < IDR_SETTLE_MS) return 0;
    if (c.last_idr_ms && n - c.last_idr_ms < IDR_GAP_MS) return 0;   /* stays pending */
    c.want_idr = 0; c.last_idr_ms = n; c.idr_granted++;
    return 1;
}

/* Plugin (dlsym): 1 once the phone's codec configuration reached libcicplay. */
int cicaa_video_ready(void) { return c.h && c.configured; }   /* stable across phone stream restarts */
