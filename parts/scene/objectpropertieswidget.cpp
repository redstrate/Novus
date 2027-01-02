// SPDX-FileCopyrightText: 2025 Joshua Goins <josh@redstrate.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "objectpropertieswidget.h"

#include "booledit.h"
#include "collapsesection.h"
#include "coloredit.h"
#include "pathedit.h"
#include "scenestate.h"
#include "vec3edit.h"

#include <KLocalizedString>
#include <QCheckBox>

#include <QFormLayout>
#include <QLineEdit>
#include <QTableWidget>
#include <QVBoxLayout>

#include <glm/gtc/type_ptr.hpp>

#include "enumedit.h"
#include "exceledit.h"
#include "filetypes.h"
#include "floatedit.h"
#include "kawari.hpp"
#include "objectidedit.h"
#include "uintedit.h"
#include "utility.h"
#include "vec2edit.h"

#include <QLabel>

ObjectPropertiesWidget::ObjectPropertiesWidget(SceneState *appState, QWidget *parent)
    : QScrollArea(parent)
    , m_appState(appState)
{
    setWidgetResizable(true);

    const auto layoutHolder = new QWidget();
    setWidget(layoutHolder);

    m_layout = new QVBoxLayout();
    m_layout->setAlignment(Qt::AlignTop);
    m_layout->setSizeConstraints(QLayout::SetMinAndMaxSize, QLayout::SetMinAndMaxSize);
    layoutHolder->setLayout(m_layout);

    connect(appState, &SceneState::selectionChanged, this, [this] {
        resetSections();
        if (m_appState->selectedObject) {
            refreshObjectData(*m_appState->selectedObject.value());
        }
        if (m_appState->selectedLayer) {
            refreshLayerData(*m_appState->selectedLayer.value());
        }
        if (m_appState->selectedTimeline) {
            refreshTimelineData(*m_appState->selectedTimeline.value());
        }
        if (m_appState->selectedAction) {
            refreshActionData(*m_appState->selectedAction.value());
        }
        if (m_appState->selectedLgb) {
            refreshLgbData(m_appState->selectedLgb.value());
        }
        if (m_appState->selectedTera) {
            refreshTeraData(m_appState->selectedTera.value());
        }
        if (m_appState->selectedDropInObject) {
            refreshDropInData(m_appState->selectedDropInObject.value());
        }
        if (m_appState->selectedPlate) {
            refreshPlateData(m_appState->selectedPlate.value());
        }
        if (m_appState->selectedLayerSet) {
            refreshLayerSetData(*m_appState->selectedLayerSet.value());
        }
        if (m_appState->selectedEnvSpace) {
            refreshEnvSpaceData(*m_appState->selectedEnvSpace.value());
        }
        if (m_appState->selectedLcb) {
            refreshLcbData(m_appState->selectedLcb.value());
        }
        if (m_appState->selectedSvb) {
            refreshSvbData(m_appState->selectedSvb.value());
        }
    });
}

void ObjectPropertiesWidget::resetSections()
{
    for (const auto section : m_sections) {
        m_layout->removeWidget(section);
        delete section;
    }
    m_sections.clear();
}

void ObjectPropertiesWidget::refreshObjectData(physis_InstanceObject &object)
{
    addCommonSection(object);

    switch (object.data.tag) {
    case physis_LayerEntry::Tag::BgPart:
        addBgPartSection(object.data.bg_part._0);
        break;
    case physis_LayerEntry::Tag::Light:
        addLightSection(object.data.light._0);
        break;
    case physis_LayerEntry::Tag::Vfx:
        addVfxSection(object.data.vfx._0);
        break;
    case physis_LayerEntry::Tag::EventObject:
        addEventObjectSection(object.data.event_object._0);
        break;
    case physis_LayerEntry::Tag::PopRange:
        addPopRangeSection(object.data.pop_range._0);
        break;
    case physis_LayerEntry::Tag::EventNpc:
        addEventNpcSection(object.data.event_npc._0);
        break;
    case physis_LayerEntry::Tag::MapRange:
        addMapRangeSection(object.data.map_range._0);
        break;
    case physis_LayerEntry::Tag::SharedGroup:
        addSharedGroupSection(object.data.shared_group._0);
        break;
    case physis_LayerEntry::Tag::Aetheryte:
        addAetheryteSection(object.data.aetheryte._0);
        break;
    case physis_LayerEntry::Tag::ExitRange:
        addExitRangeSection(object.data.exit_range._0);
        break;
    case physis_LayerEntry::Tag::EventRange:
        addEventRangeSection(object.instance_id, object.data.event_range._0);
        break;
    case physis_LayerEntry::Tag::ChairMarker:
        addChairMarkerSection(object.data.chair_marker._0);
        break;
    case physis_LayerEntry::Tag::PrefetchRange:
        addPrefetchRangeSection(object.data.prefetch_range._0);
        break;
    case physis_LayerEntry::Tag::EnvSet:
        addEnvSetSection(object.data.env_set._0);
        break;
    case physis_LayerEntry::Tag::EnvLocation:
        addEnvLocationSection(object.data.env_location._0);
        break;
    case physis_LayerEntry::Tag::Sound:
        addSoundSection(object.data.sound._0);
        break;
    case physis_LayerEntry::Tag::CollisionBox:
        addCollisionBoxSection(object.data.collision_box._0);
        break;
    case physis_LayerEntry::Tag::DoorRange:
        addDoorRangeSection(object.data.door_range._0);
        break;
    case physis_LayerEntry::Tag::LineVFX:
        addLineVFXSection(object.data.line_vfx._0);
        break;
    case physis_LayerEntry::Tag::Treasure:
        addTreasureSection(object.data.treasure._0);
        break;
    case physis_LayerEntry::Tag::TargetMarker:
        addTargetMarkerSection(object.data.target_marker._0);
        break;
    case physis_LayerEntry::Tag::CullingBox:
        addCullingBoxSection(object.data.culling_box._0);
        break;
    case physis_LayerEntry::Tag::ClickableRange:
        addClickableRangeSection(object.data.clickable_range._0);
        break;
    case physis_LayerEntry::Tag::BattleNpc:
        addBattleNpcSection(object.data.battle_npc._0);
        break;
    case physis_LayerEntry::Tag::Decal:
        addDecalSection(object.data.decal._0);
        break;
    case physis_LayerEntry::Tag::VolumetricCloud:
        addVolumetricCloudSection(object.data.volumetric_cloud._0);
        break;
    case physis_LayerEntry::Tag::ShowHideRange:
        addShowHideRangeSection(object.data.show_hide_range._0);
        break;
    case physis_LayerEntry::Tag::EventEffectRange:
        addEventEffectRangeSection(object.data.event_effect_range._0);
        break;
    case physis_LayerEntry::Tag::WaterRange:
        addWaterRangeSection(object.data.water_range._0);
        break;
    case physis_LayerEntry::Tag::GameContentsRange:
        addGameContentsRangeSection(object.data.game_contents_range._0);
        break;
    case physis_LayerEntry::Tag::FateRange:
        addFateRangeSection(object.data.fate_range._0);
        break;
    case physis_LayerEntry::Tag::ClientPath:
        addClientPathSection(object.data.client_path._0);
        break;
    case physis_LayerEntry::Tag::SphereCastRange:
        addSphereCastRangeSection();
        break;
    case physis_LayerEntry::Tag::Weapon:
        addWeaponSection(object.data.weapon._0);
        break;
    case physis_LayerEntry::Tag::CloudRange:
        addCloudRangeSection(object.data.cloud_range._0);
        break;
    case physis_LayerEntry::Tag::PositionMarker:
        addPositionMarkerSection(object.data.position_marker._0);
        break;
    default:
        break;
    }
}

void ObjectPropertiesWidget::refreshLayerData(physis_Layer &layer)
{
    const auto section = new CollapseSection(i18n("Layer"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto nameEdit = new QLineEdit();
    nameEdit->setText(QString::fromStdString(layer.name));
    nameEdit->setReadOnly(true);
    layout->addRow(i18n("Name"), nameEdit);

    const auto visibleEdit = new BoolEdit();
    visibleEdit->setValue(layer.active);
    layout->addRow(i18n("Visible"), visibleEdit);

    const auto idEdit = new QLineEdit();
    idEdit->setText(QString::number(layer.id));
    idEdit->setReadOnly(true);
    layout->addRow(i18n("ID"), idEdit);

    const auto festivalIdEdit = new QLineEdit();
    festivalIdEdit->setText(QString::number(layer.festival_id));
    festivalIdEdit->setReadOnly(true);
    layout->addRow(i18n("Festival ID"), festivalIdEdit);

    const auto festivalPhaseEdit = new QLineEdit();
    festivalPhaseEdit->setText(QString::number(layer.festival_phase_id));
    festivalPhaseEdit->setReadOnly(true);
    layout->addRow(i18n("Festival Phase"), festivalPhaseEdit);
}

void ObjectPropertiesWidget::refreshTimelineData(const physis_ScnTimeline &timeline)
{
    const auto section = new CollapseSection(i18n("Timeline"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    layout->setSpacing(0);
    section->setLayout(layout);

    const auto instanceWidget = new QTableWidget();
    instanceWidget->setColumnCount(2);
    instanceWidget->setRowCount(timeline.instance_count);
    instanceWidget->setHorizontalHeaderLabels({i18n("Instance ID"), i18n("TMAC Time")});
    instanceWidget->setEditTriggers(QTableWidget::NoEditTriggers);
    layout->addWidget(instanceWidget);

    for (uint32_t i = 0; i < timeline.instance_count; i++) {
        const auto instance = timeline.instances[i];

        instanceWidget->setItem(i, 0, new QTableWidgetItem(QString::number(instance.instance_id)));
        instanceWidget->setItem(i, 1, new QTableWidgetItem(QString::number(instance.tmac_time)));
    }
}

void ObjectPropertiesWidget::refreshActionData(const ScnSGActionControllerDescriptor &action)
{
    const auto section = new CollapseSection(i18n("Action"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto typeEdit = new EnumEdit<ScnSGActionControllerDescriptor::Tag>();
    typeEdit->setValue(action.tag);
    typeEdit->setEnabled(false);
    layout->addRow(i18n("Type"), typeEdit);

    switch (action.tag) {
    case ScnSGActionControllerDescriptor::Tag::Door: {
        const auto &door = action.door._0;

        const auto doorObjectId0Edit = new ObjectIdEdit(m_appState);
        doorObjectId0Edit->setObjectId(door.door_object_0);
        layout->addRow(i18n("Door Object 0"), doorObjectId0Edit);

        const auto doorObjectId1Edit = new ObjectIdEdit(m_appState);
        doorObjectId1Edit->setObjectId(door.door_object_1);
        layout->addRow(i18n("Doro Object 1"), doorObjectId1Edit);

        const auto doorTypeEdit = new QLineEdit();
        doorTypeEdit->setText(QString::number(door.door_type));
        doorTypeEdit->setReadOnly(true);
        layout->addRow(i18n("Door Type"), doorTypeEdit);

        const auto maxRotationEdit = new QLineEdit();
        maxRotationEdit->setText(QString::number(door.max_rotation));
        maxRotationEdit->setReadOnly(true);
        layout->addRow(i18n("Max Rotation"), maxRotationEdit);

        const auto maxTranslationEdit = new QLineEdit();
        maxTranslationEdit->setText(QString::number(door.max_translation));
        maxTranslationEdit->setReadOnly(true);
        layout->addRow(i18n("Max Translation"), maxTranslationEdit);

        const auto sound0IdEdit = new ObjectIdEdit(m_appState);
        sound0IdEdit->setObjectId(door.sound_0);
        layout->addRow(i18n("Sound Id 0"), sound0IdEdit);

        const auto sound1IdEdit = new ObjectIdEdit(m_appState);
        sound1IdEdit->setObjectId(door.sound_1);
        layout->addRow(i18n("Sound Id 1"), sound1IdEdit);

        const auto doorObjectId2Edit = new ObjectIdEdit(m_appState);
        doorObjectId2Edit->setObjectId(door.door_object_2);
        layout->addRow(i18n("Door Object 2"), doorObjectId2Edit);

        const auto doorObjectId3Edit = new ObjectIdEdit(m_appState);
        doorObjectId3Edit->setObjectId(door.door_object_3);
        layout->addRow(i18n("Door Object 3"), doorObjectId3Edit);
    } break;
    case ScnSGActionControllerDescriptor::Tag::Rotation: {
        const auto &rotation = action.rotation._0;

        const auto bgPartIdEdit = new ObjectIdEdit(m_appState);
        bgPartIdEdit->setObjectId(rotation.bg_part_id);
        layout->addRow(i18n("BG Part ID"), bgPartIdEdit);

        const auto vfxChildId1Edit = new ObjectIdEdit(m_appState);
        vfxChildId1Edit->setObjectId(rotation.vfx_child1_id);
        layout->addRow(i18n("VFX Child 2 ID"), vfxChildId1Edit);

        const auto vfxChildId2Edit = new ObjectIdEdit(m_appState);
        vfxChildId2Edit->setObjectId(rotation.vfx_child_2_id);
        layout->addRow(i18n("VFX Child 1 ID"), vfxChildId2Edit);

        const auto rotationAxisEdit = new EnumEdit<RotationAxis>();
        rotationAxisEdit->setValue(rotation.axis);
        rotationAxisEdit->setEnabled(false);
        layout->addRow(i18n("Axis"), rotationAxisEdit);

        const auto durationEdit = new QLineEdit();
        durationEdit->setText(QString::number(rotation.duration));
        durationEdit->setReadOnly(true);
        layout->addRow(i18n("Duration"), durationEdit);

        const auto valueEdit = new QLineEdit();
        valueEdit->setText(QString::number(rotation.value));
        valueEdit->setReadOnly(true);
        layout->addRow(i18n("Value"), valueEdit);
    } break;
    case ScnSGActionControllerDescriptor::Tag::Unknown:
        break;
    }
}

void ObjectPropertiesWidget::refreshLgbData(const QString &path)
{
    const auto section = new CollapseSection(FileTypes::getFiletypeName(NovusFileType::LayerGroupBinary));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto pathWidget = new PathEdit();
    pathWidget->setPath(path);
    layout->addRow(i18n("Path"), pathWidget);
}

void ObjectPropertiesWidget::refreshTeraData(const QString &path)
{
    const auto section = new CollapseSection(FileTypes::getFiletypeName(NovusFileType::Terrain));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto pathWidget = new PathEdit();
    pathWidget->setPath(path);
    layout->addRow(i18n("Path"), pathWidget);
}

void ObjectPropertiesWidget::refreshDropInData(DropInObject *object)
{
    const auto section = new CollapseSection(i18n("Drop-In Object"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto positionEdit = new Vector3Edit(object->position);
    layout->addRow(i18n("Position"), positionEdit);

    const auto idEdit = new UIntEdit(object->instanceId);
    layout->addRow(i18n("Instance ID"), idEdit);

    if (const auto data = std::get_if<DropInGatheringPoint>(&object->data)) {
        const auto baseIdEdit = new ExcelEdit(m_appState, {QStringLiteral("GatheringPoint")}, data->baseId);
        layout->addRow(i18n("Base ID"), baseIdEdit);
    } else if (auto data = std::get_if<DropInBattleNpc>(&object->data)) {
        const auto baseIdEdit = new ExcelEdit(m_appState, {QStringLiteral("BNpcBase")}, data->baseId);
        layout->addRow(i18n("Base ID"), baseIdEdit);

        const auto nameIdEdit = new ExcelEdit(m_appState, {QStringLiteral("BNpcName")}, data->nameId);
        layout->addRow(i18n("Name ID"), nameIdEdit);

        const auto hpEdit = new UIntEdit(data->hp);
        layout->addRow(i18n("HP"), hpEdit);

        const auto levelEdit = new UIntEdit(data->level);
        layout->addRow(i18n("Level"), levelEdit);

        const auto nonPopEdit = new BoolEdit(data->nonpop);
        layout->addRow(i18n("Nonpop"), nonPopEdit);

        const auto aggressionModeEdit = new UIntEdit(data->aggressionMode);
        layout->addRow(i18n("Aggression Mode"), aggressionModeEdit);

        const auto gimmickId = new ObjectIdEdit(m_appState);
        gimmickId->setObjectId(data->gimmickId);
        layout->addRow(i18n("Gimmick Id"), gimmickId);

        const auto maxLinksEdit = new UIntEdit(data->maxLinks);
        layout->addRow(i18n("Max Links"), maxLinksEdit);

        const auto linkFamilyEdit = new UIntEdit(data->linkFamily);
        layout->addRow(i18n("Link Family"), linkFamilyEdit);

        const auto linkRangeEdit = new UIntEdit(data->linkRange);
        layout->addRow(i18n("Link Range"), linkRangeEdit);
    }
}

void ObjectPropertiesWidget::refreshPlateData(const int index)
{
    const auto section = new CollapseSection(i18n("Terrain Plate"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    auto &plate = m_appState->rootScene.terrain.plates[index];

    const auto positionEdit = new Vector2Edit(reinterpret_cast<glm::vec2 &>(plate.position));
    positionEdit->setReadOnly(true);
    layout->addRow(i18n("Position"), positionEdit);

    // TODO: de-duplicate this code
    QString base2Path = m_appState->rootScene.basePath.left(m_appState->rootScene.basePath.lastIndexOf(QStringLiteral("/level/")));
    const QString mdlPath = QStringLiteral("%1/bgplate/%2").arg(base2Path, QString::fromStdString(plate.filename));

    const auto pathEdit = new PathEdit();
    pathEdit->setPath(mdlPath);
    pathEdit->setReadOnly(true);
    layout->addRow(i18n("Asset Path"), pathEdit);
}

void ObjectPropertiesWidget::refreshLayerSetData(physis_ScnLayerSet &layerSet)
{
    const auto section = new CollapseSection(i18n("Layer Set"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto idEdit = new QLineEdit();
    idEdit->setText(QString::number(layerSet.id));
    idEdit->setReadOnly(true);
    layout->addRow(i18n("ID"), idEdit);

    const auto territoryTypeIdEdit = new QLineEdit();
    territoryTypeIdEdit->setText(QString::number(layerSet.territory_type_id));
    territoryTypeIdEdit->setReadOnly(true);
    layout->addRow(i18n("TerritoryType"), territoryTypeIdEdit);

    const auto contentFinderConditionEdit = new QLineEdit();
    contentFinderConditionEdit->setText(QString::number(layerSet.content_finder_condition_id));
    contentFinderConditionEdit->setReadOnly(true);
    layout->addRow(i18n("ContentFinderCondition"), contentFinderConditionEdit);
}

void ObjectPropertiesWidget::refreshEnvSpaceData(physis_ScnEnvSpace &envSpace)
{
    const auto section = new CollapseSection(i18n("Env Space"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto indexEdit = new QLineEdit();
    indexEdit->setText(QString::number(envSpace.index));
    indexEdit->setReadOnly(true);
    layout->addRow(i18n("Index"), indexEdit);

    const auto envLocationIdEdit = new ObjectIdEdit(m_appState);
    envLocationIdEdit->setObjectId(envSpace.env_location_instance_id);
    layout->addRow(i18n("EnvLocation ID"), envLocationIdEdit);

    const auto envbEdit = new PathEdit();
    envbEdit->setPath(QString::fromStdString(envSpace.envb_path));
    connect(envbEdit, &PathEdit::editingFinished, this, [envbEdit, &envSpace] {
        envSpace.envb_path = toCString(envbEdit->path());
    });
    layout->addRow(i18n("Envb Path"), envbEdit);

    const auto essbEdit = new PathEdit();
    essbEdit->setPath(QString::fromStdString(envSpace.essb_path));
    connect(essbEdit, &PathEdit::editingFinished, this, [essbEdit, &envSpace] {
        envSpace.essb_path = toCString(essbEdit->path());
    });
    layout->addRow(i18n("Essb Path"), essbEdit);
}

void ObjectPropertiesWidget::refreshLcbData(const QString &lcb)
{
    const auto section = new CollapseSection(FileTypes::getFiletypeName(NovusFileType::LightClippingBinary));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto pathEdit = new PathEdit();
    pathEdit->setPath(lcb);
    pathEdit->setReadOnly(true);
    layout->addRow(i18n("Path"), pathEdit);
}

void ObjectPropertiesWidget::refreshSvbData(const QString &svb)
{
    const auto section = new CollapseSection(FileTypes::getFiletypeName(NovusFileType::SkyVisibilityBinary));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto pathEdit = new PathEdit();
    pathEdit->setPath(svb);
    pathEdit->setReadOnly(true);
    layout->addRow(i18n("Path"), pathEdit);
}

void ObjectPropertiesWidget::addCommonSection(physis_InstanceObject &object)
{
    const auto section = new CollapseSection(i18n("Common"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto positionEdit = new Vector3Edit(reinterpret_cast<glm::vec3 &>(object.transform.translation));
    layout->addRow(i18n("Position"), positionEdit);

    const auto rotationEdit = new Vector3Edit(reinterpret_cast<glm::vec3 &>(object.transform.rotation));
    layout->addRow(i18n("Rotation"), rotationEdit);

    const auto scaleEdit = new Vector3Edit(reinterpret_cast<glm::vec3 &>(object.transform.scale));
    layout->addRow(i18n("Scale"), scaleEdit);

    const auto idEdit = new UIntEdit(object.instance_id, this);
    layout->addRow(i18n("Instance ID"), idEdit);

    const auto nameEdit = new QLineEdit();
    nameEdit->setText(QString::fromStdString(object.name));
    nameEdit->setReadOnly(true);
    layout->addRow(i18n("Name"), nameEdit);

    const auto centerOnButton = new QPushButton(i18n("Center On"));
    connect(centerOnButton, &QPushButton::clicked, this, [this, object] {
        Q_EMIT m_appState->centerOn(glm::make_vec3(object.transform.translation));
    });
    layout->addWidget(centerOnButton);
}

void ObjectPropertiesWidget::addBgPartSection(physis_BgPartInstanceObject &bg)
{
    const auto section = new CollapseSection(i18n("BG"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto bgEdit = new PathEdit();
    bgEdit->setPath(QString::fromStdString(bg.asset_path));
    connect(bgEdit, &PathEdit::editingFinished, this, [bgEdit, &bg] {
        bg.asset_path = toCString(bgEdit->path());
    });
    layout->addRow(i18n("Asset Path"), bgEdit);

    const auto collisionEdit = new PathEdit();
    collisionEdit->setPath(QString::fromStdString(bg.collision_asset_path));
    connect(collisionEdit, &PathEdit::editingFinished, this, [collisionEdit, &bg] {
        bg.collision_asset_path = toCString(collisionEdit->path());
    });
    layout->addRow(i18n("Collision Asset Path"), collisionEdit);

    const auto collisionTypeEdit = new EnumEdit<ModelCollisionType>();
    collisionTypeEdit->setValue(bg.collision_type);
    collisionTypeEdit->setEnabled(false);
    layout->addRow(i18n("Collision Type"), collisionTypeEdit);

    const auto collisionMaterialIdLabel = new QLineEdit();
    collisionMaterialIdLabel->setText(QString::number(bg.collision_attributes.material_id));
    collisionMaterialIdLabel->setReadOnly(true);
    layout->addRow(i18n("Collision material id"), collisionMaterialIdLabel);

    const auto collisionMaterialMaskLabel = new QLineEdit();
    collisionMaterialMaskLabel->setText(QString::number(bg.collision_attributes.material_mask));
    collisionMaterialMaskLabel->setReadOnly(true);
    layout->addRow(i18n("Collision material mask"), collisionMaterialMaskLabel);

    const auto visibleCheck = new BoolEdit();
    visibleCheck->setValue(bg.visible);
    layout->addRow(i18n("Visible"), visibleCheck);

    const auto worldShadowModeEdit = new EnumEdit<ShadowMode>();
    worldShadowModeEdit->setValue(bg.world_light_shadow_mode);
    layout->addRow(i18n("World Light Shadows"), worldShadowModeEdit);

    const auto objectShadowModeEdit = new EnumEdit<ShadowMode>();
    objectShadowModeEdit->setValue(bg.object_light_shadow_mode);
    layout->addRow(i18n("Object Light Shadows"), objectShadowModeEdit);

    const auto fadeOutDistanceLabel = new FloatEdit();
    fadeOutDistanceLabel->setValue(bg.fade_out_distance);
    layout->addRow(i18n("Fade out distance"), fadeOutDistanceLabel);

    const auto boundingSphereSizeLabel = new FloatEdit();
    boundingSphereSizeLabel->setValue(bg.fade_out_distance);
    layout->addRow(i18n("Bounding sphere size"), boundingSphereSizeLabel);
}

void ObjectPropertiesWidget::addEventObjectSection(physis_EventObjectInstanceObject &eobj)
{
    addGameObjectSection(eobj.parent_data);

    const auto section = new CollapseSection(i18n("Event Object"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto boundIdEdit = new ObjectIdEdit(m_appState);
    boundIdEdit->setObjectId(eobj.bound_instance_id);
    layout->addRow(i18n("Bound ID"), boundIdEdit);
}

void ObjectPropertiesWidget::addPopRangeSection(physis_PopRangeInstanceObject &pop)
{
    const auto section = new CollapseSection(i18n("Pop Range"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto countEdit = new QLineEdit();
    countEdit->setText(QString::number(pop.position_count));
    countEdit->setReadOnly(true);
    layout->addRow(i18n("Position Count"), countEdit);

    const auto typeEdit = new EnumEdit<PopType>();
    typeEdit->setValue(pop.pop_type);
    layout->addRow(i18n("Type"), typeEdit);

    const auto innerRadiusRatioEdit = new FloatEdit();
    innerRadiusRatioEdit->setValue(pop.inner_radius_ratio);
    layout->addRow(i18n("Inner Radius Ratio"), innerRadiusRatioEdit);
}

void ObjectPropertiesWidget::addEventNpcSection(physis_EventNpcInstanceObject &enpc)
{
    addCharacterSection(enpc.parent_data);

    const auto section = new CollapseSection(i18n("Event NPC"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);
}

void ObjectPropertiesWidget::addMapRangeSection(physis_MapRangeInstanceObject &mapRange)
{
    addTriggerBoxSection(mapRange.parent_data);

    const auto section = new CollapseSection(i18n("Map Range"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto mapEdit = new ExcelEdit(m_appState, {QStringLiteral("Map")}, mapRange.map);
    layout->addRow(i18n("Map"), mapEdit);

    const auto placeNameBlock = new ExcelEdit(m_appState, {QStringLiteral("PlaceName")}, mapRange.place_name_block);
    layout->addRow(i18n("PlaceName Block"), placeNameBlock);

    const auto placeNameSpot = new ExcelEdit(m_appState, {QStringLiteral("PlaceName")}, mapRange.place_name_spot);
    layout->addRow(i18n("PlaceName Spot"), placeNameSpot);

    const auto weatherEdit = new ExcelEdit(m_appState, {QStringLiteral("Weather")}, mapRange.weather);
    layout->addRow(i18n("Weather"), weatherEdit);

    const auto bgmEdit = new ExcelEdit(m_appState, {QStringLiteral("BGM")}, mapRange.bgm);
    layout->addRow(i18n("BGM"), bgmEdit);

    const auto unk1Edit = new BoolEdit();
    unk1Edit->setValue(mapRange.unk1);
    layout->addRow(i18n("Unk1"), unk1Edit);

    const auto housingSubdivisionEdit = new EnumEdit<WardDivision>();
    housingSubdivisionEdit->setValue(mapRange.housing_subdivision);
    layout->addRow(i18n("Housing Ward Division"), housingSubdivisionEdit);

    const auto housingBlockIdEdit = new QLineEdit();
    housingBlockIdEdit->setReadOnly(true);
    housingBlockIdEdit->setText(QString::number(mapRange.housing_block_id));
    layout->addRow(i18n("Housing Block ID"), housingBlockIdEdit);

    const auto restBonusEffectiveCheckbox = new BoolEdit();
    restBonusEffectiveCheckbox->setValue(mapRange.rest_bonus_effective);
    layout->addRow(i18n("Rest Bonus Effective"), restBonusEffectiveCheckbox);

    const auto discoveryIdEdit = new QLineEdit();
    discoveryIdEdit->setReadOnly(true);
    discoveryIdEdit->setText(QString::number(mapRange.discovery_id));
    layout->addRow(i18n("Discovery ID"), discoveryIdEdit);

    const auto mapEnabledCheckbox = new BoolEdit();
    mapEnabledCheckbox->setValue(mapRange.map_enabled);
    layout->addRow(i18n("Map Enabled"), mapEnabledCheckbox);

    const auto placeNameEnabledCheckbox = new BoolEdit();
    placeNameEnabledCheckbox->setValue(mapRange.place_name_enabled);
    layout->addRow(i18n("Place Name Enabled"), placeNameEnabledCheckbox);

    const auto discoveryEnabledCheckbox = new BoolEdit();
    discoveryEnabledCheckbox->setValue(mapRange.discovery_enabled);
    layout->addRow(i18n("Discovery Enabled"), discoveryEnabledCheckbox);

    const auto bgmEnabledCheckbox = new BoolEdit();
    bgmEnabledCheckbox->setValue(mapRange.bgm_enabled);
    layout->addRow(i18n("BGM Enabled"), bgmEnabledCheckbox);

    const auto weatherEnabled = new BoolEdit();
    weatherEnabled->setValue(mapRange.weather_enabled);
    layout->addRow(i18n("Weather Enabled"), weatherEnabled);

    const auto restBonusEnabledCheckbox = new BoolEdit();
    restBonusEnabledCheckbox->setValue(mapRange.rest_bonus_enabled);
    layout->addRow(i18n("Rest Bonus Enabled"), restBonusEnabledCheckbox);

    const auto bgmPlayZoneInEnabled = new BoolEdit();
    bgmPlayZoneInEnabled->setValue(mapRange.bgm_play_zone_in_only);
    layout->addRow(i18n("BGM Play Zone In Enabled"), bgmPlayZoneInEnabled);

    const auto liftEnabledCheckbox = new BoolEdit();
    liftEnabledCheckbox->setValue(mapRange.lift_enabled);
    layout->addRow(i18n("Lift Enabled"), liftEnabledCheckbox);

    const auto housingEnabledCheckbox = new BoolEdit();
    housingEnabledCheckbox->setValue(mapRange.housing_enabled);
    layout->addRow(i18n("Housing Enabled"), housingEnabledCheckbox);

    const auto unk3Checkbox = new BoolEdit();
    unk3Checkbox->setValue(mapRange.log_flying_height_max_err);
    layout->addRow(i18n("Log Flying Height Max Err"), unk3Checkbox);

    const auto unk4Checkbox = new BoolEdit();
    unk4Checkbox->setValue(mapRange.unk4);
    layout->addRow(i18n("UNK4"), unk4Checkbox);

    const auto mountsAndOrnamentsDisabledCheckbox = new BoolEdit();
    mountsAndOrnamentsDisabledCheckbox->setValue(mapRange.mounts_and_ornaments_disabled);
    layout->addRow(i18n("Mounts and Ornaments Disabled"), mountsAndOrnamentsDisabledCheckbox);

    const auto lalafellsOnlyCheckbox = new BoolEdit();
    lalafellsOnlyCheckbox->setValue(mapRange.lalafells_only);
    layout->addRow(i18n("Lalafells Only"), lalafellsOnlyCheckbox);
}

void ObjectPropertiesWidget::addTriggerBoxSection(physis_TriggerBoxInstanceObject &triggerBox)
{
    const auto section = new CollapseSection(i18n("Trigger Box"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto shapeEdit = new EnumEdit<TriggerBoxShape>();
    shapeEdit->setValue(triggerBox.trigger_box_shape);
    layout->addRow(i18n("Shape"), shapeEdit);

    const auto priorityEdit = new QLineEdit();
    priorityEdit->setText(QString::number(triggerBox.priority));
    priorityEdit->setEnabled(false);
    layout->addRow(i18n("Priority"), priorityEdit);

    const auto enabledCheckBox = new BoolEdit();
    enabledCheckBox->setValue(triggerBox.enabled);
    layout->addRow(i18n("Enabled"), enabledCheckBox);
}

void ObjectPropertiesWidget::addCharacterSection(physis_CharacterInstanceObject &character)
{
    addGameObjectSection(character.parent_data);

    const auto section = new CollapseSection(i18n("Character"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);
}

void ObjectPropertiesWidget::addGameObjectSection(physis_GameObjectInstanceObject &object)
{
    const auto section = new CollapseSection(i18n("Game Object"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto baseIdEdit = new ExcelEdit(m_appState,
                                          {QStringLiteral("ENpcResident"), QStringLiteral("ENpcBase"), QStringLiteral("EObj"), QStringLiteral("Treasure")},
                                          object.base_id);
    layout->addRow(i18n("Base ID"), baseIdEdit);
}

void ObjectPropertiesWidget::addSharedGroupSection(physis_SharedGroupInstanceObject &sharedGroup)
{
    const auto section = new CollapseSection(i18n("Shared Group"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto assetPathEdit = new PathEdit();
    assetPathEdit->setPath(QString::fromStdString(sharedGroup.asset_path));
    connect(assetPathEdit, &PathEdit::editingFinished, this, [assetPathEdit, &sharedGroup] {
        sharedGroup.asset_path = toCString(assetPathEdit->path());
    });
    layout->addRow(i18n("Asset Path"), assetPathEdit);
}

void ObjectPropertiesWidget::addAetheryteSection(physis_AetheryteInstanceObject &aetheryte)
{
    addGameObjectSection(aetheryte.parent_data);

    const auto section = new CollapseSection(i18n("Aetheryte"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto boundInstanceIdEdit = new ObjectIdEdit(m_appState);
    boundInstanceIdEdit->setObjectId(aetheryte.bound_instance_id);
    layout->addRow(i18n("Bound Instance ID"), boundInstanceIdEdit);
}

void ObjectPropertiesWidget::addExitRangeSection(physis_ExitRangeInstanceObject &exitRange)
{
    addTriggerBoxSection(exitRange.parent_data);

    const auto section = new CollapseSection(i18n("Exit Range"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto exitTypeEdit = new EnumEdit<ExitType>();
    exitTypeEdit->setValue(exitRange.exit_type);
    layout->addRow(i18n("Exit Type"), exitTypeEdit);

    const auto zoneIdEdit = new QLineEdit();
    zoneIdEdit->setText(QString::number(exitRange.zone_id));
    zoneIdEdit->setReadOnly(true);
    layout->addRow(i18n("Zone ID"), zoneIdEdit);

    const auto territoryTypeEdit = new QLineEdit();
    territoryTypeEdit->setText(QString::number(exitRange.territory_type));
    territoryTypeEdit->setReadOnly(true);
    layout->addRow(i18n("Territory Type"), territoryTypeEdit);

    const auto indexEdit = new QLineEdit();
    indexEdit->setText(QString::number(exitRange.index));
    indexEdit->setReadOnly(true);
    layout->addRow(i18n("Index"), indexEdit);

    const auto destinationInstanceIdEdit = new ObjectIdEdit(m_appState);
    destinationInstanceIdEdit->setObjectId(exitRange.destination_instance_id);
    layout->addRow(i18n("Destination Instance ID"), destinationInstanceIdEdit);

    const auto returnInstanceIdEdit = new ObjectIdEdit(m_appState);
    returnInstanceIdEdit->setObjectId(exitRange.return_instance_id);
    layout->addRow(i18n("Return Instance ID"), returnInstanceIdEdit);

    const auto playerRunningDirectionEdit = new FloatEdit();
    playerRunningDirectionEdit->setValue(exitRange.player_running_direction);
    layout->addRow(i18n("Player Running Direction"), playerRunningDirectionEdit);

    const auto unk9CEdit = new QLineEdit();
    unk9CEdit->setText(QString::number(exitRange.unk9c));
    unk9CEdit->setReadOnly(true);
    layout->addRow(i18n("Unk9C"), unk9CEdit);

    const auto unkInstanceIdEdit = new ObjectIdEdit(m_appState);
    unkInstanceIdEdit->setObjectId(exitRange.unk_instance_id);
    layout->addRow(i18n("Unk Instance ID"), unkInstanceIdEdit);
}

void ObjectPropertiesWidget::addEventRangeSection(const uint32_t instanceId, physis_EventRangeInstanceObject &eventRange)
{
    addTriggerBoxSection(eventRange.parent_data);

    const auto section = new CollapseSection(i18n("Event Range"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    if (auto fateId = m_appState->lookupFateEventRange(instanceId)) {
        const auto fateIdEdit = new ExcelEdit(m_appState, {QStringLiteral("Fate")}, fateId.value());
        fateIdEdit->setReadOnly(true);
        layout->addRow(i18n("Used by FATE"), fateIdEdit);
    } else if (const auto eventId = m_appState->lookupEventEventRange(instanceId)) {
        const auto eventType = static_cast<HandlerType>(*eventId >> 16);
        layout->addRow(i18n("Used by Event"), new QLabel(i18n("%1 (%2)", *eventId, QString::fromUtf8(magic_enum::enum_name(eventType)))));
    } else if (auto gimmickRectId = m_appState->lookupGimmickRectEventRange(instanceId)) {
        const auto gimmickRectIdEdit = new ExcelEdit(m_appState, {QStringLiteral("GimmickRect")}, gimmickRectId.value());
        gimmickRectIdEdit->setReadOnly(true);
        layout->addRow(i18n("Used by GimmickRect"), gimmickRectIdEdit);
    } else {
        layout->addRow(
            new QLabel(i18n("Nothing is attached to this EventRange, that seems suspicious? (Or it's used in a client-side quest/event/Lua thing.)")));
    }
}

void ObjectPropertiesWidget::addChairMarkerSection(physis_ChairMarkerInstanceObject &chairMarker)
{
    const auto section = new CollapseSection(i18n("Chair Marker"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto leftEnableCheckBox = new BoolEdit();
    leftEnableCheckBox->setValue(chairMarker.left_enable);
    layout->addRow(i18n("Left Enable"), leftEnableCheckBox);

    const auto rightEnableCheckBox = new BoolEdit();
    rightEnableCheckBox->setValue(chairMarker.right_enable);
    layout->addRow(i18n("Right Enable"), rightEnableCheckBox);

    const auto backEnableCheckBox = new BoolEdit();
    backEnableCheckBox->setValue(chairMarker.back_enable);
    layout->addRow(i18n("Back Enable"), backEnableCheckBox);

    const auto chairTypeEdit = new EnumEdit<ChairType>();
    chairTypeEdit->setValue(chairMarker.chair_type);
    layout->addRow(i18n("Chair Type"), chairTypeEdit);
}

void ObjectPropertiesWidget::addPrefetchRangeSection(physis_PrefetchRangeInstanceObject &prefetchRange)
{
    addTriggerBoxSection(prefetchRange.parent_data);

    const auto section = new CollapseSection(i18n("Prefetch Range"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto boundInstanceIdEdit = new ObjectIdEdit(m_appState);
    boundInstanceIdEdit->setObjectId(prefetchRange.bound_instance_id);
    layout->addRow(i18n("Bound Instance ID"), boundInstanceIdEdit);
}

void ObjectPropertiesWidget::addLightSection(physis_LightInstanceObject &light)
{
    const auto section = new CollapseSection(i18n("Light"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto shapeEdit = new EnumEdit<LightShape>();
    shapeEdit->setValue(light.shape);
    layout->addRow(i18n("Shape"), shapeEdit);

    const auto attenuationLabel = new FloatEdit();
    attenuationLabel->setValue(light.range);
    layout->addRow(i18n("Attenuation"), attenuationLabel);

    const auto rangeLabel = new FloatEdit();
    rangeLabel->setValue(light.range);
    layout->addRow(i18n("Range"), rangeLabel);

    const auto coefficientLabel = new FloatEdit();
    coefficientLabel->setValue(light.attenuation_cone_coefficient);
    layout->addRow(i18n("Cone Coefficient"), coefficientLabel);

    const auto spotAngleLabel = new FloatEdit();
    spotAngleLabel->setValue(light.spot_angle);
    layout->addRow(i18n("Spot Angle"), spotAngleLabel);

    const auto texturePathEdit = new PathEdit();
    texturePathEdit->setPath(QString::fromStdString(light.texture_path));
    connect(texturePathEdit, &PathEdit::editingFinished, this, [texturePathEdit, &light] {
        light.texture_path = toCString(texturePathEdit->path());
    });
    layout->addRow(i18n("Texture Path"), texturePathEdit);

    const auto colorLabel = new ColorEdit();
    colorLabel->setColor(light.color);
    layout->addRow(i18n("Color"), colorLabel);

    const auto intensityLabel = new FloatEdit();
    intensityLabel->setValue(light.color.intensity);
    layout->addRow(i18n("Intensity"), intensityLabel);

    const auto specularHighlightsCheck = new BoolEdit();
    specularHighlightsCheck->setValue(light.enable_specular_highlights);
    layout->addRow(i18n("Specular Highlights"), specularHighlightsCheck);

    const auto bgPartsShadowsCheck = new BoolEdit();
    bgPartsShadowsCheck->setValue(light.enable_bg_parts_shadows);
    layout->addRow(i18n("BgPart Shadows"), bgPartsShadowsCheck);

    const auto characterShadowsCheck = new BoolEdit();
    characterShadowsCheck->setValue(light.enable_character_shadows);
    layout->addRow(i18n("Character Shadows"), characterShadowsCheck);

    const auto shadowPlaneNearLabel = new FloatEdit();
    shadowPlaneNearLabel->setValue(light.shadow_plane_near);
    layout->addRow(i18n("Shadow Plane Near"), shadowPlaneNearLabel);

    const auto flatSkewAngleEdit = new Vector2Edit(reinterpret_cast<glm::vec2 &>(light.flat_light_skew_angle));
    layout->addRow(i18n("Flat Skew Angle"), flatSkewAngleEdit);
}

void ObjectPropertiesWidget::addVfxSection(physis_VfxInstanceObject &vfx)
{
    const auto section = new CollapseSection(i18n("VFX"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto assetPathEdit = new PathEdit();
    assetPathEdit->setPath(QString::fromStdString(vfx.asset_path));
    connect(assetPathEdit, &PathEdit::editingFinished, this, [assetPathEdit, &vfx] {
        vfx.asset_path = toCString(assetPathEdit->path());
    });
    layout->addRow(i18n("Asset Path"), assetPathEdit);

    const auto softEdit = new FloatEdit();
    softEdit->setValue(vfx.soft_particle_fade_range);
    layout->addRow(i18n("Soft Particle Fade Range"), softEdit);

    // TODO
    const auto colorEdit = new ColorEdit();
    layout->addRow(i18n("Color"), colorEdit);

    const auto activeEdit = new BoolEdit();
    activeEdit->setValue(vfx.active);
    layout->addRow(i18n("Active"), activeEdit);

    const auto unk1Edit = new BoolEdit();
    unk1Edit->setValue(vfx.unk1);
    layout->addRow(i18n("Unk1"), unk1Edit);

    const auto unk2Edit = new BoolEdit();
    unk2Edit->setValue(vfx.unk2);
    layout->addRow(i18n("Unk2"), unk2Edit);

    const auto fadeNearStartEdit = new FloatEdit();
    fadeNearStartEdit->setValue(vfx.fade_near_start);
    layout->addRow(i18n("Fade Near Start"), fadeNearStartEdit);

    const auto fadeNearEndEdit = new FloatEdit();
    fadeNearEndEdit->setValue(vfx.fade_near_end);
    layout->addRow(i18n("Fade Near End"), fadeNearEndEdit);

    const auto fadeFarStartEdit = new FloatEdit();
    fadeFarStartEdit->setValue(vfx.fade_far_start);
    layout->addRow(i18n("Fade Far Start"), fadeFarStartEdit);

    const auto fadeFarEndEdit = new FloatEdit();
    fadeFarEndEdit->setValue(vfx.fade_far_end);
    layout->addRow(i18n("Fade Far End"), fadeFarEndEdit);

    const auto zCorrectEdit = new FloatEdit();
    zCorrectEdit->setValue(vfx.z_correct);
    layout->addRow(i18n("Z Correct"), zCorrectEdit);

    const auto unk3Edit = new FloatEdit();
    unk3Edit->setValue(vfx.unk3);
    layout->addRow(i18n("Unk3"), unk3Edit);
}

void ObjectPropertiesWidget::addEnvSetSection(physis_EnvSetInstanceObject &envSet)
{
    const auto section = new CollapseSection(i18n("Env Set"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto assetPathEdit = new PathEdit();
    assetPathEdit->setPath(QString::fromStdString(envSet.asset_path));
    connect(assetPathEdit, &PathEdit::editingFinished, this, [assetPathEdit, &envSet] {
        envSet.asset_path = toCString(assetPathEdit->path());
    });
    layout->addRow(i18n("Asset Path"), assetPathEdit);

    const auto boundInstanceIdEdit = new ObjectIdEdit(m_appState);
    boundInstanceIdEdit->setObjectId(envSet.bound_instance_id);
    layout->addRow(i18n("Bound Instance ID"), boundInstanceIdEdit);

    const auto shapeEdit = new EnumEdit<EnvSetShape>();
    shapeEdit->setValue(envSet.shape);
    layout->addRow(i18n("Shape"), shapeEdit);

    const auto isEnvMapShootingPoint = new QCheckBox();
    isEnvMapShootingPoint->setChecked(envSet.is_env_map_shooting_point);
    layout->addRow(i18n("Is Shooting Point"), isEnvMapShootingPoint);

    const auto priorityEdit = new QLineEdit();
    priorityEdit->setText(QString::number(envSet.priority));
    priorityEdit->setReadOnly(true);
    layout->addRow(i18n("Priority"), priorityEdit);

    const auto effectiveRangeEdit = new FloatEdit();
    effectiveRangeEdit->setValue(envSet.effective_range);
    layout->addRow(i18n("Effective Range"), effectiveRangeEdit);

    const auto interpolationTime = new QLineEdit();
    interpolationTime->setText(QString::number(envSet.interpolation_time));
    interpolationTime->setReadOnly(true);
    layout->addRow(i18n("Interpolation Time"), interpolationTime);

    const auto reverbEdit = new FloatEdit();
    reverbEdit->setValue(envSet.reverb);
    layout->addRow(i18n("Reverb"), reverbEdit);

    const auto filterEdit = new FloatEdit();
    filterEdit->setValue(envSet.filter);
    layout->addRow(i18n("Filter"), filterEdit);

    const auto soundAssetPath = new PathEdit();
    soundAssetPath->setPath(QString::fromStdString(envSet.sound_asset_path));
    connect(soundAssetPath, &PathEdit::editingFinished, this, [soundAssetPath, &envSet] {
        envSet.sound_asset_path = toCString(soundAssetPath->path());
    });
    layout->addRow(i18n("Sound Asset Path"), soundAssetPath);
}

void ObjectPropertiesWidget::addEnvLocationSection(physis_EnvLocationObject &envLocation)
{
    const auto section = new CollapseSection(i18n("Env Location"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto ambientLightAssetPath = new PathEdit();
    ambientLightAssetPath->setPath(QString::fromStdString(envLocation.ambient_light_asset_path));
    connect(ambientLightAssetPath, &PathEdit::editingFinished, this, [ambientLightAssetPath, &envLocation] {
        envLocation.ambient_light_asset_path = toCString(ambientLightAssetPath->path());
    });
    layout->addRow(i18n("Ambient Light Asset Path"), ambientLightAssetPath);

    const auto envMapAssetPath = new PathEdit();
    envMapAssetPath->setPath(QString::fromStdString(envLocation.env_map_asset_path));
    connect(envMapAssetPath, &PathEdit::editingFinished, this, [envMapAssetPath, &envLocation] {
        envLocation.env_map_asset_path = toCString(envMapAssetPath->path());
    });
    layout->addRow(i18n("Env Map Asset Path"), envMapAssetPath);
}

void ObjectPropertiesWidget::addSoundSection(physis_SoundInstanceObject &sound)
{
    const auto section = new CollapseSection(i18n("Sound"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto soundAssetPathEdit = new PathEdit();
    soundAssetPathEdit->setPath(QString::fromStdString(sound.asset_path));
    connect(soundAssetPathEdit, &PathEdit::editingFinished, this, [soundAssetPathEdit, &sound] {
        sound.asset_path = toCString(soundAssetPathEdit->path());
    });
    layout->addRow(i18n("Asset Path"), soundAssetPathEdit);

    const auto soundEffectTypeEdit = new EnumEdit<SoundEffectType>();
    soundEffectTypeEdit->setValue(sound.parameters.sound_effect_type);
    layout->addRow(i18n("Sound Effect Type"), soundEffectTypeEdit);

    const auto autoPlayEdit = new BoolEdit();
    autoPlayEdit->setValue(sound.parameters.auto_play);
    layout->addRow(i18n("Auto Play"), autoPlayEdit);

    const auto isNoFarClipEdit = new BoolEdit();
    isNoFarClipEdit->setValue(sound.parameters.is_no_far_clip);
    layout->addRow(i18n("Is No Far Clip"), isNoFarClipEdit);
}

void ObjectPropertiesWidget::addCollisionBoxSection(physis_CollisionBoxInstanceObject &collisionBox)
{
    addTriggerBoxSection(collisionBox.parent_data);

    const auto section = new CollapseSection(i18n("Collision Box"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto collisionMaterialIdLabel = new QLineEdit();
    collisionMaterialIdLabel->setText(QString::number(collisionBox.collision_attributes.material_id));
    collisionMaterialIdLabel->setReadOnly(true);
    layout->addRow(i18n("Collision material id"), collisionMaterialIdLabel);

    const auto collisionMaterialMaskLabel = new QLineEdit();
    collisionMaterialMaskLabel->setText(QString::number(collisionBox.collision_attributes.material_mask));
    collisionMaterialMaskLabel->setReadOnly(true);
    layout->addRow(i18n("Collision material mask"), collisionMaterialMaskLabel);

    const auto layerMaskIs43hLabel = new BoolEdit();
    layerMaskIs43hLabel->setValue(collisionBox.layer_mask_is_43h);
    layout->addRow(i18n("Layer mask is 0x43h"), layerMaskIs43hLabel);

    const auto assetPathEdit = new PathEdit();
    assetPathEdit->setPath(QString::fromStdString(collisionBox.collision_asset_path));
    connect(assetPathEdit, &PathEdit::editingFinished, this, [assetPathEdit, &collisionBox] {
        collisionBox.collision_asset_path = toCString(assetPathEdit->path());
    });
    layout->addRow(i18n("Collision Asset Path"), assetPathEdit);
}

void ObjectPropertiesWidget::addDoorRangeSection(physis_DoorRangeInstanceObject &doorRange)
{
    addRangeSection(doorRange.parent_data);

    const auto section = new CollapseSection(i18n("Door Range"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);
}

void ObjectPropertiesWidget::addLineVFXSection(physis_LineVFXInstanceObject &lineVfx)
{
    const auto section = new CollapseSection(i18n("Line VFX"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto lineStyleEdit = new EnumEdit<LineStyle>();
    lineStyleEdit->setValue(lineVfx.line_style);
    layout->addRow(i18n("Line Style"), lineStyleEdit);
}

void ObjectPropertiesWidget::addTreasureSection(physis_TreasureInstanceObject &treasure)
{
    addGameObjectSection(treasure.parent_data);

    const auto section = new CollapseSection(i18n("Treasure"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);
}

void ObjectPropertiesWidget::addTargetMarkerSection(physis_TargetMarkerInstanceObject &targetMarker)
{
    const auto section = new CollapseSection(i18n("Target Marker"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto targetMarkerTypeEdit = new EnumEdit<TargetMarkerType>();
    targetMarkerTypeEdit->setValue(targetMarker.target_market_type);
    layout->addRow(i18n("Type"), targetMarkerTypeEdit);
}

void ObjectPropertiesWidget::addClientPathSection(physis_ClientPathInstanceObject &clientPath)
{
    addPathSection(clientPath.parent_data);

    const auto section = new CollapseSection(i18n("Client Path"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto unk1Check = new BoolEdit();
    unk1Check->setValue(clientPath.unk1);
    layout->addRow(i18n("Unk1"), unk1Check);

    const auto unk2Check = new BoolEdit();
    unk2Check->setValue(clientPath.unk2);
    layout->addRow(i18n("Unk2"), unk2Check);

    const auto unk3Check = new BoolEdit();
    unk3Check->setValue(clientPath.unk3);
    layout->addRow(i18n("Unk3"), unk3Check);
}

void ObjectPropertiesWidget::addPathSection(physis_PathInstanceObject &path)
{
    const auto section = new CollapseSection(i18n("Path"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto countEdit = new QLineEdit();
    countEdit->setText(QString::number(path.control_point_count));
    countEdit->setReadOnly(true);
    layout->addRow(i18n("Control Point Count"), countEdit);
}

void ObjectPropertiesWidget::addRangeSection(physis_RangeInstanceObject &range)
{
    Q_UNUSED(range)

    const auto section = new CollapseSection(i18n("Range"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto shapeEdit = new EnumEdit<RangeShape>();
    shapeEdit->setValue(range.shape);
    layout->addRow(i18n("Shape"), shapeEdit);
}

void ObjectPropertiesWidget::addCullingBoxSection(physis_CullingBoxInstanceObject &cullingBox)
{
    Q_UNUSED(cullingBox)

    const auto section = new CollapseSection(i18n("Culling Box"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);
}

void ObjectPropertiesWidget::addClickableRangeSection(physis_ClickableRangeInstanceObject &clickableRange)
{
    addRangeSection(clickableRange.parent_data);

    const auto section = new CollapseSection(i18n("Clickable Range"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);
}

void ObjectPropertiesWidget::addBattleNpcSection(physis_BattleNpcInstanceObject &battleNpc)
{
    addCharacterSection(battleNpc.parent_data);

    const auto section = new CollapseSection(i18n("Battle Npc"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto nameIdEdit = new ExcelEdit(m_appState, {QStringLiteral("BNpcName")}, battleNpc.name_id);
    layout->addRow(i18n("Name ID"), nameIdEdit);
}

void ObjectPropertiesWidget::addDecalSection(physis_DecalInstanceObject &decal)
{
    const auto section = new CollapseSection(i18n("Decal"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto assetPathEdit = new PathEdit();
    assetPathEdit->setPath(QString::fromStdString(decal.asset_path));
    connect(assetPathEdit, &PathEdit::editingFinished, this, [assetPathEdit, &decal] {
        decal.asset_path = toCString(assetPathEdit->path());
    });
    layout->addRow(i18n("Asset Path"), assetPathEdit);
}

void ObjectPropertiesWidget::addVolumetricCloudSection(physis_VolumetricCloudInstanceObject &cloud)
{
    const auto section = new CollapseSection(i18n("Volumetric Cloud"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto assetPathEdit = new PathEdit();
    assetPathEdit->setPath(QString::fromStdString(cloud.asset_path));
    connect(assetPathEdit, &PathEdit::editingFinished, this, [assetPathEdit, &cloud] {
        cloud.asset_path = toCString(assetPathEdit->path());
    });
    layout->addRow(i18n("Asset Path"), assetPathEdit);

    const auto colorLabel = new ColorEdit();
    colorLabel->setColor(cloud.color);
    layout->addRow(i18n("Color"), colorLabel);

    const auto intensityLabel = new FloatEdit();
    intensityLabel->setValue(cloud.color.intensity);
    layout->addRow(i18n("Intensity"), intensityLabel);

    const auto activeCheck = new BoolEdit();
    activeCheck->setValue(cloud.active);
    layout->addRow(i18n("Active"), activeCheck);
}

void ObjectPropertiesWidget::addShowHideRangeSection(physis_ShowHideRangeInstanceObject &collider)
{
    addTriggerBoxSection(collider.parent_data);

    const auto section = new CollapseSection(i18n("Collider Layer 8"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);
}

void ObjectPropertiesWidget::addEventEffectRangeSection(physis_EventEffectRangeInstanceObject &collider)
{
    addTriggerBoxSection(collider.parent_data);

    const auto section = new CollapseSection(i18n("Collider Layer 10"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);
}

void ObjectPropertiesWidget::addWaterRangeSection(physis_WaterRangeInstanceObject &collider)
{
    addTriggerBoxSection(collider.parent_data);

    const auto section = new CollapseSection(i18n("Collider Layer 8"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto enabledCheck = new BoolEdit();
    enabledCheck->setValue(collider.enabled);
    layout->addRow(i18n("Enabled"), enabledCheck);

    const auto unk2Check = new BoolEdit();
    unk2Check->setValue(collider.unk2);
    layout->addRow(i18n("Unk2"), unk2Check);
}

void ObjectPropertiesWidget::addGameContentsRangeSection(physis_GameContentsRangeInstanceObject &collider)
{
    addTriggerBoxSection(collider.parent_data);

    const auto section = new CollapseSection(i18n("Collider Layer 10"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);
}

void ObjectPropertiesWidget::addFateRangeSection(physis_FateRangeInstanceObject &fateRange)
{
    addRangeSection(fateRange.parent_data);

    const auto section = new CollapseSection(i18n("Fate Range"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto fateLayoutIdEdit = new QLineEdit();
    fateLayoutIdEdit->setText(QString::number(fateRange.fate_layout_label_id));
    fateLayoutIdEdit->setReadOnly(true);
    layout->addRow(i18n("Fate Layout Label Id(?)"), fateLayoutIdEdit);
}

void ObjectPropertiesWidget::addSphereCastRangeSection()
{
    const auto section = new CollapseSection(i18n("Sphere Cast Range"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);
}

void ObjectPropertiesWidget::addWeaponSection(physis_WeaponInstanceObject &weapon)
{
    const auto section = new CollapseSection(i18n("Weapon"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto weaponIdEdit = new UIntEdit(weapon.weapon_id, this);
    layout->addRow(i18n("Weapon ID"), weaponIdEdit);

    const auto animationVariantEdit = new UIntEdit(weapon.animation_variant, this);
    layout->addRow(i18n("Weapon ID"), animationVariantEdit);

    const auto visibleEdit = new BoolEdit();
    visibleEdit->setValue(weapon.visible);
    layout->addRow(i18n("Visible"), visibleEdit);
}

void ObjectPropertiesWidget::addCloudRangeSection(physis_CloudRangeInstanceObject &cloudRange)
{
    addRangeSection(cloudRange.parent_data);

    const auto section = new CollapseSection(i18n("Cloud Range"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto unk1Edit = new UIntEdit(cloudRange.unk1, this);
    layout->addRow(i18n("Unk1"), unk1Edit);

    const auto unk2Edit = new FloatEdit();
    unk2Edit->setValue(cloudRange.unk2);
    layout->addRow(i18n("Unk2"), unk2Edit);

    const auto unk3Edit = new FloatEdit();
    unk3Edit->setValue(cloudRange.unk3);
    layout->addRow(i18n("Unk3"), unk3Edit);

    const auto unk4Edit = new FloatEdit();
    unk4Edit->setValue(cloudRange.unk4);
    layout->addRow(i18n("Unk4"), unk4Edit);

    const auto unk5Edit = new FloatEdit();
    unk5Edit->setValue(cloudRange.unk5);
    layout->addRow(i18n("Unk5"), unk5Edit);
}

void ObjectPropertiesWidget::addPositionMarkerSection(physis_PositionMarkerInstanceObject &positionMarker)
{
    const auto section = new CollapseSection(i18n("Position Marker"));
    m_layout->addWidget(section);
    m_sections.push_back(section);

    const auto layout = new QFormLayout();
    layout->setContentsMargins({0, 0, 0, 0});
    section->setLayout(layout);

    const auto typeEdit = new EnumEdit<PositionMarkerType>();
    typeEdit->setValue(positionMarker.position_marker_type);
    layout->addRow(i18n("Type"), typeEdit);

    const auto japaneseCommentEdit = new QLineEdit();
    japaneseCommentEdit->setText(QString::fromStdString(positionMarker.comment_japanese));
    japaneseCommentEdit->setReadOnly(true);
    layout->addRow(i18n("JP Comment"), japaneseCommentEdit);

    const auto englishCommentEdit = new QLineEdit();
    englishCommentEdit->setText(QString::fromStdString(positionMarker.comment_english));
    englishCommentEdit->setReadOnly(true);
    layout->addRow(i18n("EN Comment"), englishCommentEdit);
}

#include "moc_objectpropertieswidget.cpp"
