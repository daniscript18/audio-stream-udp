#include <QApplication>
#include "gui/server/server_window.h"

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  ServerWindow w;
  w.resize(560, 240);
  w.show();
  return app.exec();
}
