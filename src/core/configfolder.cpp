#include "configfolder.h"

#include "d2rloaderconfig.h"
#include "logging.h"

#include <QDir>
#include <QFile>
#include <QStandardPaths>

namespace
{
QString s_path;
bool s_fromCommandLine = false;

const QString SettingsFile = QStringLiteral("d2rloaderrc");

/**
 * Up to 0.7.0 the settings file sat next to the d2rloader directory instead
 * of in it.
 */
void moveSettingsFile()
{
    const QDir config(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation));
    const QString previous = config.filePath(SettingsFile);
    const QString current = QDir(ConfigFolder::defaultPath()).filePath(SettingsFile);
    if (!QFile::exists(previous) || QFile::exists(current)) {
        return;
    }
    if (!config.mkpath(QStringLiteral("d2rloader")) || !QFile::rename(previous, current)) {
        qCWarning(LOG_APP) << "Cannot move" << previous << "to" << current << "- starting with the default settings";
    }
}
}

void ConfigFolder::setup(const QString &commandLineFolder)
{
    moveSettingsFile();
    s_fromCommandLine = !commandLineFolder.isEmpty();
    s_path = s_fromCommandLine ? QDir::cleanPath(QDir(commandLineFolder).absolutePath()) : defaultPath();
    qCInfo(LOG_APP) << "The configuration folder is" << s_path;
    D2RLoaderConfig::instance(QDir(s_path).filePath(SettingsFile));
}

QString ConfigFolder::path()
{
    return s_path;
}

QString ConfigFolder::defaultPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/d2rloader");
}

bool ConfigFolder::fromCommandLine()
{
    return s_fromCommandLine;
}
