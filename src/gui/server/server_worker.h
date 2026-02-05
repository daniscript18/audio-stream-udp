#pragma once
#include <QObject>
#include <QString>
#include <atomic>
#include <thread>

class ServerWorker : public QObject {
  Q_OBJECT
public:
  explicit ServerWorker(QObject* parent=nullptr);
  ~ServerWorker();

public slots:
  void start(const QString& ip, int port, int micIndex);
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
