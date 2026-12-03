#pragma once

#include <QString>

QString updateInstallationRoot();
bool isManagedInstallation(const QString &root);
int lockUpdateInstallation(bool exclusive);
