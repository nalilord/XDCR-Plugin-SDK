#include "xdcr_plugin.h"

static int32_t __cdecl invoke(void *ctx, const xdcr_call *call, xdcr_buffer *out) {
    (void)ctx; (void)call; (void)out;
    return XDCR_UNSUPPORTED;
}

static void __cdecl release(void *ctx) { (void)ctx; }

static uint32_t blend(uint32_t a, uint32_t b, uint32_t t) {
    return (a * (255u - t) + b * t + 127u) / 255u;
}

static void gradient(const xdcr_effect_call *f, uint8_t *dst) {
    const uint8_t *src = f->a.data;
    const uint32_t mix = (f->mix * 255 + 5000) / 10000;
    uint32_t ramp[256];
    for (int i = 0; i < 256; ++i) {
        const int t = i + f->settings[2] * i * (255-i) / 25500;
        ramp[i] = 0;
        for (int j = 0; j < 3; ++j) {
            unsigned shift = 16 - 8*j;
            ramp[i] |= blend((f->settings[0] >> shift) & 255,
                             (f->settings[1] >> shift) & 255, (uint32_t)t) << (j*8);
        }
    }
    for (uint32_t i = 0; i < f->a.length; i += 4) {
        int l = (19*src[i] + 183*src[i+1] + 54*src[i+2] + 128) >> 8;
        uint32_t color = ramp[l];
        if (mix == 255) {
            color |= (uint32_t)src[i+3] << 24;
            __builtin_memcpy(dst+i, &color, 4);
        } else {
            for (int j = 0; j < 3; ++j)
                dst[i+j] = (uint8_t)blend(src[i+j], (color >> (j*8)) & 255, mix);
            dst[i+3] = src[i+3];
        }
    }
}

/* Directions 0..3 are left, right, top and bottom starting edges. */
static void reveal(const xdcr_effect_call *f, uint8_t *dst) {
    int vertical = f->settings[0] >= 2;
    int reverse = f->settings[0] & 1;
    int extent = vertical ? (int)f->height : (int)f->width;
    int soft = extent * f->settings[1] / 100;
    int front = (int)f->progress * (extent + soft) / 10000;
    for (uint32_t y = 0; y < f->height; ++y)
        for (uint32_t x = 0; x < f->width; ++x) {
            int p = vertical ? (int)y : (int)x;
            int edge = front - (reverse ? extent - p - 1 : p);
            unsigned t = edge <= 0 ? 0 : edge >= soft ? 255 : (unsigned)(edge * 255 / soft);
            uint32_t i = 4*(y*f->width + x);
            if (t == 0) __builtin_memcpy(dst+i, f->a.data+i, 4);
            else if (t == 255) __builtin_memcpy(dst+i, f->b.data+i, 4);
            else for (int j = 0; j < 4; ++j)
                dst[i+j] = (uint8_t)blend(f->a.data[i+j], f->b.data[i+j], t);
        }
}

static int32_t __cdecl process(void *ctx, const xdcr_effect_call *f, xdcr_buffer *out) {
    (void)ctx;
    if (!f || f->size < sizeof(*f) || f->version != 1 || !out || !out->data ||
        !f->width || f->width > 1920 || !f->height || f->height > 1080 ||
        f->mix > 10000 || f->progress > 10000 || !f->a.data ||
        f->a.length != f->width * f->height * 4 || out->capacity < f->a.length)
        return XDCR_INVALID;
    if (f->inputs == 1 && f->count == 3 && f->settings[2] >= -100 && f->settings[2] <= 100)
        gradient(f, out->data);
    else if (f->inputs == 2 && f->count == 2 && f->b.data && f->b.length == f->a.length &&
             (uint32_t)f->settings[0] <= 3 && (uint32_t)f->settings[1] <= 100)
        reveal(f, out->data);
    else return XDCR_INVALID;
    out->length = f->a.length;
    return XDCR_OK;
}

XDCR_EXPORT int32_t __cdecl xdcr_plugin_query(uint32_t id, uint32_t major,
        const xdcr_host *host, xdcr_control *out) {
    if (!host || host->size < sizeof(*host) || host->major != 1 || !out ||
        out->size < sizeof(*out) || major != 1) return XDCR_UNSUPPORTED;
    if (id == XDCR_VIDEO_EFFECT) {
        xdcr_video_effect *fx = (xdcr_video_effect *)out;
        fx->size = sizeof(*fx);
        fx->major = major;
        fx->context = NULL;
        fx->process = process;
        fx->release = release;
        return XDCR_OK;
    }
    if (id != XDCR_CONTROL) return XDCR_UNSUPPORTED;
    out->size = sizeof(*out);
    out->major = major;
    out->context = NULL;
    out->invoke = invoke;
    out->release = release;
    return XDCR_OK;
}
