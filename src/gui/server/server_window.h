#pragma once
#include <QWidget>

class QComboBox;
class QLineEdit;
class QPushButton;
class QLabel;
class QProgressBar;
class ServerWorker;

class ServerWindow : public QWidget {
  Q_OBJECT
public:
  explicit ServerWindow(QWidget* parent=nullptr);
  ~ServerWindow();

private:
  void refreshDevices();

  QComboBox* micCombo{};
  QLineEdit* ipEdit{};
  QLineEdit* portEdit{};
  QPushButton* refreshBtn{};
  QPushButton* startStopBtn{};
  QLabel* statusLbl{};
  QProgressBar* vuBar{};
  ServerWorker* worker{};
};
