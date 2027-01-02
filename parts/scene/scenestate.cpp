// SPDX-FileCopyrightText: 2025 Joshua Goins <josh@redstrate.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "scenestate.h"

#include <KLocalizedString>

#include "animation.h"
#include "filecache.h"
#include "settings.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonObject>

using namespace Qt::StringLiterals;

SceneState::SceneState(FileCache &cache, QObject *parent)
    : QObject(parent)
    , m_cache(cache)
{
    // ENPC
    {
        const auto exhFile = m_cache.read(QStringLiteral("exd/enpcresident.exh"));
        if (exhFile.size == 0) {
            qWarning() << "Failed to read exd/epncresident.exh";
        } else {
            const auto exh = physis_exh_parse(cache.platform(), exhFile);
            if (!exh.p_ptr) {
                qWarning() << "Failed to parse exd/enpcresident.exh";
            } else {
                m_enpcResidentSheet = m_cache.readExcelSheet(QStringLiteral("ENpcResident"), &exh, getLanguage());
            }
            physis_exh_free(&exh);
        }
    }

    // EOBJ
    {
        const auto exhFile = m_cache.read(QStringLiteral("exd/eobjname.exh"));
        if (exhFile.size == 0) {
            qWarning() << "Failed to read exd/eobjname.exh";
        } else {
            const auto exh = physis_exh_parse(cache.platform(), exhFile);
            if (!exh.p_ptr) {
                qWarning() << "Failed to parse exd/eobjname.exh";
            } else {
                m_eobjNameSheet = m_cache.readExcelSheet(QStringLiteral("EObjName"), &exh, getLanguage());
            }
            physis_exh_free(&exh);
        }
    }

    // BNPC
    {
        const auto exhFile = m_cache.read(QStringLiteral("exd/bnpcname.exh"));
        if (exhFile.size == 0) {
            qWarning() << "Failed to read exd/bnpcname.exh";
        } else {
            const auto exh = physis_exh_parse(cache.platform(), exhFile);
            if (!exh.p_ptr) {
                qWarning() << "Failed to parse exd/bnpcname.exh";
            } else {
                m_bnpcNameSheet = m_cache.readExcelSheet(QStringLiteral("BNpcName"), &exh, getLanguage());
            }
            physis_exh_free(&exh);
        }
    }

    // Fate
    {
        const auto exhFile = m_cache.read(QStringLiteral("exd/fate.exh"));
        if (exhFile.size == 0) {
            qWarning() << "Failed to read exd/fate.exh";
        } else {
            const auto exh = physis_exh_parse(cache.platform(), exhFile);
            if (!exh.p_ptr) {
                qWarning() << "Failed to parse exd/fate.exh";
            } else {
                m_fateSheet = m_cache.readExcelSheet(QStringLiteral("Fate"), &exh, getLanguage());
            }
            physis_exh_free(&exh);
        }
    }

    // Level
    {
        const auto exhFile = m_cache.read(QStringLiteral("exd/level.exh"));
        if (exhFile.size == 0) {
            qWarning() << "Failed to read exd/level.exh";
        } else {
            const auto exh = physis_exh_parse(cache.platform(), exhFile);
            if (!exh.p_ptr) {
                qWarning() << "Failed to parse exd/level.exh";
            } else {
                m_levelSheet = m_cache.readExcelSheet(QStringLiteral("Level"), &exh, getLanguage());
            }
            physis_exh_free(&exh);
        }
    }

    // GimmickRect
    {
        const auto exhFile = m_cache.read(QStringLiteral("exd/gimmickrect.exh"));
        if (exhFile.size == 0) {
            qWarning() << "Failed to read exd/gimmickrect.exh";
        } else {
            const auto exh = physis_exh_parse(cache.platform(), exhFile);
            if (!exh.p_ptr) {
                qWarning() << "Failed to parse exd/gimmickrect.exh";
            } else {
                m_gimmickRectSheet = m_cache.readExcelSheet(QStringLiteral("GimmickRect"), &exh, getLanguage());
            }
            physis_exh_free(&exh);
        }
    }
}

SceneState::~SceneState()
{
    physis_sqpack_free_excel_sheet(&m_bnpcNameSheet);
    physis_sqpack_free_excel_sheet(&m_eobjNameSheet);
    physis_sqpack_free_excel_sheet(&m_enpcResidentSheet);
}

ObjectScene::~ObjectScene()
{
    physis_sgb_free(&sgb);
    for (const auto &lgb : lgbFiles | std::views::values) {
        physis_lgb_free(&lgb);
    }
    for (const auto &material : cachedMaterials | std::views::values) {
        physis_mtrl_free(&material);
    }
}

void ObjectScene::load(FileCache &cache, const physis_ScnSection &section)
{
    basePath = QString::fromStdString(section.general.bg_path);

    QString bgPath = QStringLiteral("%1/bgplate/").arg(section.general.bg_path);

    terrainPath = bgPath + QStringLiteral("terrain.tera");
    const auto tera_buffer = cache.read(terrainPath);
    if (tera_buffer.size > 0) {
        terrain = physis_terrain_parse(cache.platform(), tera_buffer);
    }
    svbPath = QString::fromStdString(section.general.svb_path);
    lcbPath = QString::fromStdString(section.general.lcb_path);

    const auto loadLgb = [this, &cache](const char *path) {
        const auto bg_buffer = cache.read(QString::fromStdString(path));
        if (bg_buffer.size > 0) {
            const auto lgb = physis_lgb_parse(cache.platform(), bg_buffer);
            if (lgb.num_chunks > 0) {
                lgbFiles.emplace_back(QString::fromStdString(path), lgb);
            }
        }
    };

    for (uint32_t i = 0; i < section.num_lgb_paths; i++) {
        loadLgb(section.lgb_paths[i]);
    }

    for (uint32_t i = 0; i < section.num_layer_groups; i++) {
        embeddedLgbs.push_back(section.layer_groups[i]);
    }

    for (uint32_t i = 0; i < section.timelines.timeline_count; i++) {
        embeddedTimelines.push_back(section.timelines.timelines[i]);
    }

    for (uint32_t i = 0; i < section.action_descriptors.descriptor_count; i++) {
        actionDescriptors.push_back(section.action_descriptors.descriptors[i]);
    }

    for (uint32_t i = 0; i < section.layer_sets.layer_set_count; i++) {
        layerSets.push_back(section.layer_sets.layer_sets[i]);
    }

    for (uint32_t i = 0; i < section.num_env_spaces; i++) {
        envSpaces.push_back(section.env_spaces[i]);
    }

    // Process nested shared groups
    for (const auto &lgb : lgbFiles | std::views::values) {
        for (uint32_t i = 0; i < lgb.num_chunks; i++) {
            for (uint32_t j = 0; j < lgb.chunks[i].num_layers; j++) {
                const auto layer = lgb.chunks[i].layers[j];
                for (uint32_t h = 0; h < layer.num_objects; h++) {
                    if (layer.objects[h].data.tag == physis_LayerEntry::Tag::SharedGroup) {
                        processSharedGroup(cache,
                                           layer.objects[h].instance_id,
                                           layer.id,
                                           layer.objects[h].transform,
                                           layer.objects[h].data.shared_group._0.asset_path);
                    }
                }
            }
        }
    }

    for (const auto layerGroup : embeddedLgbs) {
        processScnLayerGroup(cache, layerGroup);
    }

    animation = Animation(*this);
}

void SceneState::load(FileCache &cache, const physis_ScnSection &section, const int territoryTypeHint, const int contentFinderConditionHint)
{
    rootScene.load(cache, section);

    if (section.general.lcb_path) {
        const auto buffer = cache.read(QString::fromStdString(section.general.lcb_path));
        if (buffer.size > 0) {
            loadedLcb = physis_lcb_parse(cache.platform(), buffer);
        }
    }

    // Load terrain and bg by default
    for (int i = 0; i < rootScene.terrain.num_plates; i++) {
        visibleTerrainPlates.push_back(i);
    }

    std::optional<uint32_t> idealLayerSet;

    // First, find the ideal layer set based on territory type + content finder condition.
    for (uint32_t i = 0; i < section.layer_sets.layer_set_count; i++) {
        if (section.layer_sets.layer_sets[i].territory_type_id == territoryTypeHint
            && section.layer_sets.layer_sets[i].content_finder_condition_id == contentFinderConditionHint) {
            idealLayerSet = section.layer_sets.layer_sets[i].id;
            break;
        }
    }

    // If that fails, just tyr the territory type.
    if (!idealLayerSet) {
        for (uint32_t i = 0; i < section.layer_sets.layer_set_count; i++) {
            if (section.layer_sets.layer_sets[i].territory_type_id == territoryTypeHint) {
                idealLayerSet = section.layer_sets.layer_sets[i].id;
                break;
            }
        }
    }

    if (!idealLayerSet) {
        qWarning() << "Did not find a layer set that matched our criteria. Layer visibility will be negatively affected!";
    }

    const auto checkLayer = [this, &idealLayerSet](const auto &layer) {
        if (!layer.active) {
            return;
        }

        if (idealLayerSet) {
            std::span layerSetIds(layer.layer_set_referenced_list.layer_set_ids, layer.layer_set_referenced_list.layer_set_id_count);
            switch (layer.layer_set_referenced_list.referenced_type) {
            case LayerSetReferencedType::All:
                break;
            case LayerSetReferencedType::Include:
                if (std::ranges::find(layerSetIds, idealLayerSet) == layerSetIds.end()) {
                    return;
                }
                break;
            case LayerSetReferencedType::Exclude:
                if (std::ranges::find(layerSetIds, idealLayerSet) != layerSetIds.end()) {
                    return;
                }
                break;
            case LayerSetReferencedType::Undetermined:
            default:
                return;
            }
        }

        // TODO: how can we stop showing quest-specific layers?

        // Skip festival-specific layers
        if (layer.festival_id == 0) {
            visibleLayerIds.push_back(layer.id);
        }
    };

    for (const auto &lgb : rootScene.lgbFiles | std::views::values) {
        for (uint32_t i = 0; i < lgb.num_chunks; i++) {
            for (uint32_t j = 0; j < lgb.chunks[i].num_layers; j++) {
                checkLayer(lgb.chunks[i].layers[j]);
            }
        }
    }

    for (const auto &lgb : rootScene.embeddedLgbs) {
        for (uint32_t j = 0; j < lgb.layer_count; j++) {
            checkLayer(lgb.layers[j]);
        }
    }

    processLongestAnimationTime(rootScene);
}

void SceneState::loadDropIn(const QString &path)
{
    QFile f(path);
    if (f.open(QIODevice::ReadOnly)) {
        QJsonDocument document = QJsonDocument::fromJson(f.readAll());
        auto obj = document.object();
        if (obj.contains("appends"_L1)) {
            for (const auto &name : rootScene.lgbFiles | std::views::keys) {
                if (name == obj["appends"_L1]) {
                    DropIn dropIn{};
                    dropIn.appends = name;

                    for (const auto &jsonLayer : obj["layers"_L1].toArray()) {
                        const auto &jsonLayerObj = jsonLayer.toObject();

                        DropInLayer layer;
                        layer.name = jsonLayerObj["name"_L1].toString();

                        for (const auto &jsonObj : jsonLayerObj["objects"_L1].toArray()) {
                            const auto &jsonObjObj = jsonObj.toObject();

                            DropInObject obj{};
                            obj.instanceId = jsonObjObj["instance_id"_L1].toInteger();
                            obj.position[0] = jsonObjObj["position"_L1]["x"_L1].toDouble();
                            obj.position[1] = jsonObjObj["position"_L1]["y"_L1].toDouble();
                            obj.position[2] = jsonObjObj["position"_L1]["z"_L1].toDouble();
                            obj.rotation = jsonObjObj["rotation"_L1].toDouble();

                            const auto &jsonData = jsonObjObj["data"_L1].toObject();
                            const auto &jsonType = jsonData["type"_L1].toString();
                            if (jsonType == "gathering_point"_L1) {
                                DropInGatheringPoint gatheringPoint{};
                                gatheringPoint.baseId = jsonData["base_id"_L1].toInteger();

                                obj.data = gatheringPoint;
                            } else if (jsonType == "battle_npc"_L1) {
                                DropInBattleNpc battleNpc{};
                                battleNpc.baseId = jsonData["base_id"_L1].toInteger();
                                battleNpc.nameId = jsonData["name_id"_L1].toInteger();
                                battleNpc.hp = jsonData["hp"_L1].toInteger();
                                battleNpc.level = jsonData["level"_L1].toInt();
                                battleNpc.nonpop = jsonData["nonpop"_L1].toBool();
                                battleNpc.aggressionMode = jsonData["aggression_mode"_L1].toInteger();
                                battleNpc.gimmickId = jsonData["gimmick_id"_L1].toInteger();
                                battleNpc.maxLinks = jsonData["max_links"_L1].toInteger();
                                battleNpc.linkFamily = jsonData["link_family"_L1].toInteger();
                                battleNpc.linkRange = jsonData["link_range"_L1].toInteger();

                                obj.data = battleNpc;
                            } else {
                                qWarning() << "Unknown drop-in object type:" << jsonType;
                            }

                            layer.objects.push_back(obj);
                        }

                        dropIn.layers.push_back(layer);
                    }

                    rootScene.dropIns.emplace_back(path, dropIn);
                }
            }
        }
    }
}

void SceneState::saveDropIns()
{
    for (const auto &[path, dropIn] : rootScene.dropIns) {
        QJsonObject dropInObj;
        dropInObj["appends"_L1] = dropIn.appends;

        QJsonArray layerArray;
        for (const auto &layer : dropIn.layers) {
            QJsonObject layerObj;
            layerObj["name"_L1] = layer.name;

            QJsonArray objArray;
            for (const auto &object : layer.objects) {
                QJsonObject objObj;
                objObj["instance_id"_L1] = static_cast<qint64>(object.instanceId);
                objObj["position"_L1] = QJsonObject{
                    {"x"_L1, object.position[0]},
                    {"y"_L1, object.position[1]},
                    {"z"_L1, object.position[2]},
                };
                objObj["rotation"_L1] = object.rotation;

                if (const auto data = std::get_if<DropInGatheringPoint>(&object.data)) {
                    objObj["data"_L1] = QJsonObject{
                        {"type"_L1, "gathering_point"_L1},
                        {"base_id"_L1, static_cast<qint64>(data->baseId)},
                    };
                } else if (const auto data = std::get_if<DropInBattleNpc>(&object.data)) {
                    objObj["data"_L1] = QJsonObject{
                        {"type"_L1, "battle_npc"_L1},
                        {"base_id"_L1, static_cast<qint64>(data->baseId)},
                        {"name_id"_L1, static_cast<qint64>(data->nameId)},
                        {"hp"_L1, static_cast<qint64>(data->hp)},
                        {"level"_L1, static_cast<qint64>(data->level)},
                        {"nonpop"_L1, data->nonpop},
                        {"aggression_mode"_L1, static_cast<qint64>(data->aggressionMode)},
                        {"gimmick_id"_L1, static_cast<qint64>(data->gimmickId)},
                        {"max_links"_L1, static_cast<qint64>(data->maxLinks)},
                        {"link_family"_L1, static_cast<qint64>(data->linkFamily)},
                        {"link_range"_L1, static_cast<qint64>(data->linkRange)},
                    };
                }

                objArray.push_back(objObj);
            }

            layerObj["objects"_L1] = objArray;

            layerArray.push_back(layerObj);
        }

        dropInObj["layers"_L1] = layerArray;

        QJsonDocument document(dropInObj);
        QFile f(path);
        if (f.open(QIODevice::WriteOnly)) {
            f.write(document.toJson());
        }
    }
}

void SceneState::clear()
{
    rootScene = ObjectScene{};
    visibleLayerIds.clear();
    selectedObject.reset();
    selectedLayer.reset();
    selectedTimeline.reset();
    selectedAction.reset();
    selectedLgb.reset();
    selectedTera.reset();
    selectedDropInObject.reset();
    visibleTerrainPlates.clear();
    loadedLcb = {};
}

void SceneState::showAll()
{
    showAllInScene(rootScene);

    Q_EMIT visibleLayerIdsChanged();
}

std::optional<AABB> SceneState::checkLightBoundingBox(const uint32_t id, const uint32_t sgbId) const
{
    for (uint32_t i = 0; i < loadedLcb.lcc_count; i++) {
        for (uint32_t j = 0; j < loadedLcb.lccs[i].num_entries; j++) {
            const auto &entry = loadedLcb.lccs[i].entries[j];

            // SGB light case
            // FIXME: might not be correct after porting??
            if (entry.instance_id == sgbId && entry.members[0] == id) {
                return AABB{
                    .min = {entry.min[0], entry.min[1], entry.min[2]},
                    .max = {entry.max[0], entry.max[1], entry.max[2]},
                };
            }

            // Normal light case
            if (entry.instance_id == id) {
                return AABB{
                    .min = {entry.min[0], entry.min[1], entry.min[2]},
                    .max = {entry.max[0], entry.max[1], entry.max[2]},
                };
            }
        }
    }

    return {};
}

QString SceneState::lookupENpcName(const uint32_t id) const
{
    if (m_enpcResidentSheet.p_ptr) {
        const auto row = physis_excel_get_row(&m_enpcResidentSheet, id);
        if (row.columns && strlen(row.columns[0].string._0) > 0) {
            QString name = QString::fromStdString(row.columns[0].string._0);
            physis_free_row(&row, m_enpcResidentSheet.pages[0].column_count);
            return name;
        }
        physis_free_row(&row, m_enpcResidentSheet.pages[0].column_count);
    }
    return i18n("Event NPC");
}

QString SceneState::lookupEObjName(const uint32_t id) const
{
    if (m_eobjNameSheet.p_ptr) {
        const auto row = physis_excel_get_row(&m_eobjNameSheet, id);
        if (row.columns && strlen(row.columns[0].string._0) > 0) {
            QString name = QString::fromStdString(row.columns[0].string._0);
            physis_free_row(&row, m_eobjNameSheet.pages[0].column_count);
            return name;
        }
        physis_free_row(&row, m_eobjNameSheet.pages[0].column_count);
    }
    return i18n("Event Object");
}

QString SceneState::lookupBNpcName(const uint32_t id) const
{
    if (m_bnpcNameSheet.p_ptr) {
        const auto row = physis_excel_get_row(&m_bnpcNameSheet, id);
        if (row.columns && strlen(row.columns[0].string._0) > 0) {
            QString name = QString::fromStdString(row.columns[0].string._0);
            physis_free_row(&row, m_bnpcNameSheet.pages[0].column_count);
            return name;
        }
        physis_free_row(&row, m_bnpcNameSheet.pages[0].column_count);
    }
    return i18n("Battle NPC");
}

std::optional<uint32_t> SceneState::lookupFateEventRange(const uint32_t id) const
{
    if (m_fateSheet.p_ptr) {
        for (uint32_t i = 0; i < m_fateSheet.page_count; i++) {
            for (uint32_t j = 0; j < m_fateSheet.pages[i].entry_count; j++) {
                // Location column
                if (m_fateSheet.pages[i].entries[j].subrows[0].columns[9].u_int32._0 == id) {
                    return m_fateSheet.pages[i].entries[j].row_id;
                }
            }
        }
    }
    return {};
}

std::optional<uint32_t> SceneState::lookupEventEventRange(uint32_t id) const
{
    if (m_levelSheet.p_ptr) {
        for (uint32_t i = 0; i < m_levelSheet.page_count; i++) {
            for (uint32_t j = 0; j < m_levelSheet.pages[i].entry_count; j++) {
                if (m_levelSheet.pages[i].entries[j].row_id == id) {
                    const auto eventId = m_levelSheet.pages[i].entries[j].subrows[0].columns[8].u_int32._0;
                    if (eventId != 0) {
                        return eventId;
                    }
                }
            }
        }
    }
    return {};
}

std::optional<uint32_t> SceneState::lookupGimmickRectEventRange(const uint32_t id) const
{
    if (m_gimmickRectSheet.p_ptr) {
        for (uint32_t i = 0; i < m_gimmickRectSheet.page_count; i++) {
            for (uint32_t j = 0; j < m_gimmickRectSheet.pages[i].entry_count; j++) {
                // Location column
                if (m_gimmickRectSheet.pages[i].entries[j].subrows[0].columns[0].u_int32._0 == id) {
                    return m_gimmickRectSheet.pages[i].entries[j].row_id;
                }
            }
        }
    }
    return {};
}
float SceneState::longestAnimationTime() const
{
    return m_longestAnimationTime;
}

void SceneState::updateAllAnimations(const float time)
{
    processUpdateAnimation(rootScene, time);
}

FileCache &SceneState::cache() const
{
    return m_cache;
}

void SceneState::processLongestAnimationTime(const ObjectScene &scene)
{
    m_longestAnimationTime = std::max(m_longestAnimationTime, scene.animation.duration());

    for (const auto &nestedScene : scene.nestedScenes | std::views::values) {
        processLongestAnimationTime(nestedScene);
    }
}

void SceneState::processUpdateAnimation(ObjectScene &scene, const float time)
{
    scene.animation.update(scene, time);

    for (auto &nestedScene : scene.nestedScenes | std::views::values) {
        processUpdateAnimation(nestedScene, time);
    }
}

void SceneState::showAllInScene(const ObjectScene &scene)
{
    for (const auto &lgb : scene.lgbFiles | std::views::values) {
        for (uint32_t i = 0; i < lgb.num_chunks; i++) {
            for (uint32_t j = 0; j < lgb.chunks[i].num_layers; j++) {
                visibleLayerIds.push_back(lgb.chunks[i].layers[j].id);
            }
        }
    }

    for (const auto &layerGroup : scene.embeddedLgbs) {
        for (uint32_t i = 0; i < layerGroup.layer_count; i++) {
            visibleLayerIds.push_back(layerGroup.layers[i].id);
        }
    }

    for (const auto &nestedScene : scene.nestedScenes | std::views::values) {
        showAllInScene(nestedScene);
    }
}

Transformation ObjectScene::locateGameObject(const uint32_t instanceId) const
{
    // TODO: support everything else within ObjectScene, nested transforms etc

    for (const auto &lgb : lgbFiles | std::views::values) {
        for (uint32_t i = 0; i < lgb.num_chunks; i++) {
            for (uint32_t j = 0; j < lgb.chunks[i].num_layers; j++) {
                for (uint32_t z = 0; z < lgb.chunks[i].layers[j].num_objects; z++) {
                    if (lgb.chunks[i].layers[j].objects[z].instance_id == instanceId) {
                        return lgb.chunks[i].layers[j].objects[z].transform;
                    }
                }
            }
        }
    }

    return {};
}

Transformation ObjectScene::locateGameObjectByBaseId(const uint32_t baseId) const
{
    // TODO: support everything else within ObjectScene, nested transforms etc

    for (const auto &lgb : lgbFiles | std::views::values) {
        for (uint32_t i = 0; i < lgb.num_chunks; i++) {
            for (uint32_t j = 0; j < lgb.chunks[i].num_layers; j++) {
                for (uint32_t z = 0; z < lgb.chunks[i].layers[j].num_objects; z++) {
                    if (lgb.chunks[i].layers[j].objects[z].data.tag != physis_LayerEntry::Tag::EventObject) {
                        continue;
                    }

                    if (lgb.chunks[i].layers[j].objects[z].data.event_object._0.parent_data.base_id == baseId) {
                        return lgb.chunks[i].layers[j].objects[z].transform;
                    }
                }
            }
        }
    }

    return {};
}

bool ObjectScene::isSgb() const
{
    return sgb.section_count > 0;
}

void ObjectScene::processSharedGroup(FileCache &cache,
                                     const uint32_t instanceId,
                                     const uint32_t layerId,
                                     const Transformation &transformation,
                                     const char *path)
{
    const auto sgbFile = cache.read(QString::fromStdString(path));
    if (sgbFile.size == 0) {
        // NOTE: this silently fails for now because korean festival SGBs triggers this way too easily
        return;
    }

    const auto sgb = physis_sgb_parse(cache.platform(), sgbFile);
    if (!sgb.sections) {
        qWarning() << "Failed to parse" << path;
        return;
    }

    // TODO: load more than one section?
    nestedScenes[instanceId].load(cache, sgb.sections[0]);
    nestedScenes[instanceId].transformation = transformation;
    nestedScenes[instanceId].sgb = sgb;
    nestedScenes[instanceId].originatingSgbLayerId = layerId;
    nestedScenes[instanceId].originatingSgbId = instanceId;
}

void ObjectScene::processScnLayerGroup(FileCache &cache, const physis_ScnLayerGroup &group)
{
    for (uint32_t j = 0; j < group.layer_count; j++) {
        const auto layer = group.layers[j];
        for (uint32_t h = 0; h < layer.num_objects; h++) {
            if (layer.objects[h].data.tag == physis_LayerEntry::Tag::SharedGroup) {
                processSharedGroup(cache, layer.objects[h].instance_id, layer.id, layer.objects[h].transform, layer.objects[h].data.shared_group._0.asset_path);
            }
        }
    }
}
