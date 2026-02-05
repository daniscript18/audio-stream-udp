#pragma once
#include <cstdint>

#pragma pack(push, 1)
struct AudioPacketHeader {
  uint32_t seq;
  uint32_t timestamp_ms;
  uint16_t payload_len; // bytes
};
#pragma pack(pop)

// MTU-safe packet size for UDP
static constexpr int MAX_UDP_PACKET = 1200;
static constexpr int MAX_OPUS_PAYLOAD = MAX_UDP_PACKET - (int)sizeof(AudioPacketHeader);
