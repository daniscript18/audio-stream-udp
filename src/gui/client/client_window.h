#pragma once
#include <QWidget>

class QComboBox;
class QLineEdit;
class QPushButton;
class QLabel;
class QProgressBar;
class ClientWorker;

class ClientWindow : public QWidget {
  Q_OBJECT
public:
  explicit ClientWindow(QWidget* parent=nullptr);
  ~ClientWindow();

private:
  void refreshDevices();

  QComboBox* outCombo{};
  QLineEdit* portEdit{};
  QPushButton* refreshBtn{};
  QPushButton* startStopBtn{};
  QLabel* statusLbl{};
  QProgressBar* vuBar{};
  ClientWorker* worker{};
};
