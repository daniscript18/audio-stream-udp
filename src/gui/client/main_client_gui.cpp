#include <QApplication>
#include "gui/client/client_window.h"
#include <algorithm>

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  ClientWindow w;
  w.resize(620, 240);
  w.show();
  return app.exec();
}
