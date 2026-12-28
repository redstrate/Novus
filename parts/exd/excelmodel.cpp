// SPDX-FileCopyrightText: 2025 Joshua Goins <josh@redstrate.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "excelmodel.h"

#include "excelresolver.h"
#include "filecache.h"
#include "utility.h"

#include <KLocalizedString>
#include <QDir>
#include <QFont>
#include <QIcon>
#include <QStandardPaths>
#include <kawari.hpp>
#include <magic_enum.hpp>

ExcelModel::ExcelModel(const physis_EXH &exh,
                       const physis_ExcelSheetPage &page,
                       const Schema &schema,
                       AbstractExcelResolver *resolver,
                       FileCache &cache,
                       const Language language,
                       QObject *parent)
    : QAbstractTableModel(parent)
    , m_exh(exh)
    , m_page(page)
    , m_schema(schema)
    , m_resolver(resolver)
    , m_language(language)
    , m_cache(cache)
{
    // We need to count the subrows to get the "true" row count.
    for (unsigned int i = 0; i < page.entry_count; i++) {
        const auto &entry = page.entries[i];

        for (unsigned int j = 0; j < entry.subrow_count; j++) {
            // Push a "true" row index for the given subrow. This is just for faster lookups.
            m_rowIndices.emplace_back(i, entry.row_id, j);
        }

        if (entry.subrow_count > 1) {
            m_hasSubrows = true;
        }

        m_rowCount += entry.subrow_count;
    }

    // TODO: make this look-up more sensible to reduce calls to indexOf
    // Build a list of sorted indices meant for usage with schemas
    QList<std::pair<uint16_t, uint32_t>> sortedColumns;
    for (uint32_t i = 0; i < exh.column_count; i++) {
        sortedColumns.push_back({exh.column_definitions[i].offset, i});
    }
    std::ranges::sort(sortedColumns);
    // FIXME: is there a way to unzip, maybe with ranges?
    for (uint32_t i = 0; i < sortedColumns.count(); i++) {
        m_sortedColumnIndices.push_back(sortedColumns[i].second);
    }

    Q_ASSERT(m_rowIndices.size() == m_rowCount);
    Q_ASSERT(m_sortedColumnIndices.size() == m_page.column_count);
}

int ExcelModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return static_cast<int>(m_rowCount);
}

int ExcelModel::columnCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return static_cast<int>(m_page.column_count);
}

QVariant ExcelModel::data(const QModelIndex &index, const int role) const
{
    if (!checkIndex(index)) {
        return {};
    }

    if (role == Qt::DisplayRole) {
        const auto column = m_sortedColumnIndices.indexOf(index.column());
        const auto &data = dataForIndex(index);

        return displayForColumn(m_schema, index.row(), column, data);
    }
    if (role == Qt::DecorationRole) {
        const auto column = m_sortedColumnIndices.indexOf(index.column());
        const auto &data = dataForIndex(index);

        return decorationForColumn(m_schema, column, data);
    }
    if (role == Qt::EditRole) {
        const auto &data = dataForIndex(index);

        return editForData(data);
    }
    if (role == Qt::FontRole) {
        const auto mappedIndex = m_sortedColumnIndices.indexOf(index.column());
        const auto columnName = m_schema.nameForColumn(mappedIndex);

        QFont font;

        // Make font bold to make the display field more obvious.
        font.setBold(m_schema.isDisplayField(columnName));

        // Show an underline to make the resolved column more obvious.
        const auto resolvedSheet = data(index, ResolvedSheetRole).toString();
        if (!resolvedSheet.isEmpty()) {
            font.setUnderline(true);
        }

        return font;
    }
    if (role == Qt::ToolTipRole) {
        const auto mappedIndex = m_sortedColumnIndices.indexOf(index.column());
        const auto context = contextFor(index.row(), mappedIndex);
        if (!m_schema.targetSheetsForColumn(mappedIndex, context).isEmpty()) {
            // Get the resolved sheet and its row id.
            // TODO: use multiData for this
            const auto resolvedSheet = data(index, ResolvedSheetRole).toString();
            if (resolvedSheet.isEmpty()) {
                return {};
            }

            const auto resolvedRow = data(index, ResolvedRowRole).toInt();
            if (kawariDisplayForRow(resolvedSheet, resolvedRow)) {
                return i18n("Name from Kawari, links to %1#%2").arg(resolvedSheet).arg(resolvedRow);
            }
            return i18n("Links to %1#%2").arg(resolvedSheet).arg(resolvedRow);
        }
        if (kawariDisplayForRow(m_schema.name(), index.row())) {
            return i18n("Name from Kawari");
        }
    }
    if (role == ResolvedSheetRole) {
        const auto mappedIndex = m_sortedColumnIndices.indexOf(index.column());
        const auto context = contextFor(index.row(), mappedIndex);
        const auto targetSheets = m_schema.targetSheetsForColumn(mappedIndex, context);
        if (targetSheets.isEmpty()) {
            return {};
        }

        const auto targetRowId = data(index, ResolvedRowRole).toInt();

        if (const auto value = m_resolver->resolveRow(targetSheets, targetRowId, m_language)) {
            return value->first;
        }
    }
    if (role == ResolvedRowRole) {
        const auto &data = dataForIndex(index);

        // TODO: de-duplicate with the identical switch below
        uint32_t targetRowId;
        switch (data.tag) {
        case physis_Field::Tag::Int8:
            targetRowId = data.int8._0;
            break;
        case physis_Field::Tag::UInt8:
            targetRowId = data.u_int8._0;
            break;
        case physis_Field::Tag::Int16:
            targetRowId = data.int16._0;
            break;
        case physis_Field::Tag::UInt16:
            targetRowId = data.u_int16._0;
            break;
        case physis_Field::Tag::Int32:
            targetRowId = data.int32._0;
            break;
        case physis_Field::Tag::UInt32:
            targetRowId = data.u_int32._0;
            break;
        case physis_Field::Tag::Int64:
            targetRowId = data.int64._0;
            break;
        case physis_Field::Tag::UInt64:
            targetRowId = data.u_int64._0;
            break;
        default:
            return {};
        }

        return targetRowId;
    }

    return {};
}

bool ExcelModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (role == Qt::EditRole) {
        const auto [_, row_id, subrow_id] = m_rowIndices[index.row()];
        auto newData = dataForIndex(index);
        switch (newData.tag) {
        case physis_Field::Tag::String:
            newData.string._0 = toCString(value.toString());
            break;
        case physis_Field::Tag::Bool:
            newData.bool_._0 = value.value<bool>();
            break;
        case physis_Field::Tag::Int8:
            newData.int8._0 = value.value<int8_t>();
            break;
        case physis_Field::Tag::UInt8:
            newData.u_int8._0 = value.value<uint8_t>();
            break;
        case physis_Field::Tag::Int16:
            newData.int16._0 = value.value<int16_t>();
            break;
        case physis_Field::Tag::UInt16:
            newData.u_int16._0 = value.value<uint16_t>();
            break;
        case physis_Field::Tag::Int32:
            newData.int32._0 = value.value<int32_t>();
            break;
        case physis_Field::Tag::UInt32:
            newData.u_int32._0 = value.value<uint32_t>();
            break;
        case physis_Field::Tag::Float32:
            newData.float32._0 = value.value<float>();
            break;
        case physis_Field::Tag::Int64:
            newData.int64._0 = value.value<int64_t>();
            break;
        case physis_Field::Tag::UInt64:
            newData.u_int64._0 = value.value<uint16_t>();
            break;
        }

        physis_sqpack_update_excel_sheet_page(&m_page, row_id, subrow_id, index.column(), &newData);

        Q_EMIT modified();
    }
    return false;
}

QVariant ExcelModel::headerData(const int section, const Qt::Orientation orientation, const int role) const
{
    if (role == Qt::DisplayRole) {
        if (orientation == Qt::Vertical) {
            const auto [_, row_id, subrow_id] = m_rowIndices[section];
            if (m_hasSubrows) {
                return QStringLiteral("%1.%2").arg(row_id).arg(subrow_id);
            }
            return QString::number(row_id);
        }

        const auto mappedIndex = m_sortedColumnIndices.indexOf(section);
        return m_schema.nameForColumn(mappedIndex);
    }
    if (role == Qt::ToolTipRole && orientation == Qt::Horizontal) {
        const auto column = m_exh.column_definitions[section];

        QString toolTip;
        toolTip.append(i18n("Index: %1").arg(section));
        toolTip.append(i18n("\nSchema Index: %1").arg(m_sortedColumnIndices.indexOf(section)));
        toolTip.append(i18n("\nOffset: %1 (0x%2)").arg(column.offset).arg(QString::number(column.offset, 16)));
        toolTip.append(i18n("\nType: %1").arg(magic_enum::enum_name(column.data_type)));

        const QString comment = m_schema.comment(m_sortedColumnIndices.indexOf(section));
        if (!comment.isEmpty()) {
            toolTip.append(QStringLiteral("\n\n%1").arg(comment));
        }

        return toolTip;
    }
    if (role == Qt::FontRole && orientation == Qt::Horizontal) {
        // Make font bold to make the display field more obvious.
        const auto mappedIndex = m_sortedColumnIndices.indexOf(section);
        const auto columnName = m_schema.nameForColumn(mappedIndex);

        QFont font;
        font.setBold(m_schema.isDisplayField(columnName));

        return font;
    }
    if (role == Qt::DecorationRole && orientation == Qt::Horizontal) {
        const auto mappedIndex = m_sortedColumnIndices.indexOf(section);

        if (m_schema.displayFieldIndex().value_or(-1) == mappedIndex) {
            return QIcon::fromTheme(QStringLiteral("favorite-symbolic"));
        }

        const QString comment = m_schema.comment(m_sortedColumnIndices.indexOf(section));
        if (!comment.isEmpty()) {
            return QIcon::fromTheme(QStringLiteral("comment-symbolic"));
        }
    }

    return {};
}

QHash<int, QByteArray> ExcelModel::roleNames() const
{
    return {
        {ResolvedSheetRole, "resolvedSheet"},
        {ResolvedRowRole, "resolvedRow"},
    };
}

Qt::ItemFlags ExcelModel::flags(const QModelIndex &index) const
{
    Q_UNUSED(index)
    return Qt::ItemIsEditable | Qt::ItemIsSelectable | Qt::ItemIsEnabled;
}

QVariant ExcelModel::resolveDisplay(const uint32_t rowId) const
{
    if (const auto displayFieldIndex = m_schema.displayFieldIndex()) {
        if (const auto field = dataForRowId(rowId, *displayFieldIndex); field != nullptr) {
            return displayForData(*field);
        }
    }

    return {};
}

bool ExcelModel::existsOnSheet(const uint32_t rowId) const
{
    if (const auto field = dataForRowId(rowId, 0); field != nullptr) {
        return true;
    }

    return false;
}

int ExcelModel::displayFieldColumn() const
{
    return m_sortedColumnIndices[m_schema.displayFieldIndex().value_or(-1)];
}

QVariant ExcelModel::displayForColumn(const Schema &schema, const uint32_t row, const uint32_t column, const physis_Field &data) const
{
    if (const auto display = kawariDisplayForRow(schema.name(), row)) {
        return *display;
    }

    uint32_t targetRowId;
    switch (data.tag) {
    case physis_Field::Tag::Int8:
        targetRowId = data.int8._0;
        break;
    case physis_Field::Tag::UInt8:
        targetRowId = data.u_int8._0;
        break;
    case physis_Field::Tag::Int16:
        targetRowId = data.int16._0;
        break;
    case physis_Field::Tag::UInt16:
        targetRowId = data.u_int16._0;
        break;
    case physis_Field::Tag::Int32:
        targetRowId = data.int32._0;
        break;
    case physis_Field::Tag::UInt32:
        targetRowId = data.u_int32._0;
        break;
    case physis_Field::Tag::Int64:
        targetRowId = data.int64._0;
        break;
    case physis_Field::Tag::UInt64:
        targetRowId = data.u_int64._0;
        break;
    default:
        // There can't be columns that point to another Excel row with something like a string, so something went wrong somewhere
        return displayForData(data);
    }

    // Check to see if there's any targets
    const auto context = contextFor(row, column);
    const auto targetSheets = schema.targetSheetsForColumn(column, context);
    if (!targetSheets.isEmpty()) {
        if (const auto value = m_resolver->resolveRow(targetSheets, targetRowId, m_language)) {
            const auto &[sheetName, row] = *value;

            // Load schema for this sheet
            const Schema schema(sheetName);

            if (const auto displayFieldIndex = schema.displayFieldIndex()) {
                if (const auto field = m_resolver->translateSchemaColumn(sheetName, &row.row(), *displayFieldIndex); field != nullptr) {
                    return displayForColumn(schema, 0, *displayFieldIndex, *field); // TODO: row being 0 is wrong here OFC
                }
                qWarning() << "Could not fetch displayField! This is a bug in Novus.";
            } else {
                if (const auto display = kawariDisplayForRow(schema.name(), targetRowId)) {
                    return *display;
                }
                return QStringLiteral("%1#%2").arg(sheetName).arg(targetRowId);
            }
        }
    }

    // If we failed to resolve a sheet above - but context is needed - that means the condition failed.
    if (!schema.neededContextForColumn(column).isEmpty()) {
        return QStringLiteral("???#%1").arg(targetRowId);
    }

    const auto fieldType = schema.typeForColumn(column);
    switch (fieldType) {
    case Schema::FieldType::Icon:
    case Schema::FieldType::Color: {
        return {}; // This has a decoration
    }
    default:
        return displayForData(data);
    }
}

QVariant ExcelModel::decorationForColumn(const Schema &schema, uint32_t column, const physis_Field &data) const
{
    const auto fieldType = schema.typeForColumn(column);
    switch (fieldType) {
    case Schema::FieldType::Icon: {
        const auto iconId = displayForData(data).toUInt();
        const auto path = QStringLiteral("ui/icon/%1/%2.tex").arg(iconId / 1000 * 1000, 6, 10, u'0').arg(iconId, 6, 10, u'0');
        const auto file = m_cache.read(path);
        if (file.size == 0) {
            qWarning() << "Couldn't read icon" << path;
            return {};
        }

        const auto tex = physis_texture_parse(m_cache.platform(), file);
        const auto rgba = physis_texture_decode(tex, 0, 0); // TODO: free

        return QImage(rgba.rgba, tex.width, tex.height, QImage::Format_RGBA8888);
    }
    case Schema::FieldType::Color: {
        const auto packedColor = displayForData(data).toUInt();
        return QColor::fromRgb((packedColor >> 16) & 0xFF, (packedColor >> 8) & 0xFF, (packedColor) & 0xFF, 255);
    }
    default:
        return {};
    }
}

QVariant ExcelModel::displayForData(const physis_Field &data)
{
    QVariant result;
    switch (data.tag) {
    case physis_Field::Tag::String:
        result = QString::fromStdString(data.string._0);
        if (result.toString().isEmpty()) {
            QByteArray a(data.string._0);
            if (!a.isEmpty()) {
                return a;
            }
        }
        break;
    case physis_Field::Tag::Bool:
        result = data.bool_._0 ? i18nc("Value is true", "True") : i18nc("Value is false", "False");
        break;
    default:
        result = editForData(data);
        break;
    }

    return result;
}

QVariant ExcelModel::editForData(const physis_Field &data)
{
    QVariant result;
    switch (data.tag) {
    case physis_Field::Tag::String:
        result = QString::fromStdString(data.string._0);
        break;
    case physis_Field::Tag::Bool:
        result = data.bool_._0;
        break;
    case physis_Field::Tag::Int8:
        result = data.int8._0;
        break;
    case physis_Field::Tag::UInt8:
        result = data.u_int8._0;
        break;
    case physis_Field::Tag::Int16:
        result = data.int16._0;
        break;
    case physis_Field::Tag::UInt16:
        result = data.u_int16._0;
        break;
    case physis_Field::Tag::Int32:
        result = data.int32._0;
        break;
    case physis_Field::Tag::UInt32:
        result = data.u_int32._0;
        break;
    case physis_Field::Tag::Float32:
        result = data.float32._0;
        break;
    case physis_Field::Tag::Int64:
        result = static_cast<qint64>(data.int64._0);
        break;
    case physis_Field::Tag::UInt64:
        result = static_cast<quint64>(data.u_int64._0);
        break;
    }

    return result;
}

physis_Field &ExcelModel::dataForIndex(const QModelIndex &index) const
{
    const auto [row_index, _, subrow_index] = m_rowIndices[index.row()];
    if (row_index < m_page.entry_count) {
        const auto &row = m_page.entries[row_index];

        if (subrow_index < row.subrow_count) {
            const auto &subrow = row.subrows[subrow_index];

            if (index.column() < static_cast<int>(m_page.column_count)) {
                return subrow.columns[index.column()];
            }
            qFatal() << "Requesting column" << index.column() << "despite the column count being" << m_page.column_count;
            Q_UNREACHABLE();
        }
        qFatal() << "Requesting subrow of index" << subrow_index << "despite the subrow count for" << row.row_id << "being" << subrow_index;
        Q_UNREACHABLE();
    }
    qFatal() << "Requesting entry of index" << row_index << "despite the entry count being" << m_page.entry_count;
    Q_UNREACHABLE();
}

physis_Field *ExcelModel::dataForRowId(const uint32_t rowId, const uint32_t columnIndex) const
{
    for (uint32_t i = 0; i < m_page.entry_count; i++) {
        if (m_page.entries[i].row_id == rowId) {
            return &m_page.entries[i].subrows[0].columns[columnIndex];
        }
    }

    return nullptr;
}

std::optional<QVariant> ExcelModel::contextFor(const uint32_t row, const uint32_t column) const
{
    // NOTE: This assumes the condition switch exists as a top-level field i guess

    const auto contextName = m_schema.neededContextForColumn(column);
    if (!contextName.isEmpty()) {
        if (const auto column = m_schema.indexForName(contextName)) {
            const auto unsortedColumn = m_sortedColumnIndices[*column];
            return data(index(row, unsortedColumn), Qt::DisplayRole);
        }
        qWarning() << "indexForName(" << contextName << ") failed";
    }
    return {};
}

template<typename T>
static std::optional<QString> enumToString(uint32_t row)
{
    if (row < magic_enum::enum_count<T>() && row > 0) {
        QString name = QString::fromUtf8(magic_enum::enum_name(static_cast<T>(row)));
        if (!name.isEmpty()) {
            return QStringLiteral("[%1]").arg(name);
        }
    }
    return std::nullopt;
}

std::optional<QString> ExcelModel::kawariDisplayForRow(const QString &name, const uint32_t row)
{
    if (name == QStringLiteral("PublicContentType")) {
        return enumToString<PublicContentType>(row);
    }
    if (name == QStringLiteral("TerritoryIntendedUse")) {
        return enumToString<TerritoryIntendedUse>(row);
    }
    if (name == QStringLiteral("InstanceContentType")) {
        return enumToString<InstanceContentType>(row);
    }
    if (name == QStringLiteral("ActionCategory")) {
        return enumToString<ActionCategory>(row);
    }

    return std::nullopt;
}

#include "moc_excelmodel.cpp"
