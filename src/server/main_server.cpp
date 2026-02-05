#include <iostream>
#include <vector>
#include <cstring>
#include <cstdint>

#include "common/net.h"
#include "common/packet.h"
#include "common/timeutil.h"

#include <portaudio.h>
#include <opus/opus.h>

static void list_input_devices() {
  int count = Pa_GetDeviceCount();
  std::cout << "\n[Input devices]\n";
  for (int i = 0; i < count; i++) {
    const PaDeviceInfo* info = Pa_GetDeviceInfo(i);
    if (info && info->maxInputChannels > 0) {
      std::cout << "  [" << i << "] " << info->name << "\n";
    }
  }
}

int main(int argc, char** argv) {
  std::string dstIp  = (argc >= 2) ? argv[1] : "192.168.1.50";
  uint16_t dstPort   = (argc >= 3) ? (uint16_t)std::stoi(argv[2]) : 5000;
  int micIndex       = (argc >= 4) ? std::stoi(argv[3]) : -1;

  // Network
  if (!net_init()) {
    std::cerr << "ERROR: net_init failed\n";
    return 1;
  }

  UdpSocket sock;
  if (!udp_open(sock, 0)) {
    std::cerr << "ERROR: udp_open failed\n";
    return 1;
  }

  sockaddr_in target{};
  if (!udp_set_target(target, dstIp, dstPort)) {
    std::cerr << "ERROR: invalid destination IP\n";
    return 1;
  }

  // PortAudio
  PaError pa = Pa_Initialize();
  if (pa != paNoError) {
    std::cerr << "ERROR: Pa_Initialize\n";
    return 1;
  }

  const int sampleRate = 48000;
  const int channels = 1;
  const int frameMs = 20;
  const int frameSize = sampleRate * frameMs / 1000; // 960
  const PaSampleFormat fmt = paInt16;

  if (micIndex < 0) {
    list_input_devices();
    micIndex = Pa_GetDefaultInputDevice();
    std::cout << "\nUsing default input device index: " << micIndex << "\n";
  }

  if (micIndex < 0 || micIndex >= Pa_GetDeviceCount()) {
    std::cerr << "ERROR: invalid micIndex\n";
    return 1;
  }

  PaStreamParameters inParams{};
  inParams.device = micIndex;
  inParams.channelCount = channels;
  inParams.sampleFormat = fmt;
  inParams.suggestedLatency = Pa_GetDeviceInfo(micIndex)->defaultLowInputLatency;

  PaStream* stream = nullptr;
  pa = Pa_OpenStream(&stream, &inParams, nullptr, sampleRate, frameSize, paClipOff, nullptr, nullptr);
  if (pa != paNoError) {
    std::cerr << "ERROR: Pa_OpenStream input\n";
    return 1;
  }

  pa = Pa_StartStream(stream);
  if (pa != paNoError) {
    std::cerr << "ERROR: Pa_StartStream\n";
    return 1;
  }

  // Opus encoder
  int opusErr = 0;
  OpusEncoder* enc = opus_encoder_create(sampleRate, channels, OPUS_APPLICATION_VOIP, &opusErr);
  if (opusErr != OPUS_OK || !enc) {
    std::cerr << "ERROR: opus_encoder_create\n";
    return 1;
  }

  // Low-latency voice tuning
  opus_encoder_ctl(enc, OPUS_SET_BITRATE(24000));      // 24kbps voice
  opus_encoder_ctl(enc, OPUS_SET_COMPLEXITY(5));
  opus_encoder_ctl(enc, OPUS_SET_INBAND_FEC(1));
  opus_encoder_ctl(enc, OPUS_SET_PACKET_LOSS_PERC(5));

  std::vector<int16_t> pcm(frameSize * channels);
  std::vector<uint8_t> udpBuf(MAX_UDP_PACKET);

  uint32_t seq = 0;

  std::cout << "\nSERVER streaming to " << dstIp << ":" << dstPort << "\n";
  std::cout << "SampleRate=" << sampleRate << " Frame=" << frameMs << "ms (" << frameSize << " samples)\n";
  std::cout << "Press Ctrl+C to stop.\n\n";

  while (true) {
    pa = Pa_ReadStream(stream, pcm.data(), frameSize);
    if (pa != paNoError) {
      std::cerr << "WARN: Pa_ReadStream (" << pa << ")\n";
      continue;
    }

    uint8_t opusPayload[MAX_OPUS_PAYLOAD];
    int encoded = opus_encode(enc, (opus_int16*)pcm.data(), frameSize, opusPayload, MAX_OPUS_PAYLOAD);
    if (encoded < 0) {
      std::cerr << "WARN: opus_encode (" << encoded << ")\n";
      continue;
    }

    AudioPacketHeader hdr{};
    hdr.seq = seq++;
    hdr.timestamp_ms = now_ms();
    hdr.payload_len = (uint16_t)encoded;

    const int totalLen = (int)sizeof(AudioPacketHeader) + encoded;
    if (totalLen > MAX_UDP_PACKET) continue;

    std::memcpy(udpBuf.data(), &hdr, sizeof(hdr));
    std::memcpy(udpBuf.data() + sizeof(hdr), opusPayload, encoded);

    int sent = udp_sendto(sock, target, udpBuf.data(), totalLen);
    if (sent == SOCKET_ERROR) {
      // LAN hiccup, keep going
    }
  }

  // Cleanup (not reached normally)
  opus_encoder_destroy(enc);
  Pa_StopStream(stream);
  Pa_CloseStream(stream);
  Pa_Terminate();
  udp_close(sock);
  net_shutdown();
  return 0;
}
