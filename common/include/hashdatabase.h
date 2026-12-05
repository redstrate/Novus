// SPDX-FileCopyrightText: 2023 Joshua Goins <josh@redstrate.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QSqlQuery>

#include "novuscommon_export.h"

class NOVUSCOMMON_EXPORT HashDatabase : public QObject
{
    Q_OBJECT

public:
    explicit HashDatabase(QObject *parent = nullptr);

    void addFolder(const QString &folder);
    void addFile(const QString &file);
    void importFileList(const QByteArray &file);

    [[nodiscard]] bool knowsFile(uint32_t i) const;
    [[nodiscard]] bool knowsPath(uint32_t i) const;
    [[nodiscard]] bool knowsFolder(uint32_t i) const;

    [[nodiscard]] QString getFilename(uint32_t i) const;
    [[nodiscard]] QString getPath(uint32_t i) const;
    [[nodiscard]] QString getFolder(uint32_t i) const;

private:
    void cacheDatabase();

    QSqlDatabase m_db;

    // Database transactions are super slow, so we keep a copy in memory
    QHash<uint32_t, QString> m_fileHashes;
    QHash<uint32_t, QString> m_folderHashes;
    QHash<uint32_t, QString> m_pathHashes;
};
