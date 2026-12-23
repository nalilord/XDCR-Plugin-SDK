#include "xdcr_plugin.h"

static int32_t __cdecl invoke(void *ctx, const xdcr_call *call, xdcr_buffer *out) {
    (void)ctx; (void)call; (void)out;
    return XDCR_UNSUPPORTED;
}

static void __cdecl release(void *ctx) { (void)ctx; }

/* Transparent ribbon with a travelling teal pulse and a violet tail. */
static int32_t __cdecl render(void *ctx, const xdcr_video_call *frame, xdcr_buffer *out) {
    (void)ctx;
    if (!frame || frame->size<sizeof(*frame) || frame->width!=640 || frame->height!=96)
        return XDCR_INVALID;
    if (!out || out->capacity<640*96*4) return XDCR_NO_SPACE;
    uint32_t head=(uint32_t)(frame->time_us/4000 % 640);
    for (uint32_t x=0; x<640; ++x) {
        uint32_t delay=(head+640-x)%640;
        uint32_t pulse=delay<160 ? 160-delay : 0;
        uint32_t height=2+(pulse*(8+((x/8)*37)%30))/160;
        for (uint32_t y=48-height; y<48+height; ++y) {
            uint8_t *p=out->data+(640*y+x)*4;
            p[0]=255-pulse/4;
            p[1]=128+3*pulse/4;
            p[2]=165-3*pulse/4;
            p[3]=(x%8<6) ? 92+pulse : 0;
        }
    }
    out->length=640*96*4;
    return XDCR_OK;
}

XDCR_EXPORT int32_t __cdecl xdcr_plugin_query(uint32_t id, uint32_t major,
        const xdcr_host *host, xdcr_control *out) {
    if (!host || host->size<sizeof(*host) || host->major!=1 || !out ||
        out->size<sizeof(*out)) return XDCR_UNSUPPORTED;
    if (id==XDCR_VIDEO_SOURCE && major==XDCR_VIDEO_MAJOR) {
        xdcr_video_source *video=(xdcr_video_source *)out;
        video->size=sizeof(*video);
        video->major=major;
        video->context=NULL;
        video->render=render;
        video->release=release;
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
