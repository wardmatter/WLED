// Stub replacing sendspin-cpp's src/esp/client_connection.cpp.
// Outbound connections use esp_websocket_client, which requires esp-tls SSL transport.
// WLED's prebuilt Arduino core disables mbedTLS TLS (CONFIG_MBEDTLS_TLS_DISABLED), and WLED
// only accepts inbound connections from Sendspin servers.
#include "client_connection.h"

#include "platform/logging.h"

#include <utility>

namespace sendspin {

static const char* const TAG = "sendspin.client_connection";

SendspinClientConnection::SendspinClientConnection(std::string url) : url_(std::move(url)) {}

SendspinClientConnection::~SendspinClientConnection() = default;

void SendspinClientConnection::start() {
    SS_LOGE(TAG, "Outbound connections are not supported in this build: %s", this->url_.c_str());
}

void SendspinClientConnection::disconnect(SendspinGoodbyeReason /*reason*/) {}

void SendspinClientConnection::close_transport_now() {
    this->connected_ = false;
}

bool SendspinClientConnection::is_connected() const {
    return this->connected_;
}

SsErr SendspinClientConnection::send_text_message(const char* /*text*/, size_t /*len*/) {
    return SsErr::INVALID_STATE;
}

SsErr SendspinClientConnection::send_binary_message(const uint8_t* /*data*/, size_t /*len*/) {
    return SsErr::INVALID_STATE;
}

}  // namespace sendspin
