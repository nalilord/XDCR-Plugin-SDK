#ifndef XDCR_PLUGIN_H
#define XDCR_PLUGIN_H
/* Experimental Windows x64 ABI. All pointers are local to the worker.
   Views are borrowed UTF-8 bytes, without a trailing NUL. */
#include <stdint.h>
#include <stddef.h>

#define XDCR_CALL_REHEARSAL 1u
#define XDCR_AUDIO_INSERT 6u
#define XDCR_INSERT_MAJOR 1u
#define XDCR_MEDIA_OUTPUT 5u
#define XDCR_OUTPUT_MAJOR 1u
#define XDCR_OUTPUT_END 1u
#define XDCR_OUTPUT_H264 2u
#define XDCR_OUTPUT_AAC 3u
#define XDCR_OUTPUT_BGRA 4u
#define XDCR_OUTPUT_PCM 5u
#define XDCR_OUTPUT_KEY 2u
#define XDCR_OUTPUT_START 4u
#define XDCR_VIDEO_EFFECT 4u
#define XDCR_EFFECT_MAJOR 1u
#define XDCR_AUDIO_SOURCE 3u
#define XDCR_AUDIO_MAJOR 1u
#define XDCR_VIDEO_SOURCE 2u
#define XDCR_VIDEO_MAJOR 1u
#define XDCR_CONTROL 1u
#define XDCR_CONTROL_MAJOR 1u
#define XDCR_OK 0
#define XDCR_UNSUPPORTED 1
#define XDCR_INVALID 2
#define XDCR_NO_SPACE 3
#define XDCR_FAILED 4

#ifdef __cplusplus
#define XDCR_EXPORT extern "C" __declspec(dllexport)
#define XDCR_ASSERT static_assert
#else
#define XDCR_EXPORT __declspec(dllexport)
#define XDCR_ASSERT _Static_assert
#endif

#pragma pack(push, 8)
typedef struct {
    const uint8_t *data;
    uint32_t length, reserved;
} xdcr_view;

typedef struct {
    uint8_t *data;
    uint32_t capacity, length;
} xdcr_buffer;

typedef struct {
    uint32_t size, major;
    uint64_t (__cdecl *now_ms)(void);
} xdcr_host;

typedef struct {
    uint32_t size, flags;
    uint64_t id, deadline_ms;
    xdcr_view instance, method, json;
} xdcr_call;

typedef struct {
    uint32_t size, major;
    void *context;
    int32_t (__cdecl *invoke)(void *, const xdcr_call *, xdcr_buffer *);
    void (__cdecl *release)(void *);
} xdcr_control;

/* XDCR_VIDEO_SOURCE uses a table with the same header and size as control.
   The worker supplies tightly packed straight-alpha BGRA8 storage. */
typedef struct {
    uint32_t size, flags;
    uint64_t id, deadline_ms, time_us;
    xdcr_view instance, source;
    uint32_t width, height;
} xdcr_video_call;

typedef struct {
    uint32_t size, major;
    void *context;
    int32_t (__cdecl *render)(void *, const xdcr_video_call *, xdcr_buffer *);
    void (__cdecl *release)(void *);
} xdcr_video_source;

/* Interleaved float32, left then right. first_frame uses the 48 kHz mixer clock. */
typedef struct {
    uint32_t size, flags;
    uint64_t id, deadline_ms, first_frame;
    xdcr_view instance, source;
    uint32_t frames, rate, channels, reserved;
} xdcr_audio_call;

typedef struct {
    uint32_t size, major;
    void *context;
    int32_t (__cdecl *render)(void *, const xdcr_audio_call *, xdcr_buffer *);
    void (__cdecl *release)(void *);
} xdcr_audio_source;

/* The block identifies the insert in source. Input and output cover the
   same 480 stereo frames. The host delays both wet and dry paths. */
typedef struct {
    uint32_t size, major;
    void *context;
    int32_t (__cdecl *process)(void *, const xdcr_audio_call *, const xdcr_view *, xdcr_buffer *);
    void (__cdecl *release)(void *);
} xdcr_audio_insert;

/* Output data is borrowed only until consume returns. Timestamps are
   signed ticks in time_num/time_den seconds. START resets decoder state.
   Configuration is avcC or AudioSpecificConfig for encoded packets.
   Raw START is the first tightly packed, top-down BGRA8 picture (us).
   Optional PCM is interleaved stereo float32 (ticks at 48000 Hz).
   Use per-kind timestamps. Raw packets have empty configuration. */
typedef struct {
    uint32_t size, flags;
    uint64_t id, deadline_ms, session;
    xdcr_view target;
    uint32_t kind, width, height, time_num, time_den, reserved;
    int64_t pts, dts, duration;
    xdcr_view config, data;
} xdcr_output_call;

typedef struct {
    uint32_t size, major;
    void *context;
    int32_t (__cdecl *consume)(void *, const xdcr_output_call *);
    void (__cdecl *release)(void *);
} xdcr_media_output;

/* One straight-alpha BGRA8 input for a filter, two for a transition.
   Rows are packed (width * 4). progress and mix are in [0,10000].
   settings are ordered as declared, integer or 0x00BBGGRR. */
typedef struct {
    uint32_t size, flags;
    uint64_t id, deadline_ms, time_us;
    xdcr_view instance, effect;
    uint32_t width, height, inputs, version, progress, mix, count;
    int32_t settings[5];
    xdcr_view a, b;
} xdcr_effect_call;

typedef struct {
    uint32_t size, major;
    void *context;
    int32_t (__cdecl *process)(void *, const xdcr_effect_call *, xdcr_buffer *);
    void (__cdecl *release)(void *);
} xdcr_video_effect;

typedef int32_t (__cdecl *xdcr_query_fn)(uint32_t, uint32_t, const xdcr_host *, xdcr_control *);
#pragma pack(pop)

XDCR_ASSERT(sizeof(xdcr_output_call)==128 && offsetof(xdcr_output_call,config)==96, "output call layout");
XDCR_ASSERT(sizeof(xdcr_media_output)==32 && offsetof(xdcr_media_output,consume)==16, "output layout");
XDCR_ASSERT(sizeof(xdcr_effect_call)==144 && offsetof(xdcr_effect_call,a)==112, "effect call layout");
XDCR_ASSERT(sizeof(xdcr_video_effect)==32 && offsetof(xdcr_video_effect,process)==16, "effect layout");
XDCR_ASSERT(sizeof(xdcr_audio_call)==80 && offsetof(xdcr_audio_call,frames)==64, "audio call layout");
XDCR_ASSERT(sizeof(xdcr_audio_insert)==32 && offsetof(xdcr_audio_insert,process)==16, "audio insert layout");
XDCR_ASSERT(sizeof(xdcr_audio_source)==32 && offsetof(xdcr_audio_source,render)==16, "audio source layout");
XDCR_ASSERT(sizeof(xdcr_video_call)==72 && offsetof(xdcr_video_call,width)==64, "video call layout");
XDCR_ASSERT(sizeof(xdcr_video_source)==32 && offsetof(xdcr_video_source,render)==16, "video source layout");
XDCR_ASSERT(sizeof(xdcr_view)==16 && sizeof(xdcr_buffer)==16, "view size");
XDCR_ASSERT(sizeof(xdcr_host)==16 && offsetof(xdcr_host,now_ms)==8, "host layout");
XDCR_ASSERT(sizeof(xdcr_call)==72 && offsetof(xdcr_call,json)==56, "call layout");
XDCR_ASSERT(sizeof(xdcr_control)==32 && offsetof(xdcr_control,invoke)==16, "control layout");

XDCR_EXPORT int32_t __cdecl xdcr_plugin_query(uint32_t interface_id, uint32_t major,
    const xdcr_host *host, xdcr_control *out);
#endif
