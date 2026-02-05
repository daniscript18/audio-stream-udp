#include "gui/client/client_window.h"
#include "gui/client/client_worker.h"
#include "gui/common/audio_devices.h"

#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QProgressBar>
#include <QVBoxLayout>
#include <QHBoxLayout>

ClientWindow::ClientWindow(QWidget* parent) : QWidget(parent) {
  setWindowTitle("Audio Stream - CLIENT");

  outCombo = new QComboBox(this);
  portEdit = new QLineEdit("5000", this);
  refreshBtn = new QPushButton("Refrescar", this);
  startStopBtn = new QPushButton("Start", this);
  statusLbl = new QLabel("Listo.", this);
  vuBar = new QProgressBar(this);
  vuBar->setRange(0, 100);

  auto row1 = new QHBoxLayout();
  row1->addWidget(new QLabel("Salida:", this));
  row1->addWidget(outCombo);
  row1->addWidget(refreshBtn);

  auto row2 = new QHBoxLayout();
  row2->addWidget(new QLabel("Puerto UDP:", this));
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

  worker = new ClientWorker(this);

  refreshDevices();

  connect(refreshBtn, &QPushButton::clicked, this, &ClientWindow::refreshDevices);

  connect(startStopBtn, &QPushButton::clicked, this, [=]() {
    if (startStopBtn->text() == "Start") {
      const int port = portEdit->text().toInt();
      const int outIndex = outCombo->currentData().toInt();
      worker->start(port, outIndex);
    } else {
      worker->stop();
    }
  });

  connect(worker, &ClientWorker::statusChanged, this, [=](const QString& s) { statusLbl->setText(s); });
  connect(worker, &ClientWorker::errorOccurred, this, [=](const QString& e) { statusLbl->setText("ERROR: " + e); });
  connect(worker, &ClientWorker::levelChanged, this, [=](int v) { vuBar->setValue(v); });
  connect(worker, &ClientWorker::runningChanged, this, [=](bool r) { startStopBtn->setText(r ? "Stop" : "Start"); });
}

ClientWindow::~ClientWindow() {
  worker->stop();
}

void ClientWindow::refreshDevices() {
  outCombo->clear();
  auto devs = list_output_devices();
  for (auto& d : devs) {
    outCombo->addItem(d.name, d.index);
  }
  if (outCombo->count() == 0) {
    outCombo->addItem("No output devices", -1);
  }
}
