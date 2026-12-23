#include "xdcr_plugin.h"

/* A local diagnostic destination. Validate stream boundaries and decode
   timestamps without opening a socket or retaining the media. */
static uint64_t session;
static int64_t last_video, last_audio;
static int audio_seen, video_seen;

static int32_t __cdecl invoke(void *ctx, const xdcr_call *call, xdcr_buffer *out) {
    (void)ctx; (void)call; (void)out;
    return XDCR_UNSUPPORTED;
}

static void __cdecl release(void *ctx) { (void)ctx; }

static int32_t __cdecl consume(void *ctx, const xdcr_output_call *item) {
    (void)ctx;
    if (!item || item->size < sizeof(*item) || !item->session) return XDCR_INVALID;
    if (item->flags & XDCR_OUTPUT_START) {
        if (item->kind!=XDCR_OUTPUT_H264 || !(item->flags & XDCR_OUTPUT_KEY) ||
            !item->config.length || !item->config.data || item->config.data[0]!=1 ||
            item->session==session) return XDCR_INVALID;
        session=item->session;
        video_seen=audio_seen=0;
    }
    if (session!=item->session) return XDCR_INVALID;
    if (item->kind==XDCR_OUTPUT_END) {
        session=0;
        return XDCR_OK;
    }
    if (!item->data.length || !item->data.data || !item->time_num || !item->time_den)
        return XDCR_INVALID;
    if (item->kind==XDCR_OUTPUT_H264) {
        if (video_seen && item->dts<=last_video) return XDCR_INVALID;
        last_video=item->dts;
        video_seen=1;
    } else if (item->kind==XDCR_OUTPUT_AAC) {
        if (!video_seen || (!audio_seen && item->config.length<2) ||
            (audio_seen && item->dts<=last_audio)) return XDCR_INVALID;
        last_audio=item->dts;
        audio_seen=1;
    } else return XDCR_UNSUPPORTED;
    return XDCR_OK;
}

XDCR_EXPORT int32_t __cdecl xdcr_plugin_query(uint32_t id, uint32_t major,
        const xdcr_host *host, xdcr_control *out) {
    if (!host || host->size<sizeof(*host) || host->major!=1 || !out ||
        out->size<sizeof(*out)) return XDCR_UNSUPPORTED;
    if (id==XDCR_MEDIA_OUTPUT && major==XDCR_OUTPUT_MAJOR) {
        xdcr_media_output *target=(xdcr_media_output *)out;
        target->size=sizeof(*target);
        target->major=major;
        target->context=NULL;
        target->consume=consume;
        target->release=release;
        return XDCR_OK;
    }
    if (id!=XDCR_CONTROL || major!=XDCR_CONTROL_MAJOR) return XDCR_UNSUPPORTED;
    out->size=sizeof(*out);
    out->major=major;
    out->context=NULL;
    out->invoke=invoke;
    out->release=release;
    return XDCR_OK;
}
