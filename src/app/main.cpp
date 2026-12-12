#include "../accounts/profilemanager.h"
#include "../core/configfolder.h"
#include "../core/logbuffer.h"
#include "../core/logging.h"
#include "d2rloaderconfig.h"
#include "gameinfo.h"
#include "gamemanager.h"
#include <KAboutData>
#include <KIconTheme>
#include <KLocalizedQmlContext>
#include <KLocalizedString>
#include <QApplication>
#include <QCommandLineParser>
#include <QDataStream>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QLocalServer>
#include <QLocalSocket>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStandardPaths>
#include <QWindow>
#include <QtQml>
#include <kaboutdata.h>
#include <qhashfunctions.h>
#include <qlogging.h>
#include <qobject.h>
#include <qstylefactory.h>

#ifdef Q_OS_WIN
#include "../core/updatechecker.h"
#include <shobjidl.h>
#endif

namespace
{
/**
 * Where the D2RLoader that is running takes the requests of later ones: the
 * accounts and launch sequences they were started with, or to show its window.
 */
QString instanceSocket()
{
#ifdef Q_OS_WIN
    return QStringLiteral("com.someblocks.d2rloader");
#else
    QString directory = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    // The rest of the runtime directory is private to each instance of a Flatpak.
    if (QFileInfo::exists(QStringLiteral("/.flatpak-info"))) {
        directory += QStringLiteral("/app/com.someblocks.d2rloader");
    }
    return directory + QStringLiteral("/d2rloader.sock");
#endif
}

/**
 * What the D2RLoader that is running answers before it hangs up. Up to 2.0.1
 * it answers nothing, and takes accounts and launch sequences only.
 */
const QByteArray RequestTaken = QByteArrayLiteral("taken");

bool isInstanceRunning()
{
    QLocalSocket probe;
    probe.connectToServer(instanceSocket());
    return probe.waitForConnected(1000);
}

/**
 * Hands \a accounts and \a sequences to the D2RLoader that is running, which
 * shows its window when there are none of either. Returns false when no
 * D2RLoader did what was asked.
 */
bool forwardToRunningInstance(const QStringList &accounts, const QStringList &sequences)
{
    QLocalSocket socket;
    socket.connectToServer(instanceSocket());
    if (!socket.waitForConnected(1000)) {
        return false;
    }
#ifdef Q_OS_WIN
    // Windows only lets another process raise its window when the one in the foreground allows it.
    AllowSetForegroundWindow(ASFW_ANY);
#endif

    QDataStream stream(&socket);
    // A Wayland compositor gives the focus to a window that shows the token of the launch asking for it.
    stream << accounts << sequences << qgetenv("XDG_ACTIVATION_TOKEN");
    if (!socket.waitForBytesWritten(1000)) {
        return false;
    }
    // The running instance answers once it has taken the request, and hangs up.
    const bool answered = socket.bytesAvailable() > 0 || socket.waitForReadyRead(5000);
    const bool hungUp = socket.state() == QLocalSocket::UnconnectedState || socket.waitForDisconnected(5000);
    const bool isLaunch = !accounts.isEmpty() || !sequences.isEmpty();
    return answered || (isLaunch && hungUp);
}

void showWindow(QWindow *window, const QByteArray &activationToken)
{
    // Qt shows the token to the compositor with the next activation.
    if (!activationToken.isEmpty()) {
        qputenv("XDG_ACTIVATION_TOKEN", activationToken);
    }
    // a window hidden while minimized would come back minimized with show()
    if (!window->isVisible() || window->windowStates().testFlag(Qt::WindowMinimized)) {
        window->showNormal();
    }
    window->raise();
    window->requestActivate();
}

void listenForRequests(QLocalServer *server, GameManager *manager, QWindow *window)
{
    // Listening replaces the socket of a D2RLoader that is running, so that one is asked first.
    if (isInstanceRunning()) {
        qCInfo(LOG_APP) << "Another D2RLoader is running and keeps taking the requests of later ones";
        return;
    }

    // left behind by a D2RLoader that did not exit cleanly
    QLocalServer::removeServer(instanceSocket());
    server->setSocketOptions(QLocalServer::UserAccessOption);
    if (!server->listen(instanceSocket())) {
        qCWarning(LOG_APP) << "Cannot take requests from later D2RLoaders:" << server->errorString();
        return;
    }

    QObject::connect(server, &QLocalServer::newConnection, manager, [server, manager, window] {
        while (QLocalSocket *socket = server->nextPendingConnection()) {
            QObject::connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
            QObject::connect(socket, &QLocalSocket::readyRead, manager, [socket, manager, window] {
                QDataStream stream(socket);
                QStringList accounts;
                QStringList sequences;
                stream.startTransaction();
                stream >> accounts >> sequences;
                if (!stream.commitTransaction()) {
                    return;
                }
                // A D2RLoader up to 2.0.1 sends no more than that.
                QByteArray activationToken;
                stream >> activationToken;

                if (accounts.isEmpty() && sequences.isEmpty()) {
                    qCInfo(LOG_APP) << "Another D2RLoader was started, showing the window of this one instead";
                    if (activationToken.isEmpty()) {
                        qCDebug(LOG_APP) << "It passed no activation token on, so the window may not be given the focus";
                    }
                    showWindow(window, activationToken);
                } else {
                    qCInfo(LOG_APP) << "Another D2RLoader asked to start the accounts" << accounts << "and the launch sequences" << sequences;
                    manager->startByName(accounts, sequences);
                }
                socket->write(RequestTaken);
                socket->disconnectFromServer();
            });
        }
    });
}

#ifdef Q_OS_WIN
// The installer puts this AppUserModelID on its Start Menu shortcut, which is
// what makes Windows show the app's name and icon for the process in toasts
// and the taskbar. Without such a shortcut, as with the portable zip, Windows
// would label toasts with the raw ID instead of the executable's description,
// so only an installed copy takes the ID.
void setAppUserModelId()
{
    if (!UpdateChecker::runsFromInstalledCopy()) {
        return;
    }
    qCInfo(LOG_APP) << "Running from the installed location, taking its AppUserModelID";
    SetCurrentProcessExplicitAppUserModelID(L"someblocks.D2RLoader");
}
#endif
}

int main(int argc, char *argv[])
{
    KIconTheme::initTheme();
    QApplication app(argc, argv);
    // Closing the settings window while the main one is hidden in the tray
    // must not quit; Main.qml decides what closing the main window does.
    QApplication::setQuitOnLastWindowClosed(false);
    KLocalizedString::setApplicationDomain("com.someblocks.d2rloader");
    QApplication::setOrganizationName(QStringLiteral("someblocks"));
    QApplication::setOrganizationDomain(QStringLiteral("someblocks.com"));
    QApplication::setApplicationName(QStringLiteral("D2RLoader"));
    QApplication::setDesktopFileName(QStringLiteral("com.someblocks.d2rloader"));
    LogBuffer::install();

    qCInfo(LOG_APP) << "D2RLoader started" << APP_VERSION;
#ifdef Q_OS_WIN
    setAppUserModelId();
#endif

    QApplication::setStyle(QStringLiteral("breeze"));
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    }
    QApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("com.someblocks.d2rloader")));

    KAboutData aboutData(QStringLiteral("d2rloader"),
                         i18nc("@title", "D2RLoader"),
                         QStringLiteral(APP_VERSION),
                         i18n("A Diablo 2 Resurrected Loader"),
                         KAboutLicense::MIT);

    aboutData.addAuthor(i18nc("@info:credit", "Peter Justin"),
                        i18nc("@info:credit", "Lead Developer"),
                        QStringLiteral("peter.justin@outlook.com"),
                        QStringLiteral("https://peterjustin.com"));
    aboutData.addCredit(QStringLiteral("Lorc"),
                        i18nc("@info:credit", "Application icon based on \"Diablo skull\" from game-icons.net, licensed under CC BY 3.0"),
                        QString(),
                        QStringLiteral("https://game-icons.net/1x1/lorc/diablo-skull.html"));
    aboutData.addCredit(QStringLiteral("d2emu.com"),
                        i18nc("@info:credit", "Terror Zone and Diablo Clone data"),
                        QString(),
                        QStringLiteral("https://d2emu.com"));

    aboutData.setHomepage(QStringLiteral("https://github.com/sh4nks/d2rloader"));
    aboutData.setBugAddress("https://github.com/sh4nks/d2rloader/issues");
    aboutData.setCopyrightStatement(QStringLiteral("Copyright (c) 2025 - 2026 Peter Justin"));
    aboutData.setOrganizationDomain("someblocks.com");
    aboutData.setDesktopFileName(QStringLiteral("com.someblocks.d2rloader"));
    KAboutData::setApplicationData(aboutData);

    QCommandLineParser parser;
    aboutData.setupCommandLine(&parser);
    const QCommandLineOption debugOption(QStringLiteral("debug"), i18n("Show a Debug menu with actions that simulate notifications."));
    parser.addOption(debugOption);
    const QCommandLineOption launchOption(QStringLiteral("launch"),
                                          i18n("Start the game of this account. Can be given more than once."),
                                          i18nc("@info:shell value of the launch option", "account"));
    parser.addOption(launchOption);
    const QCommandLineOption sequenceOption(QStringLiteral("sequence"),
                                            i18n("Start the accounts of this launch sequence. Can be given more than once."),
                                            i18nc("@info:shell value of the sequence option", "name"));
    parser.addOption(sequenceOption);
    const QCommandLineOption minimizedOption(QStringLiteral("minimized"), i18n("Start hidden in the system tray, or minimized where there is none."));
    parser.addOption(minimizedOption);
    const QCommandLineOption configDirOption(QStringLiteral("config-dir"),
                                             i18n("Keep the settings and accounts of this run in this folder instead of the default one."),
                                             i18nc("@info:shell value of the config-dir option", "folder"));
    parser.addOption(configDirOption);
    parser.process(app);
    aboutData.processCommandLine(&parser);
    GameInfo::setDebugMode(parser.isSet(debugOption));

    const bool launches = parser.isSet(launchOption) || parser.isSet(sequenceOption);
    // The D2RLoader that is running does not know the accounts of a folder
    // given for this run.
    const QString configDir = parser.value(configDirOption);
    if (launches && configDir.isEmpty() && forwardToRunningInstance(parser.values(launchOption), parser.values(sequenceOption))) {
        return 0;
    }

    // Nothing reads the settings before this.
    ConfigFolder::setup(configDir);
    LogBuffer::followSettings();

    if (!launches && configDir.isEmpty() && D2RLoaderConfig::self()->singleInstance()) {
        // One started minimized leaves the window of the running one as it is.
        if (parser.isSet(minimizedOption) ? isInstanceRunning() : forwardToRunningInstance({}, {})) {
            qCInfo(LOG_APP) << "Another D2RLoader is running, so this one does not start";
            return 0;
        }
    }

    QQmlApplicationEngine engine;
    KLocalization::setupLocalizedContext(&engine);
    ProfileManager::instance().loadProfiles();

    if (parser.isSet(minimizedOption)) {
        engine.setInitialProperties({{QStringLiteral("startMinimized"), true}});
    }

    // engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
    engine.loadFromModule("com.someblocks.d2rloader", "Main");
    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    auto *manager = engine.singletonInstance<GameManager *>("com.someblocks.d2rloader", "GameManager");
    QLocalServer instanceServer;
    // Later D2RLoaders ask for accounts of the default folder.
    if (configDir.isEmpty()) {
        listenForRequests(&instanceServer, manager, qobject_cast<QWindow *>(engine.rootObjects().constFirst()));
    }
    if (launches) {
        manager->startByName(parser.values(launchOption), parser.values(sequenceOption));
    }

    return app.exec();
}
