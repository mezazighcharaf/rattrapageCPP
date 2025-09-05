#include <QApplication>
#include <QMessageBox>
#include "database.h"
#include "mainwindow.h"


int main(int argc, char *argv[]) {
  QApplication app(argc, argv);

  const QString service = "XE";
  const QString user    = "CHARAF1234";
  const QString pass    = "zedvsahri2";
  if (!Database::instance().open("XE", "CHARAF1234", "zedvsahri2")) {
      QMessageBox::critical(nullptr, "Connexion Oracle",
                            "Impossible d'ouvrir la base :\n" + Database::instance().lastError());
      return -1;
  }


  MainWindow w;
  w.show();
  return app.exec();
}
