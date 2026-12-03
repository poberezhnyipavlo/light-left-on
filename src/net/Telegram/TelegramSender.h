#pragma once

#include <cstdint>

class TelegramSender {
public:
    TelegramSender(
        const char* bot_token,
        const char* chat_id,
        uint32_t handshake_timeout_s,
        int32_t connect_timeout_ms,
        uint16_t read_timeout_ms
    );

    [[nodiscard]] bool send(const char* text) const;

private:
    const char* bot_token_;
    const char* chat_id_;
    uint32_t handshake_timeout_s_;
    int32_t connect_timeout_ms_;
    uint16_t read_timeout_ms_;

    static constexpr char kBaseUrl[] = "https://api.telegram.org/bot";
};
