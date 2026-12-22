#ifndef DALIMQTT_INPUT_EVENT_DECODER_HXX
#define DALIMQTT_INPUT_EVENT_DECODER_HXX

#include <cstdint>
#include <optional>

namespace daliMQTT {

struct InputEvent {
    const char* address_type;
    const char* scheme;
    uint8_t address;
    std::optional<uint8_t> instance_number;
    std::optional<uint8_t> instance_type;
    uint16_t event_info;
};

// IEC 62386-103: bit 16 (0=event, 1=command), source bits 23:10,
// 10-bit event information in bits 9:0. Power cycle/reserved sources
// (bits 23,22,15 all set) are not instance events.
constexpr std::optional<InputEvent> decodeInputEvent(uint32_t frame) {
    if (frame > 0xFFFFFFu || (frame & 0x010000u)) return std::nullopt;
    const auto source = static_cast<uint8_t>((frame >> 17) & 0x1Fu);
    const auto instance = static_cast<uint8_t>((frame >> 10) & 0x1Fu);
    const auto info = static_cast<uint16_t>(frame & 0x3FFu);
    const bool number = (frame & 0x008000u) != 0;
    if (!(frame & 0x800000u)) {
        const auto address = static_cast<uint8_t>((frame >> 17) & 0x3Fu);
        if (number) return InputEvent{"short", "device_instance", address, instance, std::nullopt, info};
        return InputEvent{"short", "device", address, std::nullopt, instance, info};
    }
    if (!(frame & 0x400000u)) {
        if (number) return InputEvent{"instance", "instance", source, instance, source, info};
        return InputEvent{"group", "device_group", source, std::nullopt, instance, info};
    }
    if (!number) return InputEvent{"instance_group", "instance_group", source, std::nullopt, instance, info};
    return std::nullopt;
}

// DaliDriver stores the last partial byte right-aligned.
// Only call with 3..32 bits; this is for diagnostic frames, not commands.
constexpr uint32_t packSniffedBits(const uint8_t* bytes, uint8_t length) {
    if (length < 3 || length > 32) return 0;
    uint32_t data = 0;
    for (uint8_t remaining = length, i = 0; remaining > 0; ++i) {
        const uint8_t width = remaining > 8 ? 8 : remaining;
        const uint32_t mask = (1u << width) - 1u;
        data = (data << width) | (bytes[i] & mask);
        remaining -= width;
    }
    return data;
}

} // namespace daliMQTT
#endif
