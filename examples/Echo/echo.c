#include "xdcr_plugin.h"

static const xdcr_host *clock_host;

static int32_t __cdecl invoke(void *context, const xdcr_call *call, xdcr_buffer *out) {
    (void)context;
    if (!call || call->size < sizeof(*call) || !out) return XDCR_INVALID;
    if (clock_host->now_ms() >= call->deadline_ms) return XDCR_FAILED;
    const uint8_t *s = call->method.data;
    if (call->method.length != 4 || s[0]!='e' || s[1]!='c' || s[2]!='h' || s[3]!='o')
        return XDCR_UNSUPPORTED;
    if (call->json.length > out->capacity) return XDCR_NO_SPACE;
    for (uint32_t i=0; i<call->json.length; ++i) out->data[i]=call->json.data[i];
    out->length=call->json.length;
    return XDCR_OK;
}

static void __cdecl release(void *context) {
    (void)context;
    clock_host=NULL;
}

XDCR_EXPORT int32_t __cdecl xdcr_plugin_query(uint32_t id, uint32_t major,
        const xdcr_host *host, xdcr_control *out) {
    if (id!=XDCR_CONTROL || major!=XDCR_CONTROL_MAJOR || !host ||
        host->size<sizeof(*host) || host->major!=1 || !host->now_ms ||
        !out || out->size<sizeof(*out)) return XDCR_UNSUPPORTED;
    clock_host=host;
    out->size=sizeof(*out);
    out->major=major;
    out->context=NULL;
    out->invoke=invoke;
    out->release=release;
    return XDCR_OK;
}
