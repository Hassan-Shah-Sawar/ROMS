#include <QApplication>
#include <QMessageBox>
#include <QStyleFactory>
#include <QDir>

#include "database/DatabaseManager.h"
#include "ui/LoginDialog.h"
#include "ui/MainWindow.h"
#include "ui/StyleSheet.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QCoreApplication::addLibraryPath(QCoreApplication::applicationDirPath());
    QCoreApplication::addLibraryPath(QCoreApplication::applicationDirPath() + "/plugins");

    app.setApplicationName("ROMS");
    app.setOrganizationName("ROMS");
    app.setQuitOnLastWindowClosed(true);

    // Use Fusion engine so custom QSS styling renders cleanly and uniformly
    app.setStyle(QStyleFactory::create("Fusion"));
    app.setWindowIcon(AppTheme::createAppIcon());
    app.setStyleSheet(AppTheme::appStyleSheet());

    const QString dbPath = QCoreApplication::applicationDirPath() + "/roms_data.db";
    if (!DatabaseManager::instance().initialize(dbPath)) {
        QMessageBox::critical(
            nullptr,
            "Startup Error",
            QString("Failed to initialize database at:\n%1").arg(dbPath)
        );
        return 1;
    }

    // Login / Logout Session Loop
    while (true) {
        LoginDialog loginDlg;
        if (loginDlg.exec() != QDialog::Accepted) {
            break;
        }

        MainWindow mainWin(loginDlg.authenticatedUser());
        mainWin.showMaximized();
        app.exec();

        if (!mainWin.wasLoggedOut()) {
            break;
        }
    }

    return 0;
}