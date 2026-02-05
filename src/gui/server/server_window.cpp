#include "gui/server/server_window.h"
#include "gui/server/server_worker.h"
#include "gui/common/audio_devices.h"

#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QProgressBar>
#include <QVBoxLayout>
#include <QHBoxLayout>

ServerWindow::ServerWindow(QWidget* parent) : QWidget(parent) {
  setWindowTitle("Audio Stream - SERVER");

  micCombo = new QComboBox(this);
  ipEdit = new QLineEdit("192.168.1.50", this);
  portEdit = new QLineEdit("5000", this);
  refreshBtn = new QPushButton("Refrescar", this);
  startStopBtn = new QPushButton("Start", this);
  statusLbl = new QLabel("Listo.", this);
  vuBar = new QProgressBar(this);
  vuBar->setRange(0, 100);

  auto row1 = new QHBoxLayout();
  row1->addWidget(new QLabel("Mic:", this));
  row1->addWidget(micCombo);
  row1->addWidget(refreshBtn);

  auto row2 = new QHBoxLayout();
  row2->addWidget(new QLabel("IP destino:", this));
  row2->addWidget(ipEdit);
  row2->addWidget(new QLabel("Puerto:", this));
  row2->addWidget(portEdit);

  auto row3 = new QHBoxLayout();
  row3->addWidget(startStopBtn);

  auto layout = new QVBoxLayout(this);
  layout->addLayout(row1);
  layout->addLayout(row2);
  layout->addLayout(row3);
  layout->addWidget(new QLabel("Nivel:", this));
  layout->addWidget(vuBar);
  layout->addWidget(statusLbl);
  setLayout(layout);

  worker = new ServerWorker(this);

  refreshDevices();

  connect(refreshBtn, &QPushButton::clicked, this, &ServerWindow::refreshDevices);

  connect(startStopBtn, &QPushButton::clicked, this, [=]() {
    if (startStopBtn->text() == "Start") {
      const QString ip = ipEdit->text().trimmed();
      const int port = portEdit->text().toInt();
      const int micIndex = micCombo->currentData().toInt();

      worker->start(ip, port, micIndex);
    } else {
      worker->stop();
    }
  });

  connect(worker, &ServerWorker::statusChanged, this, [=](const QString& s) { statusLbl->setText(s); });
  connect(worker, &ServerWorker::errorOccurred, this, [=](const QString& e) { statusLbl->setText("ERROR: " + e); });
  connect(worker, &ServerWorker::levelChanged, this, [=](int v) { vuBar->setValue(v); });
  connect(worker, &ServerWorker::runningChanged, this, [=](bool r) { startStopBtn->setText(r ? "Stop" : "Start"); });
}

ServerWindow::~ServerWindow() {
  worker->stop();
}

void ServerWindow::refreshDevices() {
  micCombo->clear();
  auto devs = list_input_devices();
  for (auto& d : devs) {
    micCombo->addItem(d.name, d.index);
  }
  if (micCombo->count() == 0) {
    micCombo->addItem("No input devices", -1);
  }
}
