#include "TelegramSender.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>

namespace {
constexpr int kHttpOkFirst = 200;
constexpr int kHttpOkLast = 299;
}  // namespace

TelegramSender::TelegramSender(
    const char* bot_token,
    const char* chat_id,
    uint32_t handshake_timeout_s,
    int32_t connect_timeout_ms,
    uint16_t read_timeout_ms
)
    : bot_token_(bot_token),
      chat_id_(chat_id),
      handshake_timeout_s_(handshake_timeout_s),
      connect_timeout_ms_(connect_timeout_ms),
      read_timeout_ms_(read_timeout_ms) {
}

bool TelegramSender::send(const char* text) const {
    NetworkClientSecure client;
    client.useBuiltinCACertBundle();
    client.setHandshakeTimeout(handshake_timeout_s_);

    HTTPClient http;
    http.setConnectTimeout(connect_timeout_ms_);
    http.setTimeout(read_timeout_ms_);

    const String url = String(kBaseUrl) + bot_token_ + "/sendMessage";
    if (!http.begin(client, url)) {
        return false;
    }

    const String payload = "{\"chat_id\":\"" + String(chat_id_) + "\",\"text\":\"" + text + "\"}";
    http.addHeader("Content-Type", "application/json");
    const int status = http.POST(payload);

    if (status >= kHttpOkFirst && status <= kHttpOkLast) {
        http.end();

        return true;
    }

    if (status > 0) {
        Serial
            .printf("[%lu] Send failed: code %d %s \n", millis(), status, http.getString().c_str());
    }
    if (status < 0) {
        Serial.printf(
            "[%lu] Send failed: code %d %s \n",
            millis(),
            status,
            HTTPClient::errorToString(status).c_str()
        );
    }

    http.end();
    return false;
}
