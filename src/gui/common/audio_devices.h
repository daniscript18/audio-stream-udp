#pragma once
#include <QString>
#include <QVector>

struct AudioDeviceItem {
  int index = -1;
  QString name;
};

QVector<AudioDeviceItem> list_input_devices();
QVector<AudioDeviceItem> list_output_devices();
