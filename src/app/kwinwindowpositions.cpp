#include "kwinwindowpositions.h"
#include "../accounts/profile.h"
#include "../accounts/profilemanager.h"
#include "../core/desktopsession.h"
#include "../core/logging.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>

namespace
{
const QString Service = QStringLiteral("com.someblocks.d2rloader");
const QString ObjectPath = QStringLiteral("/WindowPositions");
const QString Interface = QStringLiteral("com.someblocks.d2rloader.WindowPositions");

const QString KWinService = QStringLiteral("org.kde.KWin");
const QString ScriptingPath = QStringLiteral("/Scripting");
const QString ScriptingInterface = QStringLiteral("org.kde.kwin.Scripting");
const QString ScriptInterface = QStringLiteral("org.kde.kwin.Script");
const QString PluginName = QStringLiteral("d2rloader-window-positions");

/**
 * KWin asks a window it activates to take the input focus. wine may get to
 * that only after the focus was handed back, and takes it once more then.
 */
const std::chrono::milliseconds LateFocusGrace{250};

/**
 * KWin reads the script from disk, so it goes where the host sees it at the
 * same path, from inside the Flatpak too.
 */
QString scriptPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/d2rloader/kwin-window-positions.js");
}

QDBusMessage scriptingCall(const QString &method, const QVariantList &arguments)
{
    QDBusMessage message = QDBusMessage::createMethodCall(KWinService, ScriptingPath, ScriptingInterface, method);
    message.setArguments(arguments);
    return message;
}
}

bool KWinWindowPositions::isSupported()
{
    return DesktopSession::isPlasma();
}

KWinWindowPositions::KWinWindowPositions(QObject *parent)
    : QDBusVirtualObject(parent)
{
    std::expected<void, QString> loaded = registerOnSessionBus();
    if (loaded) {
        loaded = loadScript();
    }
    if (!loaded) {
        m_scriptFailure = loaded.error();
        qCWarning(LOG_GAME) << "window positions are not kept and no native click skips an intro -" << qUtf8Printable(m_scriptFailure);
        return;
    }
    m_scriptLoaded = true;
    qCInfo(LOG_GAME) << "keeping window positions through the KWin script" << scriptPath();
}

KWinWindowPositions::~KWinWindowPositions()
{
    if (m_scriptLoaded) {
        QDBusConnection::sessionBus().call(scriptingCall(QStringLiteral("unloadScript"), {PluginName}));
    }
}

bool KWinWindowPositions::isScriptLoaded() const
{
    return m_scriptLoaded;
}

QString KWinWindowPositions::scriptFailure() const
{
    return m_scriptFailure;
}

void KWinWindowPositions::expectFocusSteal(const QString &title, QDeadlineTimer deadline)
{
    // The script asks with the caption KWin makes of the title.
    m_expectedFocusSteals.insert(title.simplified(), deadline);
}

std::expected<void, QString> KWinWindowPositions::registerOnSessionBus()
{
    // The script finds the loader through its name. A second loader cannot
    // have it and leaves the first one's script alone.
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        return std::unexpected(QStringLiteral("could not connect to the session bus: %1").arg(bus.lastError().message()));
    }
    if (!bus.registerService(Service)) {
        const QDBusReply<uint> owner = bus.interface()->servicePid(Service);
        if (owner.isValid()) {
            return std::unexpected(
                QStringLiteral("another D2RLoader (pid %1) is running and holds the name %2 on the session bus").arg(QString::number(owner.value()), Service));
        }
        return std::unexpected(QStringLiteral("could not take the name %1 on the session bus: %2").arg(Service, bus.lastError().message()));
    }
    if (!bus.registerVirtualObject(ObjectPath, this)) {
        return std::unexpected(QStringLiteral("could not register %1 on the session bus: %2").arg(ObjectPath, bus.lastError().message()));
    }
    return {};
}

std::expected<void, QString> KWinWindowPositions::loadScript()
{
    QFile script(QStringLiteral(":/kwin/windowpositions.js"));
    QSaveFile file(scriptPath());
    if (!script.open(QIODevice::ReadOnly) || !QDir().mkpath(QFileInfo(scriptPath()).absolutePath()) || !file.open(QIODevice::WriteOnly)
        || file.write(script.readAll()) < 0 || !file.commit()) {
        return std::unexpected(QStringLiteral("could not write the KWin script to %1: %2").arg(scriptPath(), file.errorString()));
    }

    // A script left behind by a loader that did not quit cleanly holds the
    // plugin name, and may be from an older version.
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.call(scriptingCall(QStringLiteral("unloadScript"), {PluginName}));

    const QDBusReply<int> id = bus.call(scriptingCall(QStringLiteral("loadScript"), {scriptPath(), PluginName}));
    if (!id.isValid() || id.value() < 0) {
        return std::unexpected(QStringLiteral("KWin did not load the script %1: %2").arg(scriptPath(), id.error().message()));
    }

    const QString path = ScriptingPath + QStringLiteral("/Script%1").arg(id.value());
    const QDBusMessage reply = bus.call(QDBusMessage::createMethodCall(KWinService, path, ScriptInterface, QStringLiteral("run")));
    if (reply.type() == QDBusMessage::ErrorMessage) {
        return std::unexpected(QStringLiteral("KWin did not run the script %1: %2").arg(scriptPath(), reply.errorMessage()));
    }
    return {};
}

QString KWinWindowPositions::introspect(const QString &path) const
{
    Q_UNUSED(path)
    return QStringLiteral(R"(<interface name="%1">
  <method name="windowPosition">
    <arg name="title" type="s" direction="in"/>
    <arg name="found" type="b" direction="out"/>
    <arg name="x" type="i" direction="out"/>
    <arg name="y" type="i" direction="out"/>
  </method>
  <method name="saveWindowPosition">
    <arg name="title" type="s" direction="in"/>
    <arg name="x" type="i" direction="in"/>
    <arg name="y" type="i" direction="in"/>
  </method>
  <method name="tookFocusForSkipIntro">
    <arg name="title" type="s" direction="in"/>
    <arg name="expected" type="b" direction="out"/>
  </method>
</interface>
)")
        .arg(Interface);
}

bool KWinWindowPositions::handleMessage(const QDBusMessage &message, const QDBusConnection &connection)
{
    const QVariantList arguments = message.arguments();
    if ((!message.interface().isEmpty() && message.interface() != Interface) || arguments.isEmpty()) {
        return false;
    }

    const QString title = arguments.constFirst().toString();

    // A click only accounts for the activations right after it, so the user
    // can still give the focus to a game that is starting.
    if (message.member() == QLatin1String("tookFocusForSkipIntro") && arguments.size() == 1) {
        const auto steal = m_expectedFocusSteals.find(title);
        const bool expected = steal != m_expectedFocusSteals.end() && !steal->hasExpired();
        if (expected) {
            qCDebug(LOG_GAME) << "told KWin that the window" << title << "took the focus for the click that skips its intro";
            *steal = std::min(*steal, QDeadlineTimer(LateFocusGrace));
        }
        connection.send(message.createReply(QVariantList{expected}));
        return true;
    }

    Profile *profile = ProfileManager::profileForWindowTitle(ProfileManager::instance().profiles(), title);
    const bool remembered = profile && profile->rememberWindowPosition();

    if (message.member() == QLatin1String("windowPosition") && arguments.size() == 1) {
        const QPoint position = remembered ? profile->windowPosition().value_or(QPoint()) : QPoint();
        const bool found = remembered && profile->windowPosition().has_value();
        connection.send(message.createReply(QVariantList{found, position.x(), position.y()}));
        return true;
    }

    if (message.member() == QLatin1String("saveWindowPosition") && arguments.size() == 3) {
        if (remembered) {
            profile->setWindowPosition(QPoint(qRound(arguments.at(1).toDouble()), qRound(arguments.at(2).toDouble())));
        }
        connection.send(message.createReply());
        return true;
    }

    return false;
}
