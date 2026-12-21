// Tests all classes and dialogs, used to measure the code coverage
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include <QApplication>
#include <QDir>
#include <QKeyEvent>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTimer>

#include "qmakewatchermenudialog.h"
#include "qtqmakewatchermaindialog.h"
#include "qtqmakewatchermenudialog.h"

namespace {

int n_errors = 0;

void check(const bool condition, const std::string& description)
{
  if (!condition)
  {
    std::cerr << "Test failed: " << description << '\n';
    ++n_errors;
  }
}

void test_menu_dialog()
{
  ribi::QmakeWatcherMenuDialog d;
  for (const std::string arg: {"--about", "--help", "--history", "--licence", "--version"})
  {
    check(d.Execute( {"QmakeWatcher", arg} ) == 0, "Command-line argument " + arg);
  }
  check(d.Execute( {"QmakeWatcher"} ) == 0, "Without arguments, show the help");
  check(d.Execute( {"QmakeWatcher", "-x"} ) == 1, "Unknown argument");
}

/// Close every modal dialog regularly, so that a modal dialog does not block the test
void close_modal_dialogs_regularly()
{
  QTimer * const timer = new QTimer(qApp);
  QObject::connect(timer, &QTimer::timeout, []()
    {
      if (QWidget * const w = QApplication::activeModalWidget()) { w->close(); }
    }
  );
  timer->start(200);
}

void press_key(QWidget& w, const Qt::Key key)
{
  QKeyEvent e(QEvent::KeyPress, key, Qt::NoModifier);
  QApplication::sendEvent(&w, &e);
}

void test_qt_main_dialog()
{
  // The dialog creates files in the current folder, so work in a temporary folder
  QTemporaryDir folder;
  const QString original_folder = QDir::currentPath();
  QDir::setCurrent(folder.path());

  ribi::QtQmakeWatcherMainDialog d;
  QPlainTextEdit * const pro = d.findChild<QPlainTextEdit*>("edit_pro");
  QPlainTextEdit * const diff = d.findChild<QPlainTextEdit*>("edit_diff");
  QPushButton * const button = d.findChild<QPushButton*>("button_qmake");
  // Without a Makefile, there is nothing to compare with
  button->click();
  check(diff->toPlainText().startsWith("Error"), "Without a Makefile, show an error");
  std::ofstream("Makefile") << "# A line that only the old Makefile has\n";
  // An invalid project file
  pro->setPlainText("error(This is an invalid project file)");
  button->click();
  check(diff->toPlainText().startsWith("Error"), "An invalid project file results in an error");
  // A valid project file, compared to the empty Makefile
  pro->setPlainText("SOURCES += main.cpp");
  button->click();
  check(!d.findChild<QPlainTextEdit*>("edit_makefile")->toPlainText().isEmpty(), "Show the Makefile");
  check(diff->toPlainText() != "No diff", "Show the difference with the previous Makefile");
  // The same project file again
  button->click();
  check(diff->toPlainText() == "No diff", "The same project file gives no difference");

  QDir::setCurrent(original_folder);
}

void test_qt_menu_dialog()
{
  ribi::QtQmakeWatcherMenuDialog d;
  d.show();
  d.findChild<QPushButton*>("button_about")->click();
  d.findChild<QPushButton*>("button_start")->click();
  press_key(d, Qt::Key_A);
  check(d.isVisible(), "Another key does not close the menu");
  press_key(d, Qt::Key_Escape);
  check(!d.isVisible(), "Escape closes the menu");
  d.show();
  d.findChild<QPushButton*>("button_quit")->click();
  check(!d.isVisible(), "Quit closes the menu");
}

} //~namespace

int main(int argc, char * argv[])
{
  test_menu_dialog();

  QApplication app(argc, argv);
  close_modal_dialogs_regularly();
  test_qt_main_dialog();
  test_qt_menu_dialog();

  if (n_errors != 0)
  {
    std::cerr << n_errors << " test(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "All tests passed\n";
  return EXIT_SUCCESS;
}
