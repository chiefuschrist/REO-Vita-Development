#include "network/native/snap_iop_transport.h"
#include <algorithm>

struct SnapIopTransport::Impl {};
SnapIopTransport::SnapIopTransport() = default;
SnapIopTransport::~SnapIopTransport() = default;
void SnapIopTransport::reset() {}
std::vector<uint8_t> SnapIopTransport::call(uint32_t, const std::vector<uint8_t>& request, size_t bytes) {
    constexpr size_t header = 0x1c;
    std::vector<uint8_t> reply(std::min<size_t>(bytes, 256 * 1024));
    std::copy_n(request.begin(),std::min({request.size(),reply.size(),header}),reply.begin());
    if (reply.size() >= header)
        std::fill_n(reply.begin()+0x18,4,0xff);
    return reply;
}
