#include "gui/server/server_worker.h"

#include <vector>
#include <cmath>
#include <cstring>

#include "common/net.h"
#include "common/packet.h"
#include "common/timeutil.h"

#include <portaudio.h>
#include <opus/opus.h>

ServerWorker::ServerWorker(QObject* parent) : QObject(parent) {}
ServerWorker::~ServerWorker() { stop(); }

void ServerWorker::start(const QString& ip, int port, int micIndex) {
  if (running) return;
  running = true;
  emit runningChanged(true);
  emit statusChanged("Inicializando...");

  th = std::thread([=]() {
    if (!net_init()) { emit errorOccurred("net_init failed"); running=false; emit runningChanged(false); return; }

    UdpSocket sock;
    if (!udp_open(sock, 0)) { emit errorOccurred("udp_open failed"); net_shutdown(); running=false; emit runningChanged(false); return; }

    sockaddr_in target{};
    if (!udp_set_target(target, ip.toStdString(), (uint16_t)port)) {
      emit errorOccurred("IP destino inválida");
      udp_close(sock); net_shutdown(); running=false; emit runningChanged(false); return;
    }

    PaError pa = Pa_Initialize();
    if (pa != paNoError) { emit errorOccurred("Pa_Initialize"); udp_close(sock); net_shutdown(); running=false; emit runningChanged(false); return; }

    const int sampleRate = 48000, channels = 1, frameMs = 20;
    const int frameSize = sampleRate * frameMs / 1000; // 960

    PaStreamParameters inParams{};
    inParams.device = micIndex;
    inParams.channelCount = channels;
    inParams.sampleFormat = paInt16;
    inParams.suggestedLatency = Pa_GetDeviceInfo(micIndex)->defaultLowInputLatency;

    PaStream* stream = nullptr;
    pa = Pa_OpenStream(&stream, &inParams, nullptr, sampleRate, frameSize, paClipOff, nullptr, nullptr);
    if (pa != paNoError) {
      emit errorOccurred("Pa_OpenStream(input) falló");
      Pa_Terminate(); udp_close(sock); net_shutdown(); running=false; emit runningChanged(false); return;
    }

    pa = Pa_StartStream(stream);
    if (pa != paNoError) {
      emit errorOccurred("Pa_StartStream falló");
      Pa_CloseStream(stream); Pa_Terminate(); udp_close(sock); net_shutdown(); running=false; emit runningChanged(false); return;
    }

    int opusErr = 0;
    OpusEncoder* enc = opus_encoder_create(sampleRate, channels, OPUS_APPLICATION_VOIP, &opusErr);
    if (opusErr != OPUS_OK || !enc) {
      emit errorOccurred("opus_encoder_create falló");
      Pa_StopStream(stream); Pa_CloseStream(stream); Pa_Terminate(); udp_close(sock); net_shutdown(); running=false; emit runningChanged(false); return;
    }

    opus_encoder_ctl(enc, OPUS_SET_BITRATE(24000));
    opus_encoder_ctl(enc, OPUS_SET_COMPLEXITY(5));
    opus_encoder_ctl(enc, OPUS_SET_INBAND_FEC(1));
    opus_encoder_ctl(enc, OPUS_SET_PACKET_LOSS_PERC(5));

    std::vector<int16_t> pcm(frameSize);
    std::vector<uint8_t> udpBuf(MAX_UDP_PACKET);

    uint32_t seq = 0;
    emit statusChanged("Enviando audio...");

    while (running) {
      PaError r = Pa_ReadStream(stream, pcm.data(), frameSize);
      if (r != paNoError) continue;

      // RMS -> VU 0..100
      double sum = 0.0;
      for (int i = 0; i < frameSize; i++) {
        double v = pcm[i] / 32768.0;
        sum += v*v;
      }
      double rms = std::sqrt(sum / frameSize);
      int vu = (int)std::min(100.0, rms * 220.0);
      emit levelChanged(vu);

      uint8_t opusPayload[MAX_OPUS_PAYLOAD];
      int encoded = opus_encode(enc, (opus_int16*)pcm.data(), frameSize, opusPayload, MAX_OPUS_PAYLOAD);
      if (encoded < 0) continue;

      AudioPacketHeader hdr{};
      hdr.seq = seq++;
      hdr.timestamp_ms = now_ms();
      hdr.payload_len = (uint16_t)encoded;

      int totalLen = (int)sizeof(hdr) + encoded;
      std::memcpy(udpBuf.data(), &hdr, sizeof(hdr));
      std::memcpy(udpBuf.data() + sizeof(hdr), opusPayload, encoded);

      udp_sendto(sock, target, udpBuf.data(), totalLen);
    }

    emit statusChanged("Detenido.");
    emit levelChanged(0);

    opus_encoder_destroy(enc);
    Pa_StopStream(stream);
    Pa_CloseStream(stream);
    Pa_Terminate();
    udp_close(sock);
    net_shutdown();

    emit runningChanged(false);
  });
}

void ServerWorker::stop() {
  if (!running) return;
  running = false;
  if (th.joinable()) th.join();
}
