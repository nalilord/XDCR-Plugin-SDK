#include "xdcr_plugin.hpp"

struct Ping {
    const xdcr_host *host;

    int32_t invoke(const xdcr_call &call, xdcr_buffer &result) noexcept {
        if (!xdcr::equals(call.method,"ping")) return XDCR_UNSUPPORTED;
        if (host->now_ms() >= call.deadline_ms) return XDCR_FAILED;
        return xdcr::reply(result,R"({"pong":true})");
    }

    void release() noexcept { host=nullptr; }
};

static Ping instance{};

XDCR_EXPORT int32_t __cdecl xdcr_plugin_query(uint32_t id, uint32_t major,
        const xdcr_host *host, xdcr_control *out) {
    const auto status=xdcr::bind(id,major,host,out,instance);
    if (status==XDCR_OK) instance.host=host;
    return status;
}
