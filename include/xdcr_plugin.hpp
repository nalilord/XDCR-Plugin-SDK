#ifndef XDCR_PLUGIN_HPP
#define XDCR_PLUGIN_HPP

#include "xdcr_plugin.h"

// C++17, with no C++ runtime dependency. The adapter borrows a plug-in
// object until release(). Neither its address nor any C++ type leaves the DLL
// except for the opaque context returned to the worker.
namespace xdcr {
template<size_t N>
bool equals(xdcr_view value, const char (&literal)[N]) noexcept {
    if (value.length != N-1 || (!value.data && value.length)) return false;
    for (size_t i=0; i<N-1; ++i)
        if (value.data[i] != static_cast<uint8_t>(literal[i])) return false;
    return true;
}

inline int32_t write(xdcr_buffer &out, const uint8_t *bytes, uint32_t count) noexcept {
    if (!bytes || !out.data) return XDCR_INVALID;
    if (count > out.capacity) return XDCR_NO_SPACE;
    for (uint32_t i=0; i<count; ++i) out.data[i]=bytes[i];
    out.length=count;
    return XDCR_OK;
}

template<size_t N>
int32_t reply(xdcr_buffer &out, const char (&json)[N]) noexcept {
    static_assert(N>1 && N<=65537, "Expected a JSON object of at most 65536 bytes");
    return write(out,reinterpret_cast<const uint8_t *>(json),static_cast<uint32_t>(N-1));
}

template<class T>
int32_t bind(uint32_t id, uint32_t major, const xdcr_host *host,
             xdcr_control *out, T &object) noexcept {
    if (id!=XDCR_CONTROL || major!=XDCR_CONTROL_MAJOR || !host ||
        host->size<sizeof(*host) || host->major!=1 || !host->now_ms ||
        !out || out->size<sizeof(*out)) return XDCR_UNSUPPORTED;
    out->size=sizeof(*out);
    out->major=major;
    out->context=&object;
    out->invoke=[](void *context, const xdcr_call *call, xdcr_buffer *result) noexcept -> int32_t {
        if (!context || !call || call->size<sizeof(*call) || !result) return XDCR_INVALID;
        auto &self=*static_cast<T *>(context);
        static_assert(noexcept(self.invoke(*call,*result)), "Declare invoke noexcept");
        return self.invoke(*call,*result);
    };
    out->release=[](void *context) noexcept {
        static_assert(noexcept(static_cast<T *>(context)->release()), "Declare release noexcept");
        static_cast<T *>(context)->release();
    };
    return XDCR_OK;
}
} // namespace xdcr
#endif
