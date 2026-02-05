#include <iostream>
#include <vector>
#include <cstring>
#include <cstdint>

#include "common/net.h"
#include "common/packet.h"

#include <portaudio.h>
#include <opus/opus.h>

static void list_output_devices() {
  int count = Pa_GetDeviceCount();
  std::cout << "\n[Output devices]\n";
  for (int i = 0; i < count; i++) {
    const PaDeviceInfo* info = Pa_GetDeviceInfo(i);
    if (info && info->maxOutputChannels > 0) {
      std::cout << "  [" << i << "] " << info->name << "\n";
    }
  }
}

int main(int argc, char** argv) {
  uint16_t listenPort = (argc >= 2) ? (uint16_t)std::stoi(argv[1]) : 5000;
  int outIndex        = (argc >= 3) ? std::stoi(argv[2]) : -1;

  // Network
  if (!net_init()) {
    std::cerr << "ERROR: net_init failed\n";
    return 1;
  }

  UdpSocket sock;
  if (!udp_open(sock, listenPort)) {
    std::cerr << "ERROR: udp_open failed\n";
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

  if (outIndex < 0) {
    list_output_devices();
    outIndex = Pa_GetDefaultOutputDevice();
    std::cout << "\nUsing default output device index: " << outIndex << "\n";
    std::cout << "TIP: pick VB-Cable output device (often named 'CABLE Input') for mic-virtual workflow.\n";
  }

  if (outIndex < 0 || outIndex >= Pa_GetDeviceCount()) {
    std::cerr << "ERROR: invalid outIndex\n";
    return 1;
  }

  PaStreamParameters outParams{};
  outParams.device = outIndex;
  outParams.channelCount = channels;
  outParams.sampleFormat = fmt;
  outParams.suggestedLatency = Pa_GetDeviceInfo(outIndex)->defaultLowOutputLatency;

  PaStream* stream = nullptr;
  pa = Pa_OpenStream(&stream, nullptr, &outParams, sampleRate, frameSize, paClipOff, nullptr, nullptr);
  if (pa != paNoError) {
    std::cerr << "ERROR: Pa_OpenStream output\n";
    return 1;
  }

  pa = Pa_StartStream(stream);
  if (pa != paNoError) {
    std::cerr << "ERROR: Pa_StartStream\n";
    return 1;
  }

  // Opus decoder
  int opusErr = 0;
  OpusDecoder* dec = opus_decoder_create(sampleRate, channels, &opusErr);
  if (opusErr != OPUS_OK || !dec) {
    std::cerr << "ERROR: opus_decoder_create\n";
    return 1;
  }

  std::vector<uint8_t> udpBuf(MAX_UDP_PACKET);
  std::vector<int16_t> pcm(frameSize * channels);

  uint32_t lastSeq = 0;
  bool hasSeq = false;

  std::cout << "\nCLIENT listening UDP on port " << listenPort << "\n";
  std::cout << "SampleRate=" << sampleRate << " Frame=" << frameMs << "ms (" << frameSize << " samples)\n";
  std::cout << "Press Ctrl+C to stop.\n\n";

  while (true) {
    sockaddr_in from{};
    int n = udp_recvfrom(sock, udpBuf.data(), (int)udpBuf.size(), from);
    if (n <= (int)sizeof(AudioPacketHeader)) continue;

    AudioPacketHeader hdr{};
    std::memcpy(&hdr, udpBuf.data(), sizeof(hdr));

    const int payloadLen = (int)hdr.payload_len;
    if ((int)sizeof(AudioPacketHeader) + payloadLen > n) continue;
    if (payloadLen <= 0 || payloadLen > MAX_OPUS_PAYLOAD) continue;

    if (hasSeq) {
      if (hdr.seq != lastSeq + 1) {
        // Paquetes perdidos o fuera de orden (MVP: solo reporta)
        // En producción: jitter buffer y reordenamiento
        // std::cerr << "WARN: seq jump " << lastSeq << " -> " << hdr.seq << "\n";
      }
    }
    lastSeq = hdr.seq;
    hasSeq = true;

    uint8_t* payload = udpBuf.data() + sizeof(AudioPacketHeader);

    int decoded = opus_decode(dec, payload, payloadLen, (opus_int16*)pcm.data(), frameSize, 0);
    if (decoded < 0) continue;

    pa = Pa_WriteStream(stream, pcm.data(), decoded);
    if (pa != paNoError) {
      // Underflow/overflow (MVP: ignore)
    }
  }

  // Cleanup (not reached normally)
  opus_decoder_destroy(dec);
  Pa_StopStream(stream);
  Pa_CloseStream(stream);
  Pa_Terminate();
  udp_close(sock);
  net_shutdown();
  return 0;
}
