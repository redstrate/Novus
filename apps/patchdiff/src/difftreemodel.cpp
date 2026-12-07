// SPDX-FileCopyrightText: 2026 Joshua Goins <josh@redstrate.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "difftreemodel.h"
#include "filetypes.h"
#include "physis.hpp"
#include "settings.h"

#include <KLocalizedString>
#include <QDir>
#include <QFileInfo>
#include <QIcon>

void deleteTree(const TreeInformation *node)
{
    for (const auto child : node->children) {
        Q_ASSERT(child->parent == node); // To double-check our own shitty code
        deleteTree(child);
        delete child;
    }
}

DiffTreeModel::DiffTreeModel(HashDatabase &database, physis_SqPackResource *data, QObject *parent)
    : QAbstractItemModel(parent)
    , gameData(data)
    , m_database(database)
{
    rootItem = new TreeInformation();
    rootItem->type = TreeType::Root;
}

DiffTreeModel::~DiffTreeModel()
{
    deleteTree(rootItem);
    delete rootItem;
    rootItem = nullptr;

    if (m_patch) {
        physis_patch_free(&*m_patch);
    }
}

int DiffTreeModel::rowCount(const QModelIndex &parent) const
{
    TreeInformation *parentItem;
    if (parent.column() > 0)
        return 0;

    if (!parent.isValid())
        parentItem = rootItem;
    else
        parentItem = static_cast<TreeInformation *>(parent.internalPointer());

    return parentItem->children.size();
}

int DiffTreeModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)
    return 1;
}

QModelIndex DiffTreeModel::index(const int row, const int column, const QModelIndex &parent) const
{
    if (!hasIndex(row, column, parent))
        return {};

    TreeInformation *parentItem;

    if (!parent.isValid())
        parentItem = rootItem;
    else
        parentItem = static_cast<TreeInformation *>(parent.internalPointer());

    const TreeInformation *childItem = parentItem->children[row];
    if (childItem)
        return createIndex(row, column, childItem);

    Q_UNREACHABLE();
    return {};
}

QModelIndex DiffTreeModel::parent(const QModelIndex &index) const
{
    if (!index.isValid())
        return {};

    const auto childItem = static_cast<TreeInformation *>(index.internalPointer());
    const TreeInformation *parentItem = childItem->parent;

    if (parentItem == rootItem)
        return {};

    return createIndex(parentItem->row, index.column(), parentItem);
}

QVariant DiffTreeModel::data(const QModelIndex &index, const int role) const
{
    if (!index.isValid())
        return {};

    const auto item = static_cast<TreeInformation *>(index.internalPointer());
    if (role == Qt::DisplayRole) {
        if (item->type == TreeType::Folder) {
            if (item->name.isEmpty()) {
                return i18n("Unknown Folder (%1)").arg(item->hash);
            }
            return item->name;
        }
        if (item->type == TreeType::File) {
            if (item->name.isEmpty()) {
                return i18n("Unknown File (%1)").arg(item->hash);
            }
            return item->name;
        }
    }
    if (role == PathRole) {
        if (item->name.isEmpty()) {
            return {};
        }

        // build the full path
        QString path;
        TreeInformation *parent = item;
        while (parent != rootItem) {
            if (path.isEmpty()) {
                path = parent->name;
            } else {
                path = parent->name + QStringLiteral("/") + path;
            }
            parent = parent->parent;
        }

        return path;
    }
    if (role == Qt::DecorationRole) {
        if (item->type == TreeType::Folder) {
            return QIcon::fromTheme(QStringLiteral("folder-symbolic"));
        }
        if (item->type == TreeType::File) {
            const QFileInfo info(item->name);
            const NovusFileType type = FileTypes::getFileType(info.completeSuffix());

            return QIcon::fromTheme(FileTypes::getFiletypeIcon(type));
        }
    }
    if (role == BufferRole) {
        return QVariant::fromValue(item->buffer);
    }

    return {};
}

QVariant DiffTreeModel::headerData(const int section, const Qt::Orientation orientation, const int role) const
{
    if (role == Qt::DisplayRole && orientation == Qt::Horizontal) {
        if (section == 0) {
            return i18nc("@title:column", "Name");
        }
    }

    return QAbstractItemModel::headerData(section, orientation, role);
}

void DiffTreeModel::openPatch(const QString &path)
{
    beginResetModel();

    if (rootItem) {
        deleteTree(rootItem);
        delete rootItem;
        rootItem = nullptr;
    }

    rootItem = new TreeInformation();
    rootItem->type = TreeType::Root;

    m_patch = physis_patch_parse(path.toStdString().c_str());

    SqpkTargetInfo targetInfo{};

    for (uint32_t i = 0; i < m_patch->num_chunks; i++) {
        const auto chunk = m_patch->chunks[i];
        switch (chunk.chunk_type.tag) {
        case physis_ZiPatchChunkType::Tag::Sqpk: {
            const auto sqpk = chunk.chunk_type.sqpk._0;
            switch (sqpk.operation.tag) {
            case physis_ZiPatchSqpkOperation::Tag::AddData: {
                const auto addData = sqpk.operation.add_data._0;

                const auto indexPath = physis_patch_index_path(targetInfo, addData.main_id, addData.sub_id, 0); // don't need the file ID for index files
                const auto baseItem = addIndexPath(QString::fromStdString(indexPath));
                const auto indexGamePath = QDir(getGameDirectory()).absoluteFilePath(QString::fromStdString(indexPath));
                physis_free_string(indexPath);

                auto indexFile = physis_index_parse(gameData->platform, indexGamePath.toStdString().c_str());
                if (indexFile.p_ptr) {
                    auto hash = physis_index_hash_from_offset(indexFile, addData.block_offset);

                    // Add parent folder
                    if (const auto folderName = m_database.getFolder(hash.split_path.path); !folderName.isEmpty()) {
                        addGamePath(baseItem, folderName);
                    } else {
                        auto pathItem = new TreeInformation();
                        pathItem->parent = baseItem;
                        pathItem->type = TreeType::Folder;
                        pathItem->row = baseItem->children.size();
                        pathItem->hash = hash.split_path.path;

                        baseItem->children.push_back(pathItem);
                        m_knownDirHashes[hash.split_path.path] = baseItem;
                    }

                    const auto completeHash =
                        static_cast<uint32_t>(static_cast<uint64_t>(hash.split_path.path) << 32 | static_cast<uint64_t>(hash.split_path.name));

                    const auto parentItem = m_knownDirHashes.value(hash.split_path.path);
                    if (parentItem) {
                        // Actual file item
                        auto pathItem = new TreeInformation();
                        pathItem->name = m_database.getFilename(completeHash);
                        pathItem->parent = parentItem;
                        pathItem->type = TreeType::File;
                        pathItem->row = parentItem->children.size();
                        pathItem->hash = completeHash; // FIXME: is this the correct/useful thing to show?
                        pathItem->buffer.size = addData.block_data_size;
                        pathItem->buffer.data = addData.block_data;

                        parentItem->children.push_back(pathItem);
                    } else {
                        qWarning() << "Could not find parent item for" << hash.split_path.path << "item will not be added!";
                    }

                    physis_index_free(&indexFile);
                } else {
                    qWarning() << "Could not read index file" << indexGamePath;
                }
            } break;
            case physis_ZiPatchSqpkOperation::Tag::FileOperation:
                addIndexPath(QString::fromStdString(sqpk.operation.file_operation._0.path));
                break;
            case physis_ZiPatchSqpkOperation::Tag::TargetInfo:
                targetInfo = sqpk.operation.target_info._0;
                break;
            case physis_ZiPatchSqpkOperation::Tag::Unknown:
                break;
            }
        } break;
        case physis_ZiPatchChunkType::Tag::Unknown:
            break;
        }
    }

    endResetModel();
}

void DiffTreeModel::addGamePath(TreeInformation *baseItem, const QString &string)
{
    const QStringList children = string.split(QLatin1Char('/'));

    QString conct = children[0];
    conct.reserve(string.length());
    TreeInformation *parentItem = baseItem;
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

TreeInformation *DiffTreeModel::addIndexPath(const QString &string)
{
    const QStringList children = string.split(QLatin1Char('/'));

    QString conct = children[0];
    conct.reserve(string.length());
    TreeInformation *parentItem = rootItem;
    for (int i = 0; i < children.size(); i++) {
        if (i > 0) {
            conct += QStringLiteral("/%1").arg(children[i]);
        }
        std::string conctStd = conct.toStdString();
        const auto hash = physis_generate_partial_hash(conctStd.c_str());

        if (m_knownIndexHashes.contains(hash)) {
            parentItem = m_knownIndexHashes.value(hash);
        } else {
            auto folderItem = new TreeInformation();
            folderItem->name = children[i];
            folderItem->type = TreeType::Folder;
            folderItem->parent = parentItem;
            folderItem->row = parentItem->children.size();
            folderItem->hash = hash;
            parentItem->children.push_back(folderItem);
            parentItem = folderItem;
            m_knownIndexHashes.insert(folderItem->hash, folderItem);
        }
    }

    return parentItem;
}

#include "moc_difftreemodel.cpp"
