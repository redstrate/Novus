// SPDX-FileCopyrightText: 2023 Joshua Goins <josh@redstrate.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "filetreewindow.h"

#include <KLocalizedString>
#include <QClipboard>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QMenu>
#include <QTimer>

FileTreeWindow::FileTreeWindow(HashDatabase &database, const QString &gamePath, FileCache &cache, QWidget *parent)
    : QWidget(parent)
    , m_cache(cache)
    , m_gamePath(gamePath)
    , m_database(database)
{
    const auto layout = new QVBoxLayout();
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    setLayout(layout);

    m_searchModel = new QSortFilterProxyModel();
    m_searchModel->setRecursiveFilteringEnabled(true);
    m_searchModel->setFilterCaseSensitivity(Qt::CaseSensitivity::CaseInsensitive);
    m_searchModel->setFilterRole(FileTreeModel::PathRole);
    m_searchModel->setSortRole(Qt::DisplayRole);

    m_searchEdit = new QLineEdit();

    auto searchTimer = new QTimer(this);
    searchTimer->setSingleShot(true);
    searchTimer->setInterval(1500);
    connect(searchTimer, &QTimer::timeout, m_searchModel, [this] {
        m_searchModel->setFilterFixedString(m_searchEdit->text());
    });

    m_searchEdit->setPlaceholderText(i18nc("@info:placeholder", "Search…"));
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setProperty("_breeze_borders_sides", QVariant::fromValue(QFlags{Qt::BottomEdge}));
    connect(m_searchEdit, &QLineEdit::textChanged, searchTimer, [searchTimer] {
        searchTimer->start();
    });
    layout->addWidget(m_searchEdit);

    m_treeWidget = new QTreeView();
    m_treeWidget->setHeaderHidden(true);
    m_treeWidget->setModel(m_searchModel);
    layout->addWidget(m_treeWidget);

    m_treeWidget->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_treeWidget, &QTreeView::customContextMenuRequested, this, [this](const QPoint &pos) {
        const auto index = m_treeWidget->indexAt(pos);

        if (index.isValid()) {
            const auto path = m_searchModel->data(index, FileTreeModel::CustomRoles::PathRole).toString();
            const auto isUnknown = m_searchModel->data(index, FileTreeModel::CustomRoles::IsUnknownRole).toBool();
            const auto isFolder = m_searchModel->data(index, FileTreeModel::CustomRoles::IsFolderRole).toBool();
            const auto indexPath = m_searchModel->data(index, FileTreeModel::CustomRoles::IndexPathRole).toString();
            const auto hash = m_searchModel->data(index, FileTreeModel::CustomRoles::HashRole).value<Hash>();

            const auto menu = new QMenu();

            // It doesn't make sense to copy file paths for... a file or folder that doesn't have a path.
            if (!isUnknown) {
                const auto copyFilePathAction = menu->addAction(i18nc("@action:inmenu", "Copy Location"));
                copyFilePathAction->setIcon(QIcon::fromTheme(QStringLiteral("edit-copy-path-symbolic")));
                connect(copyFilePathAction, &QAction::triggered, this, [path] {
                    QClipboard *clipboard = QGuiApplication::clipboard();
                    clipboard->setText(path);
                });
            }

            // It doesn't make sense to extract folders
            if (!isFolder) {
                const auto extractAction = menu->addAction(i18nc("@action:inmenu", "Extract…"));
                extractAction->setIcon(QIcon::fromTheme(QStringLiteral("archive-extract-symbolic")));
                connect(extractAction, &QAction::triggered, this, [this, path, indexPath, hash] {
                    Q_EMIT extractFile(path, indexPath, hash);
                });
            }

            menu->exec(m_treeWidget->mapToGlobal(pos));
        }
    });

    connect(m_treeWidget, &QTreeView::activated, [this](const QModelIndex &item) {
        if (item.isValid()) {
            const auto isFolder = m_searchModel->data(item, FileTreeModel::CustomRoles::IsFolderRole).toBool();
            if (isFolder) {
                return;
            }

            const auto path = m_searchModel->data(item, FileTreeModel::CustomRoles::PathRole).toString();
            const auto indexPath = m_searchModel->data(item, FileTreeModel::CustomRoles::IndexPathRole).toString();
            const auto hash = m_searchModel->data(item, FileTreeModel::CustomRoles::HashRole).value<Hash>();
            const auto guessedFileType = m_searchModel->data(item, FileTreeModel::CustomRoles::GuessedFileTypeRole).value<std::optional<NovusFileType>>();

            Q_EMIT pathSelected(indexPath, hash, path, guessedFileType);
        }
    });

    refreshModel();
}

void FileTreeWindow::refreshModel()
{
    // TODO: this should really be handled by the proxy
    m_fileModel = new FileTreeModel(m_database, m_showUnknown, m_gamePath, m_cache);
    m_searchModel->setSourceModel(m_fileModel);
    m_searchModel->sort(0);
}

void FileTreeWindow::setShowUnknown(const bool show)
{
    m_showUnknown = show;
    refreshModel();
}

bool FileTreeWindow::selectPath(const QString &path) const
{
    const auto index = m_fileModel->search(path);
    if (index.isValid()) {
        const auto mappedIndex = m_searchModel->mapFromSource(index);
        m_treeWidget->selectionModel()->select(mappedIndex, QItemSelectionModel::ClearAndSelect);
        Q_EMIT m_treeWidget->activated(mappedIndex);

        // NOTE: It isn't actually scrolled to properly unless I do it twice...
        m_treeWidget->scrollTo(mappedIndex, QTreeView::PositionAtCenter);
        m_treeWidget->scrollTo(mappedIndex, QTreeView::PositionAtCenter);

        return true;
    }
    return false;
}

void FileTreeWindow::focusSearchField() const
{
    m_searchEdit->setFocus(Qt::FocusReason::ShortcutFocusReason);
}

void FileTreeWindow::searchPath(const QString &path) const
{
    m_searchEdit->setText(path);
}

#include "moc_filetreewindow.cpp"
