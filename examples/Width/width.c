#include "xdcr_plugin.h"

int _fltused=0;
static void __cdecl release(void *context) { (void)context; }

static int32_t __cdecl invoke(void *context, const xdcr_call *call, xdcr_buffer *out) {
    (void)context; (void)call; (void)out;
    return XDCR_UNSUPPORTED;
}

static int matches(xdcr_view value, const char *name, uint32_t length) {
    if (!value.data || value.length!=length) return 0;
    for (uint32_t i=0; i<length; ++i) if (value.data[i]!=(uint8_t)name[i]) return 0;
    return 1;
}

static float limit(float x) { return x<-1 ? -1 : (x>1 ? 1 : x); }

static int32_t __cdecl process(void *context, const xdcr_audio_call *block,
        const xdcr_view *input, xdcr_buffer *output) {
    (void)context;
    if (!block || block->size<sizeof(*block) || block->frames!=480 ||
        block->rate!=48000 || block->channels!=2 || !input || !input->data ||
        input->length!=block->frames*8) return XDCR_INVALID;
    if (!output || !output->data || output->capacity<input->length) return XDCR_NO_SPACE;
    float width;
    if (matches(block->source,"mono",4)) width=0;
    else if (matches(block->source,"narrow",6)) width=0.5f;
    else return XDCR_UNSUPPORTED;
    const float *in=(const float *)input->data;
    float *out=(float *)output->data;
    for (uint32_t i=0; i<block->frames; ++i) {
        float mid=(in[2*i]+in[2*i+1])*0.5f;
        float side=(in[2*i]-in[2*i+1])*(0.5f*width);
        out[2*i]=limit(mid+side);
        out[2*i+1]=limit(mid-side);
    }
    output->length=input->length;
    return XDCR_OK;
}

XDCR_EXPORT int32_t __cdecl xdcr_plugin_query(uint32_t id, uint32_t major,
        const xdcr_host *host, xdcr_control *out) {
    if (!host || host->size<sizeof(*host) || host->major!=1 || !out ||
        out->size<sizeof(*out)) return XDCR_UNSUPPORTED;
    if (id==XDCR_AUDIO_INSERT && major==XDCR_INSERT_MAJOR) {
        xdcr_audio_insert *fx=(xdcr_audio_insert *)out;
        fx->size=sizeof(*fx);
        fx->major=major;
        fx->context=NULL;
        fx->process=process;
        fx->release=release;
        return XDCR_OK;
    }
    if (id!=XDCR_CONTROL || major!=1) return XDCR_UNSUPPORTED;
    out->size=sizeof(*out);
    out->major=major;
    out->context=NULL;
    out->invoke=invoke;
    out->release=release;
    return XDCR_OK;
}
