// SPDX-FileCopyrightText: 2025 Joshua Goins <josh@redstrate.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "scenelistmodel.h"

#include "filetypes.h"
#include "magic_enum.hpp"
#include "scenestate.h"

#include <KLocalizedString>
#include <QFileInfo>
#include <QIcon>

void deleteTree(const SceneTreeInformation *node)
{
    for (const auto child : node->children) {
        Q_ASSERT(child->parent == node); // To double-check our own shitty code
        deleteTree(child);
        delete child;
    }
}

SceneListModel::SceneListModel(SceneState *appState, QObject *parent)
    : QAbstractItemModel(parent)
    , m_appState(appState)
{
    connect(m_appState, &SceneState::mapLoaded, this, &SceneListModel::refresh);
}

SceneListModel::~SceneListModel()
{
    deleteTree(&m_rootItem);
}

int SceneListModel::rowCount(const QModelIndex &parent) const
{
    SceneTreeInformation const *parentItem;

    if (!parent.isValid())
        parentItem = &m_rootItem;
    else
        parentItem = static_cast<SceneTreeInformation *>(parent.internalPointer());

    return static_cast<int>(parentItem->children.size());
}

int SceneListModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)
    return 2;
}

QModelIndex SceneListModel::index(const int row, const int column, const QModelIndex &parent) const
{
    if (!hasIndex(row, column, parent))
        return {};

    SceneTreeInformation const *parentItem;

    if (!parent.isValid())
        parentItem = &m_rootItem;
    else
        parentItem = static_cast<SceneTreeInformation *>(parent.internalPointer());

    const SceneTreeInformation *childItem = parentItem->children[row];
    if (childItem)
        return createIndex(row, column, childItem);
    return {};
}

QModelIndex SceneListModel::parent(const QModelIndex &index) const
{
    if (!index.isValid())
        return {};

    const auto childItem = static_cast<SceneTreeInformation *>(index.internalPointer());
    const SceneTreeInformation *parentItem = childItem->parent;

    if (parentItem == &m_rootItem)
        return {};

    return createIndex(parentItem->row, 0, parentItem);
}

QVariant SceneListModel::data(const QModelIndex &index, const int role) const
{
    if (!index.isValid())
        return {};

    const auto item = static_cast<SceneTreeInformation *>(index.internalPointer());
    if (role == ObjectIdRole) {
        return item->id;
    }
    if (index.column() == 0) {
        if (role == Qt::DisplayRole || role == Qt::ToolTipRole) {
            return item->name;
        }
        if (role == Qt::DecorationRole) {
            switch (item->type) {
            case TreeType::Root:
                Q_UNREACHABLE();
            case TreeType::TeraFile:
            case TreeType::EmbeddedLgbFile:
            case TreeType::Actions:
            case TreeType::LgbFile:
            case TreeType::Timelines:
            case TreeType::DropIns:
            case TreeType::LayerSet:
            case TreeType::LayerSets:
            case TreeType::EnvSpace:
            case TreeType::LightCullingBinary:
            case TreeType::EnvSpaces:
            case TreeType::SkyVisibilityBinary:
                return QIcon::fromTheme(QStringLiteral("emblem-documents-symbolic"));
            case TreeType::Layer:
            case TreeType::DropInLayer:
                return QIcon::fromTheme(QStringLiteral("dialog-layers-symbolic"));
            case TreeType::Object:
            case TreeType::DropInObject:
                return QIcon::fromTheme(QStringLiteral("draw-cuboid-symbolic"));
            case TreeType::Plate:
                return QIcon::fromTheme(QStringLiteral("kstars_xplanet-symbolic"));
            case TreeType::Timeline:
            case TreeType::Action:
                return QIcon::fromTheme(QStringLiteral("preferences-desktop-animations"));
            }
        }
    } else if (index.column() == 1) {
        if (role == Qt::CheckStateRole) {
            if (item->type == TreeType::Layer) {
                return m_appState->visibleLayerIds.contains(item->id) ? Qt::Checked : Qt::Unchecked;
            }
            if (item->type == TreeType::Plate) {
                return m_appState->visibleTerrainPlates.contains(item->id) ? Qt::Checked : Qt::Unchecked;
            }
        }
    }

    return {};
}

QVariant SceneListModel::headerData(const int section, const Qt::Orientation orientation, const int role) const
{
    if (role == Qt::DisplayRole && orientation == Qt::Horizontal) {
        if (section == 0) {
            return i18nc("@title:column Object name", "Name");
        }
        if (section == 1) {
            return i18nc("@title:column If the layer is visible", "Visible");
        }
    }

    return QAbstractItemModel::headerData(section, orientation, role);
}

Qt::ItemFlags SceneListModel::flags(const QModelIndex &index) const
{
    const auto item = static_cast<SceneTreeInformation *>(index.internalPointer());
    if (index.column() == 1 && (item->type == TreeType::Layer || item->type == TreeType::Plate))
        return QAbstractItemModel::flags(index) | Qt::ItemIsUserCheckable;

    return QAbstractItemModel::flags(index);
}

bool SceneListModel::setData(const QModelIndex &index, const QVariant &value, const int role)
{
    const auto item = static_cast<SceneTreeInformation *>(index.internalPointer());
    if (index.column() == 1) {
        if (item->type == TreeType::Layer) {
            if (value.value<Qt::CheckState>() == Qt::Checked) {
                m_appState->visibleLayerIds.push_back(item->id);
            } else {
                m_appState->visibleLayerIds.removeAll(item->id);
            }
            Q_EMIT m_appState->visibleLayerIdsChanged();
        } else if (item->type == TreeType::Plate) {
            if (value.value<Qt::CheckState>() == Qt::Checked) {
                m_appState->visibleTerrainPlates.push_back(item->id);
            } else {
                m_appState->visibleTerrainPlates.removeAll(item->id);
            }
            Q_EMIT m_appState->visibleTerrainPlatesChanged();
        }
    }
    return QAbstractItemModel::setData(index, value, role);
}

QHash<int, QByteArray> SceneListModel::roleNames() const
{
    return {
        {ObjectIdRole, "objectId"},
    };
}

std::optional<physis_InstanceObject *> SceneListModel::objectAt(const QModelIndex &index)
{
    const auto item = static_cast<SceneTreeInformation *>(index.internalPointer());
    if (item && item->type == TreeType::Object) {
        return item->data.value<physis_InstanceObject *>();
    }
    return std::nullopt;
}

std::optional<physis_Layer *> SceneListModel::layerAt(const QModelIndex &index)
{
    const auto item = static_cast<SceneTreeInformation *>(index.internalPointer());
    if (item && item->type == TreeType::Layer) {
        return item->data.value<physis_Layer *>();
    }
    return std::nullopt;
}

std::optional<physis_ScnTimeline const *> SceneListModel::timelineAt(const QModelIndex &index)
{
    const auto item = static_cast<SceneTreeInformation *>(index.internalPointer());
    if (item && item->type == TreeType::Timeline) {
        return item->data.value<physis_ScnTimeline const *>();
    }
    return std::nullopt;
}

std::optional<ScnSGActionControllerDescriptor const *> SceneListModel::actionAt(const QModelIndex &index)
{
    const auto item = static_cast<SceneTreeInformation *>(index.internalPointer());
    if (item && item->type == TreeType::Action) {
        return item->data.value<ScnSGActionControllerDescriptor const *>();
    }
    return std::nullopt;
}

std::optional<QString> SceneListModel::lgbAt(const QModelIndex &index)
{
    const auto item = static_cast<SceneTreeInformation *>(index.internalPointer());
    if (item && item->type == TreeType::LgbFile) {
        return item->data.toString();
    }
    return std::nullopt;
}

std::optional<QString> SceneListModel::teraAt(const QModelIndex &index)
{
    const auto item = static_cast<SceneTreeInformation *>(index.internalPointer());
    if (item && item->type == TreeType::TeraFile) {
        return item->data.toString();
    }
    return std::nullopt;
}

std::optional<DropInObject *> SceneListModel::dropInObjectAt(const QModelIndex &index)
{
    const auto item = static_cast<SceneTreeInformation *>(index.internalPointer());
    if (item && item->type == TreeType::DropInObject) {
        return item->data.value<DropInObject *>();
    }
    return std::nullopt;
}

std::optional<int> SceneListModel::terrainPlateAt(const QModelIndex &index)
{
    const auto item = static_cast<SceneTreeInformation *>(index.internalPointer());
    if (item && item->type == TreeType::Plate) {
        return item->id;
    }
    return std::nullopt;
}

std::optional<physis_ScnLayerSet *> SceneListModel::layerSetAt(const QModelIndex &index)
{
    const auto item = static_cast<SceneTreeInformation *>(index.internalPointer());
    if (item && item->type == TreeType::LayerSet) {
        return item->data.value<physis_ScnLayerSet *>();
    }
    return std::nullopt;
}

std::optional<physis_ScnEnvSpace *> SceneListModel::envSpaceAt(const QModelIndex &index)
{
    const auto item = static_cast<SceneTreeInformation *>(index.internalPointer());
    if (item && item->type == TreeType::EnvSpace) {
        return item->data.value<physis_ScnEnvSpace *>();
    }
    return std::nullopt;
}

std::optional<QString> SceneListModel::lcbAt(const QModelIndex &index)
{
    const auto item = static_cast<SceneTreeInformation *>(index.internalPointer());
    if (item && item->type == TreeType::LightCullingBinary) {
        return item->data.value<QString>();
    }
    return std::nullopt;
}

std::optional<QString> SceneListModel::svbAt(const QModelIndex &index)
{
    const auto item = static_cast<SceneTreeInformation *>(index.internalPointer());
    if (item && item->type == TreeType::SkyVisibilityBinary) {
        return item->data.value<QString>();
    }
    return std::nullopt;
}

void SceneListModel::refresh()
{
    beginResetModel();

    // Reset the root item
    deleteTree(&m_rootItem);
    m_rootItem.children.clear();

    processScene(&m_rootItem, m_appState->rootScene);

    endResetModel();
}

void SceneListModel::addLayer(const uint32_t index, SceneTreeInformation *fileItem, physis_Layer &layer, ObjectScene &scene)
{
    const auto layerItem = new SceneTreeInformation();
    layerItem->type = TreeType::Layer;
    layerItem->parent = fileItem;
    layerItem->name = QString::fromStdString(layer.name);
    layerItem->row = index;
    layerItem->id = layer.id;
    layerItem->data = QVariant::fromValue(&layer);
    fileItem->children.push_back(layerItem);

    for (uint32_t z = 0; z < layer.num_objects; z++) {
        auto &object = layer.objects[z];

        QString objectName;
        if (strlen(object.name) > 0) {
            objectName = QString::fromStdString(object.name);
        } else {
            objectName = i18n("Unknown Object");

            switch (object.data.tag) {
            case physis_LayerEntry::Tag::Vfx: {
                QFileInfo info(QString::fromStdString(object.data.vfx._0.asset_path));
                objectName = info.fileName();
            } break;
            case physis_LayerEntry::Tag::EventObject:
                objectName = m_appState->lookupEObjName(object.data.event_object._0.parent_data.base_id);
                break;
            case physis_LayerEntry::Tag::EventNpc:
                objectName = m_appState->lookupENpcName(object.data.event_npc._0.parent_data.parent_data.base_id);
                break;
            case physis_LayerEntry::Tag::SharedGroup: {
                QFileInfo info(QString::fromStdString(object.data.shared_group._0.asset_path));
                objectName = info.fileName();
            } break;
            case physis_LayerEntry::Tag::Treasure:
                objectName = i18n("Treasure (%1)").arg(object.data.treasure._0.parent_data.base_id);
                break;
            default:
                objectName = QString::fromStdString(magic_enum::enum_name(object.data.tag).data());
                break;
            }
        }

        auto objectItem = new SceneTreeInformation();
        objectItem->type = TreeType::Object;
        objectItem->parent = layerItem;
        objectItem->name = objectName;
        objectItem->row = z;
        objectItem->data = QVariant::fromValue(&object);
        objectItem->id = object.instance_id;
        layerItem->children.push_back(objectItem);

        // Load nested shared group data
        if (scene.nestedScenes.contains(object.instance_id)) {
            auto &nestedScene = scene.nestedScenes[object.instance_id];
            processScene(objectItem, nestedScene);
        }
    }
}

void SceneListModel::processScene(SceneTreeInformation *parentNode, ObjectScene &scene)
{
    if (scene.terrain.num_plates > 0) {
        const auto terrainItem = new SceneTreeInformation();
        terrainItem->type = TreeType::TeraFile;
        terrainItem->parent = parentNode;
        terrainItem->name = FileTypes::getFiletypeName(NovusFileType::Terrain);
        terrainItem->row = parentNode->children.size();
        terrainItem->data = scene.terrainPath;
        parentNode->children.push_back(terrainItem);

        // Add terrain plates
        for (int i = 0; i < scene.terrain.num_plates; i++) {
            auto layerItem = new SceneTreeInformation();
            layerItem->type = TreeType::Plate;
            layerItem->parent = terrainItem;
            layerItem->name = i18n("Plate %1").arg(i);
            layerItem->row = i;
            layerItem->id = i;
            terrainItem->children.push_back(layerItem);
        }
    }

    if (!scene.embeddedTimelines.empty()) {
        const auto timelinesItem = new SceneTreeInformation();
        timelinesItem->type = TreeType::Timelines;
        timelinesItem->parent = parentNode;
        timelinesItem->name = i18n("Timelines");
        timelinesItem->row = parentNode->children.size();
        parentNode->children.push_back(timelinesItem);

        for (uint32_t i = 0; i < scene.embeddedTimelines.size(); i++) {
            auto timelineItem = new SceneTreeInformation();
            timelineItem->type = TreeType::Timeline;
            timelineItem->parent = timelinesItem;
            timelineItem->name = i18n("%1 (%2)").arg(scene.embeddedTimelines[i].animation_type).arg(scene.embeddedTimelines[i].sub_id);
            timelineItem->row = i;
            timelineItem->data = QVariant::fromValue(&scene.embeddedTimelines[i]);
            timelinesItem->children.push_back(timelineItem);
        }
    }

    if (!scene.actionDescriptors.empty()) {
        const auto actionsItem = new SceneTreeInformation();
        actionsItem->type = TreeType::Actions;
        actionsItem->parent = parentNode;
        actionsItem->name = i18n("Actions");
        actionsItem->row = parentNode->children.size();
        parentNode->children.push_back(actionsItem);

        for (uint32_t i = 0; i < scene.actionDescriptors.size(); i++) {
            auto actionItem = new SceneTreeInformation();
            actionItem->type = TreeType::Action;
            actionItem->parent = actionsItem;
            actionItem->name = i18n("%1 Action").arg(magic_enum::enum_name(scene.actionDescriptors[i].tag));
            actionItem->row = i;
            actionItem->data = QVariant::fromValue(&scene.actionDescriptors[i]);
            actionsItem->children.push_back(actionItem);
        }
    }

    if (!scene.layerSets.empty()) {
        const auto layerSetsItem = new SceneTreeInformation();
        layerSetsItem->type = TreeType::LayerSets;
        layerSetsItem->parent = parentNode;
        layerSetsItem->name = i18n("Layer Sets");
        layerSetsItem->row = parentNode->children.size();
        parentNode->children.push_back(layerSetsItem);

        for (uint32_t i = 0; i < scene.layerSets.size(); i++) {
            auto layerSetItem = new SceneTreeInformation();
            layerSetItem->type = TreeType::LayerSet;
            layerSetItem->parent = layerSetsItem;
            layerSetItem->name = QString::number(scene.layerSets[i].id);
            layerSetItem->row = i;
            layerSetItem->data = QVariant::fromValue(&scene.layerSets[i]);
            layerSetsItem->children.push_back(layerSetItem);
        }
    }

    if (!scene.envSpaces.empty()) {
        const auto envSpacesItem = new SceneTreeInformation();
        envSpacesItem->type = TreeType::EnvSpaces;
        envSpacesItem->parent = parentNode;
        envSpacesItem->name = i18n("Env Spaces");
        envSpacesItem->row = parentNode->children.size();
        parentNode->children.push_back(envSpacesItem);

        for (uint32_t i = 0; i < scene.envSpaces.size(); i++) {
            QFileInfo info(QString::fromStdString(scene.envSpaces[i].envb_path));

            auto envSpaceItem = new SceneTreeInformation();
            envSpaceItem->type = TreeType::EnvSpace;
            envSpaceItem->parent = envSpacesItem;
            envSpaceItem->name = info.fileName();
            envSpaceItem->row = i;
            envSpaceItem->data = QVariant::fromValue(&scene.envSpaces[i]);
            envSpacesItem->children.push_back(envSpaceItem);
        }
    }

    if (!scene.lcbPath.isEmpty()) {
        const auto lcbItem = new SceneTreeInformation();
        lcbItem->type = TreeType::LightCullingBinary;
        lcbItem->parent = parentNode;
        lcbItem->name = QFileInfo(scene.lcbPath).fileName();
        lcbItem->row = parentNode->children.size();
        lcbItem->data = scene.lcbPath;
        parentNode->children.push_back(lcbItem);
    }

    if (!scene.svbPath.isEmpty()) {
        const auto svbItem = new SceneTreeInformation();
        svbItem->type = TreeType::SkyVisibilityBinary;
        svbItem->parent = parentNode;
        svbItem->name = QFileInfo(scene.svbPath).fileName();
        svbItem->row = parentNode->children.size();
        svbItem->data = scene.svbPath;
        parentNode->children.push_back(svbItem);
    }

    // External LGB files
    for (size_t y = 0; y < scene.lgbFiles.size(); y++) {
        const auto &[name, lgb] = scene.lgbFiles[y];

        auto fileItem = new SceneTreeInformation();
        fileItem->type = TreeType::LgbFile;
        fileItem->parent = parentNode;
        if (lgb.num_chunks > 0) {
            fileItem->name = QString::fromUtf8(lgb.chunks[0].name);
        } else {
            fileItem->name = name;
        }
        fileItem->row = parentNode->children.size();
        fileItem->data = name;
        parentNode->children.push_back(fileItem);

        for (uint32_t i = 0; i < lgb.num_chunks; i++) {
            const auto &chunk = lgb.chunks[i];
            for (uint32_t j = 0; j < chunk.num_layers; j++) {
                addLayer(j, fileItem, chunk.layers[j], scene);
            }
        }
    }

    // Embedded LGBs
    for (size_t y = 0; y < scene.embeddedLgbs.size(); y++) {
        const auto &lgb = scene.embeddedLgbs[y];

        auto fileItem = new SceneTreeInformation();
        fileItem->type = TreeType::EmbeddedLgbFile;
        fileItem->parent = parentNode;
        fileItem->name = QString::fromStdString(lgb.name);
        fileItem->row = parentNode->children.size();
        parentNode->children.push_back(fileItem);

        for (uint32_t i = 0; i < lgb.layer_count; i++) {
            addLayer(i, fileItem, lgb.layers[i], scene);
        }
    }

    /// Drop-ins
    if (!scene.dropIns.empty()) {
        const auto dropinsItem = new SceneTreeInformation();
        dropinsItem->type = TreeType::DropIns;
        dropinsItem->parent = parentNode;
        dropinsItem->name = i18n("Drop-ins");
        dropinsItem->row = parentNode->children.size();
        parentNode->children.push_back(dropinsItem);

        for (auto &dropIn : scene.dropIns | std::views::values) {
            for (uint32_t i = 0; i < dropIn.layers.size(); i++) {
                auto &layer = dropIn.layers[i];

                auto dropinLayerItem = new SceneTreeInformation();
                dropinLayerItem->type = TreeType::DropInLayer;
                dropinLayerItem->parent = dropinsItem;
                dropinLayerItem->name = layer.name;
                dropinLayerItem->row = i;
                dropinLayerItem->data = QVariant::fromValue(&layer);
                dropinsItem->children.push_back(dropinLayerItem);

                for (uint32_t j = 0; j < layer.objects.size(); j++) {
                    auto &dropInObject = layer.objects[j];

                    auto dropinItem = new SceneTreeInformation();
                    dropinItem->type = TreeType::DropInObject;
                    dropinItem->parent = dropinLayerItem;
                    dropinItem->name = i18n("Unknown Object");
                    dropinItem->id = dropInObject.instanceId;
                    if (std::holds_alternative<DropInGatheringPoint>(dropInObject.data)) {
                        dropinItem->name = i18n("Gathering Point");
                    } else if (const auto data = std::get_if<DropInBattleNpc>(&dropInObject.data)) {
                        dropinItem->name = m_appState->lookupBNpcName(data->nameId) + (data->nonpop ? i18n(" (Nonpop)") : QString());
                    }
                    dropinItem->row = j;
                    dropinItem->data = QVariant::fromValue(&dropInObject);
                    dropinLayerItem->children.push_back(dropinItem);
                }
            }
        }
    }
}
