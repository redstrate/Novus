// SPDX-FileCopyrightText: 2023 Joshua Goins <josh@redstrate.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "filetreemodel.h"

#include "filecache.h"
#include "filetypes.h"
#include "physis.hpp"
#include "utility.h"

#include <KLocalizedString>
#include <QIcon>
#include <QtConcurrent>

Q_DECLARE_METATYPE(Hash)

FileTreeModel::FileTreeModel(HashDatabase &database, const bool showUnknown, const QString &gamePath, FileCache &cache, QObject *parent)
    : QAbstractItemModel(parent)
    , m_cache(cache)
    , m_database(database)
    , m_showUnknown(showUnknown)
{
    m_rootItem = new TreeInformation();
    m_rootItem->type = TreeType::Root;

    qInfo() << "Reading index files...";

    QDirIterator it(QStringLiteral("%1/sqpack").arg(gamePath), QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        QFileInfo info = it.fileInfo();
        if (info.exists() && info.completeSuffix().contains(QStringLiteral(".index"))) {
            const QString categoryEncoded = info.fileName().left(2);
            const auto category = static_cast<Category>(categoryEncoded.toInt(nullptr, 16));
            const auto categoryName = physis_category_to_directory(category);
            const auto categoryHash = physis_generate_partial_hash(categoryName);
            physis_free_string(categoryName);

            std::string pathStd = info.filePath().toStdString();
            const auto indexEntries = physis_index_parse(m_cache.platform(), pathStd.c_str());
            for (uint32_t i = 0; i < indexEntries.num_hashes; i++) {
                const auto hash = indexEntries.hashes[i];
                const auto data = indexEntries.data[i];
                switch (hash.tag) {
                case Hash::Tag::SplitPath: {
                    const auto completeHash =
                        static_cast<uint32_t>(static_cast<uint64_t>(hash.split_path.path) << 32 | static_cast<uint64_t>(hash.split_path.name));

                    if (!m_knownDirHashes.contains(hash.split_path.path)) {
                        if (m_database.knowsFolder(hash.split_path.path)) {
                            const auto name = m_database.getFolder(hash.split_path.path);
                            addKnownFolder(name);
                        } else {
                            // Parent it to the dat file so it's not a mess
                            addUnknownFolder(m_knownDirHashes.value(categoryHash), hash.split_path.path);
                        }
                    }
                    QString name;
                    if (m_database.knowsFile(completeHash)) {
                        name = m_database.getFilename(completeHash);
                    }
                    addFile(m_knownDirHashes.value(hash.split_path.path), completeHash, name, hash.split_path.name, hash, info.filePath(), data);
                } break;
                case Hash::Tag::FullPath:
                    if (m_database.knowsPath(hash.full_path._0)) {
                        const QString path = m_database.getPath(hash.full_path._0);
                        if (path.contains(QStringLiteral("/"))) {
                            const auto lastSlash = path.lastIndexOf(QStringLiteral("/"));
                            const QString filename = path.sliced(lastSlash + 1, path.length() - lastSlash - 1);
                            const QString folderName = path.left(lastSlash);
                            const auto folderHash = physis_generate_partial_hash(folderName.toStdString().c_str());
                            if (!m_knownDirHashes.contains(folderHash)) {
                                addKnownFolder(folderName);
                            }

                            addFile(m_knownDirHashes.value(folderHash),
                                    hash.full_path._0,
                                    filename,
                                    physis_generate_partial_hash(filename.toStdString().c_str()),
                                    hash,
                                    info.filePath(),
                                    data);
                        } else {
                            Q_UNREACHABLE(); // root files don't exist in FFXIV
                        }
                    } else {
                        // Parent it to the dat file so it's not a mess
                        addFile(m_knownDirHashes.value(categoryHash), hash.full_path._0, {}, 0, hash, info.filePath(), data);
                    }
                }
            }
        }
    }

    qInfo() << "Finished reading!";
}

int FileTreeModel::rowCount(const QModelIndex &parent) const
{
    TreeInformation *parentItem;
    if (parent.column() > 0)
        return 0;

    if (!parent.isValid())
        parentItem = m_rootItem;
    else
        parentItem = static_cast<TreeInformation *>(parent.internalPointer());

    return parentItem->children.size();
}

int FileTreeModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)
    return 1;
}

QModelIndex FileTreeModel::index(const int row, const int column, const QModelIndex &parent) const
{
    if (!hasIndex(row, column, parent))
        return {};

    TreeInformation *parentItem;

    if (!parent.isValid())
        parentItem = m_rootItem;
    else
        parentItem = static_cast<TreeInformation *>(parent.internalPointer());

    const TreeInformation *childItem = parentItem->children[row];
    if (childItem)
        return createIndex(row, column, childItem);

    Q_UNREACHABLE();
    return {};
}

QModelIndex FileTreeModel::parent(const QModelIndex &index) const
{
    if (!index.isValid())
        return {};

    const auto childItem = static_cast<TreeInformation *>(index.internalPointer());
    const TreeInformation *parentItem = childItem->parent;

    if (parentItem == m_rootItem)
        return {};

    return createIndex(parentItem->row, index.column(), parentItem);
}

QVariant FileTreeModel::data(const QModelIndex &index, const int role) const
{
    if (!index.isValid())
        return {};

    const auto item = static_cast<TreeInformation *>(index.internalPointer());
    if (role == PathRole) {
        if (item->name.isEmpty()) {
            return {};
        }

        // build the full path
        QString path;
        TreeInformation *parent = item;
        while (parent != m_rootItem) {
            if (path.isEmpty()) {
                path = parent->name;
            } else {
                path = parent->name + QStringLiteral("/") + path;
            }
            parent = parent->parent;
        }

        return path;
    }
    if (role == IsUnknownRole) {
        return item->name.isEmpty(); // unknown files/folders have no name (obviously, we don't know what its named!)
    }
    if (role == IsFolderRole) {
        return item->type == TreeType::Folder;
    }
    if (role == HashRole) {
        return QVariant::fromValue(item->originalHash);
    }
    if (role == IndexPathRole) {
        return item->indexPath;
    }
    if (role == GuessedFileTypeRole) {
        return QVariant::fromValue(item->guessedFileType);
    }
    if (role == Qt::DisplayRole || role == Qt::ToolTipRole) {
        if (item->type == TreeType::Folder) {
            if (item->name.isEmpty()) {
                return i18n("Unknown Folder (%1)").arg(item->hash);
            }
            return item->name;
        }
        if (item->type == TreeType::File) {
            if (item->name.isEmpty()) {
                // We want to do this lazily, for obvious reasons (some files could be expensive to load)
                if (!item->triedToGuess) {
                    item->triedToGuess = true;

                    switch (physis_sqpack_peek(&m_cache.resource(), item->indexPath.toStdString().c_str(), item->data.data_file_id, item->data.offset)) {
                    case FileType::Empty:
                        break;
                    case FileType::Standard: {
                        const auto file = physis_sqpack_read_from_hash(&m_cache.resource(), item->indexPath.toStdString().c_str(), item->originalHash);
                        item->isEmpty = file.size == 0;
                        if (file.size > 0) {
                            item->guessedFileType = FileTypes::guessFileType(file);
                            physis_free_file(&file);
                        }
                    } break;
                    case FileType::Model:
                        item->guessedFileType = NovusFileType::Model;
                        break;
                    case FileType::Texture:
                        item->guessedFileType = NovusFileType::Texture;
                        break;
                    }
                }

                if (const auto fileType = item->guessedFileType) {
                    return i18n("%1 File (%2)").arg(FileTypes::getFiletypeName(*fileType)).arg(item->hash);
                }
                if (item->isEmpty) {
                    return i18n("Empty File (%1)").arg(item->hash);
                }
                return i18n("Unknown File (%1)").arg(item->hash);
            }
            return item->name;
        }
    } else if (role == Qt::DecorationRole) {
        if (item->type == TreeType::Folder) {
            return QIcon::fromTheme(QStringLiteral("folder-symbolic"));
        }
        if (item->type == TreeType::File) {
            const QFileInfo info(item->name);
            const NovusFileType type = FileTypes::getFileType(info.completeSuffix());

            return QIcon::fromTheme(FileTypes::getFiletypeIcon(type));
        }
    }

    return {};
}

QVariant FileTreeModel::headerData(const int section, const Qt::Orientation orientation, const int role) const
{
    if (role == Qt::DisplayRole && orientation == Qt::Horizontal) {
        if (section == 0) {
            return i18nc("@title:column", "Name");
        }
    }

    return QAbstractItemModel::headerData(section, orientation, role);
}

QModelIndex FileTreeModel::search(const QString &path) const
{
    const auto list = match(index(0, 0, {}), PathRole, path, 1, Qt::MatchExactly | Qt::MatchRecursive);
    if (list.isEmpty()) {
        return {};
    }
    return list.constFirst();
}

void FileTreeModel::addKnownFolder(const QString &string)
{
    const QStringList children = string.split(QLatin1Char('/'));

    QString conct = children[0];
    conct.reserve(string.length());
    TreeInformation *parentItem = m_rootItem;
    for (int i = 0; i < children.size(); i++) {
        if (i > 0) {
            conct += QStringLiteral("/%1").arg(children[i]);
        }
        std::string conctStd = conct.toStdString();
        const auto hash = physis_generate_partial_hash(conctStd.c_str());

        if (m_knownDirHashes.contains(hash)) {
            parentItem = m_knownDirHashes.value(hash);
        } else {
            auto folderItem = new TreeInformation();
            folderItem->name = children[i];
            folderItem->type = TreeType::Folder;
            folderItem->parent = parentItem;
            folderItem->row = parentItem->children.size();
            folderItem->hash = hash;
            parentItem->children.push_back(folderItem);
            parentItem = folderItem;
            m_knownDirHashes.insert(folderItem->hash, folderItem);
        }
    }
}

void FileTreeModel::addFile(TreeInformation *parentItem,
                            const uint32_t name,
                            const QString &realName,
                            const uint32_t nameHash,
                            const Hash originalHash,
                            const QString &indexPath,
                            const FileEntryData data) const
{
    if (realName.isEmpty() && !m_showUnknown) {
        return;
    }

    if (!parentItem) {
        return;
    }

    // Skip files we already found
    if (nameHash > 0) {
        if (parentItem->contains(nameHash)) {
            return;
        }
    }

    const auto fileItem = new TreeInformation();
    fileItem->hash = name;
    fileItem->name = realName;
    fileItem->type = TreeType::File;
    fileItem->parent = parentItem;
    fileItem->row = parentItem->children.size();
    fileItem->originalHash = originalHash;
    fileItem->indexPath = indexPath;
    fileItem->nameHash = nameHash;
    fileItem->data = data;

    parentItem->children.push_back(fileItem);
}

void FileTreeModel::addUnknownFolder(TreeInformation *parentItem, const uint32_t name)
{
    if (!m_showUnknown) {
        return;
    }

    const auto folderItem = new TreeInformation();
    folderItem->hash = name;
    folderItem->type = TreeType::Folder;
    folderItem->parent = parentItem;
    folderItem->row = folderItem->parent->children.size();

    parentItem->children.push_back(folderItem);

    m_knownDirHashes.insert(name, folderItem);
}

#include "moc_filetreemodel.cpp"
