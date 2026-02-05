#pragma once
#include <QObject>
#include <QString>
#include <atomic>
#include <thread>

class ClientWorker : public QObject {
  Q_OBJECT
public:
  explicit ClientWorker(QObject* parent=nullptr);
  ~ClientWorker();

public slots:
  void start(int listenPort, int outDeviceIndex);
  void stop();

signals:
  void statusChanged(const QString& s);
  void errorOccurred(const QString& e);
  void levelChanged(int level); // 0..100
  void runningChanged(bool isRunning);

private:
  std::atomic<bool> running{false};
  std::thread th;
};
