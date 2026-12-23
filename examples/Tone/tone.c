#include "xdcr_plugin.h"

static int32_t __cdecl invoke(void *ctx, const xdcr_call *call, xdcr_buffer *out) {
    (void)ctx; (void)call; (void)out;
    return XDCR_UNSUPPORTED;
}

static void __cdecl release(void *ctx) { (void)ctx; }

/* A quiet 1 kHz sine. Use absolute sample positions so skipped batches
   do not shift the phase. This freestanding example needs no math runtime. */
int _fltused=0;
static const float cycle[48]={
    0.00000000f, 0.00652631f, 0.01294095f, 0.01913417f, 0.02500000f, 0.03043807f,
    0.03535534f, 0.03966767f, 0.04330127f, 0.04619398f, 0.04829629f, 0.04957224f,
    0.05000000f, 0.04957224f, 0.04829629f, 0.04619398f, 0.04330127f, 0.03966767f,
    0.03535534f, 0.03043807f, 0.02500000f, 0.01913417f, 0.01294095f, 0.00652631f,
    0.00000000f, -0.00652631f, -0.01294095f, -0.01913417f, -0.02500000f, -0.03043807f,
    -0.03535534f, -0.03966767f, -0.04330127f, -0.04619398f, -0.04829629f, -0.04957224f,
    -0.05000000f, -0.04957224f, -0.04829629f, -0.04619398f, -0.04330127f, -0.03966767f,
    -0.03535534f, -0.03043807f, -0.02500000f, -0.01913417f, -0.01294095f, -0.00652631f
};

static int32_t __cdecl render(void *ctx, const xdcr_audio_call *block, xdcr_buffer *out) {
    (void)ctx;
    if (!block || block->size<sizeof(*block) || block->rate!=48000 ||
        block->channels!=2 || block->frames==0) return XDCR_INVALID;
    if (!out || block->frames>out->capacity/(2*sizeof(float))) return XDCR_NO_SPACE;
    float *pcm=(float *)out->data;
    for (uint32_t i=0; i<block->frames; ++i)
        pcm[2*i]=pcm[2*i+1]=cycle[(block->first_frame+i)%48];
    out->length=block->frames*2*sizeof(float);
    return XDCR_OK;
}

XDCR_EXPORT int32_t __cdecl xdcr_plugin_query(uint32_t id, uint32_t major,
        const xdcr_host *host, xdcr_control *out) {
    if (!host || host->size<sizeof(*host) || host->major!=1 || !out ||
        out->size<sizeof(*out)) return XDCR_UNSUPPORTED;
    if (id==XDCR_AUDIO_SOURCE && major==XDCR_AUDIO_MAJOR) {
        xdcr_audio_source *audio=(xdcr_audio_source *)out;
        audio->size=sizeof(*audio);
        audio->major=major;
        audio->context=NULL;
        audio->render=render;
        audio->release=release;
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
