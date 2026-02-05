#include "gui/common/audio_devices.h"
#include <portaudio.h>

static QVector<AudioDeviceItem> list_devices(bool input) {
  QVector<AudioDeviceItem> out;

  Pa_Initialize();
  int count = Pa_GetDeviceCount();
  for (int i = 0; i < count; i++) {
    const PaDeviceInfo* info = Pa_GetDeviceInfo(i);
    if (!info) continue;
    if (input && info->maxInputChannels <= 0) continue;
    if (!input && info->maxOutputChannels <= 0) continue;

    AudioDeviceItem item;
    item.index = i;
    item.name = QString("[%1] %2").arg(i).arg(info->name);
    out.push_back(item);
  }
  Pa_Terminate();

  return out;
}

QVector<AudioDeviceItem> list_input_devices() { return list_devices(true); }
QVector<AudioDeviceItem> list_output_devices(){ return list_devices(false); }
