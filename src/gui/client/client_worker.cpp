#include "gui/client/client_worker.h"

#include <vector>
#include <cmath>
#include <cstring>

#include "common/net.h"
#include "common/packet.h"

#include <portaudio.h>
#include <opus/opus.h>

ClientWorker::ClientWorker(QObject* parent) : QObject(parent) {}
ClientWorker::~ClientWorker() { stop(); }

void ClientWorker::start(int listenPort, int outDeviceIndex) {
  if (running) return;
  running = true;
  emit runningChanged(true);
  emit statusChanged("Inicializando...");

  th = std::thread([=]() {
    if (!net_init()) { emit errorOccurred("net_init failed"); running=false; emit runningChanged(false); return; }

    UdpSocket sock;
    if (!udp_open(sock, (uint16_t)listenPort)) {
      emit errorOccurred("udp_open failed (puerto en uso?)");
      net_shutdown(); running=false; emit runningChanged(false); return;
    }

    PaError pa = Pa_Initialize();
    if (pa != paNoError) { emit errorOccurred("Pa_Initialize"); udp_close(sock); net_shutdown(); running=false; emit runningChanged(false); return; }

    const int sampleRate = 48000, channels = 1, frameMs = 20;
    const int frameSize = sampleRate * frameMs / 1000; // 960

    PaStreamParameters outParams{};
    outParams.device = outDeviceIndex;
    outParams.channelCount = channels;
    outParams.sampleFormat = paInt16;
    outParams.suggestedLatency = Pa_GetDeviceInfo(outDeviceIndex)->defaultLowOutputLatency;

    PaStream* stream = nullptr;
    pa = Pa_OpenStream(&stream, nullptr, &outParams, sampleRate, frameSize, paClipOff, nullptr, nullptr);
    if (pa != paNoError) {
      emit errorOccurred("Pa_OpenStream(output) falló");
      Pa_Terminate(); udp_close(sock); net_shutdown(); running=false; emit runningChanged(false); return;
    }

    pa = Pa_StartStream(stream);
    if (pa != paNoError) {
      emit errorOccurred("Pa_StartStream falló");
      Pa_CloseStream(stream); Pa_Terminate(); udp_close(sock); net_shutdown(); running=false; emit runningChanged(false); return;
    }

    int opusErr = 0;
    OpusDecoder* dec = opus_decoder_create(sampleRate, channels, &opusErr);
    if (opusErr != OPUS_OK || !dec) {
      emit errorOccurred("opus_decoder_create falló");
      Pa_StopStream(stream); Pa_CloseStream(stream); Pa_Terminate(); udp_close(sock); net_shutdown(); running=false; emit runningChanged(false); return;
    }

    std::vector<uint8_t> udpBuf(MAX_UDP_PACKET);
    std::vector<int16_t> pcm(frameSize);

    emit statusChanged(QString("Escuchando UDP %1...").arg(listenPort));

    while (running) {
      sockaddr_in from{};
      int n = udp_recvfrom(sock, udpBuf.data(), (int)udpBuf.size(), from);
      if (n <= (int)sizeof(AudioPacketHeader)) continue;

      AudioPacketHeader hdr{};
      std::memcpy(&hdr, udpBuf.data(), sizeof(hdr));

      int payloadLen = (int)hdr.payload_len;
      if ((int)sizeof(hdr) + payloadLen > n) continue;
      if (payloadLen <= 0 || payloadLen > MAX_OPUS_PAYLOAD) continue;

      uint8_t* payload = udpBuf.data() + sizeof(hdr);
      int decoded = opus_decode(dec, payload, payloadLen, (opus_int16*)pcm.data(), frameSize, 0);
      if (decoded < 0) continue;

      // VU simple
      double sum = 0.0;
      for (int i = 0; i < decoded; i++) {
        double v = pcm[i] / 32768.0;
        sum += v*v;
      }
      double rms = std::sqrt(sum / std::max(1, decoded));
      int vu = (int)std::min(100.0, rms * 220.0);
      emit levelChanged(vu);

      Pa_WriteStream(stream, pcm.data(), decoded);
    }

    emit statusChanged("Detenido.");
    emit levelChanged(0);

    opus_decoder_destroy(dec);
    Pa_StopStream(stream);
    Pa_CloseStream(stream);
    Pa_Terminate();
    udp_close(sock);
    net_shutdown();

    emit runningChanged(false);
  });
}

void ClientWorker::stop() {
  if (!running) return;
  running = false;
  if (th.joinable()) th.join();
}
