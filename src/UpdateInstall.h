#pragma once

#include <QString>

QString updateInstallationRoot();
bool isManagedExecutable(const QString &executable, const QString &root);
bool isManagedInstallation(const QString &root);
int lockUpdateInstallation(bool exclusive);
