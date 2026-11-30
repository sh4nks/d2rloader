#pragma once

#include <QString>

/**
 * The folder d2rloaderrc, the accounts, the game settings and the loot
 * filters are kept in.
 */
namespace ConfigFolder
{
/**
 * Opens the settings in \a commandLineFolder, or in defaultPath() when it is
 * empty, so it has to run before the first use of D2RLoaderConfig.
 */
void setup(const QString &commandLineFolder);

QString path();

/** Also holds what is cached rather than configured. */
QString defaultPath();

bool fromCommandLine();
}
