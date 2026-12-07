// SPDX-FileCopyrightText: 2024 Joshua Goins <josh@redstrate.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "filetypes.h"

#include <KLocalizedString>
#include <QMap>
#include <physis.hpp>

const static QMap<QString, NovusFileType> extensionToType{{QStringLiteral("exl"), NovusFileType::ExcelList},
                                                          {QStringLiteral("exh"), NovusFileType::ExcelHeader},
                                                          {QStringLiteral("exd"), NovusFileType::ExcelData},
                                                          {QStringLiteral("mdl"), NovusFileType::Model},
                                                          {QStringLiteral("tex"), NovusFileType::Texture},
                                                          {QStringLiteral("atex"), NovusFileType::Texture},
                                                          {QStringLiteral("shpk"), NovusFileType::ShaderPackage},
                                                          {QStringLiteral("cmp"), NovusFileType::CharaMakeParams},
                                                          {QStringLiteral("sklb"), NovusFileType::Skeleton},
                                                          {QStringLiteral("dic"), NovusFileType::Dictionary},
                                                          {QStringLiteral("mtrl"), NovusFileType::Material},
                                                          {QStringLiteral("luab"), NovusFileType::LuaBytecode},
                                                          {QStringLiteral("hwc"), NovusFileType::HardwareCursor},
                                                          {QStringLiteral("sgb"), NovusFileType::SharedGroup},
                                                          {QStringLiteral("tmb"), NovusFileType::TimelineMotion},
                                                          {QStringLiteral("shcd"), NovusFileType::Shader},
                                                          {QStringLiteral("lgb"), NovusFileType::LayerGroupBinary},
                                                          {QStringLiteral("lvb"), NovusFileType::LayerVariableBinary},
                                                          {QStringLiteral("uld"), NovusFileType::UILayoutDefinition},
                                                          {QStringLiteral("cutb"), NovusFileType::CutsceneBinary},
                                                          {QStringLiteral("avfx"), NovusFileType::AnimatedVisualEffect},
                                                          {QStringLiteral("pcb"), NovusFileType::PlayerCollisionBinary},
                                                          {QStringLiteral("scd"), NovusFileType::SoundCompressedData},
                                                          {QStringLiteral("ugd"), NovusFileType::UIGeneratedData},
                                                          {QStringLiteral("lcb"), NovusFileType::LightClippingBinary},
                                                          {QStringLiteral("uwb"), NovusFileType::UnderwaterBinary},
                                                          {QStringLiteral("svb"), NovusFileType::SkyVisibilityBinary},
                                                          {QStringLiteral("tera"), NovusFileType::Terrain},
                                                          {QStringLiteral("stm"), NovusFileType::StainingTemplate},
                                                          {QStringLiteral("pbd"), NovusFileType::PreBoneDeformer},
                                                          {QStringLiteral("envb"), NovusFileType::EnvironmentBinary},
                                                          {QStringLiteral("essb"), NovusFileType::EnvironmentSoundScapeBinary},
                                                          {QStringLiteral("amb"), NovusFileType::AmbientSet},
                                                          {QStringLiteral("obsb"), NovusFileType::ObjectBehaviorSetBinary},
                                                          {QStringLiteral("pap"), NovusFileType::Pap},
                                                          {QStringLiteral("png"), NovusFileType::Png},
                                                          {QStringLiteral("fdt"), NovusFileType::Fdt},
                                                          {QStringLiteral("phyb"), NovusFileType::PhysicsBinary},
                                                          {QStringLiteral("atch"), NovusFileType::AttachOffset},
                                                          {QStringLiteral("eid"), NovusFileType::BindPoint},
                                                          {QStringLiteral("gzd"), NovusFileType::GrassZoneData},
                                                          {QStringLiteral("ggd"), NovusFileType::GrassGridData},
                                                          {QStringLiteral("spm"), NovusFileType::ShaderParameterMap},
                                                          {QStringLiteral("cldb"), NovusFileType::CloudDataBinary}};

const static QMap<NovusFileType, QString> typeToName{{NovusFileType::Unknown, i18n("Unknown")},
                                                     {NovusFileType::ExcelList, i18n("Excel List")},
                                                     {NovusFileType::ExcelHeader, i18n("Excel Header")},
                                                     {NovusFileType::ExcelData, i18n("Excel Data")},
                                                     {NovusFileType::Model, i18n("Model")},
                                                     {NovusFileType::Texture, i18n("Texture")},
                                                     {NovusFileType::ShaderPackage, i18n("Shader Package")},
                                                     {NovusFileType::CharaMakeParams, i18n("Chara Make Params")},
                                                     {NovusFileType::Skeleton, i18n("Skeleton")},
                                                     {NovusFileType::Dictionary, i18n("Dictionary")},
                                                     {NovusFileType::Material, i18n("Material")},
                                                     {NovusFileType::LuaBytecode, i18n("Lua Bytecode")},
                                                     {NovusFileType::HardwareCursor, i18n("Hardware Cursor")},
                                                     {NovusFileType::SharedGroup, i18n("Shared Group")},
                                                     {NovusFileType::TimelineMotion, i18n("Timeline Motion")},
                                                     {NovusFileType::Shader, i18n("Shader")},
                                                     {NovusFileType::LayerGroupBinary, i18n("Layer Group Binary")},
                                                     {NovusFileType::LayerVariableBinary, i18n("Layer Variable Binary")},
                                                     {NovusFileType::UILayoutDefinition, i18n("UI Layout Definition")},
                                                     {NovusFileType::CutsceneBinary, i18n("Cutscene Binary")},
                                                     {NovusFileType::AnimatedVisualEffect, i18n("Animated Visual Effect")},
                                                     {NovusFileType::PlayerCollisionBinary, i18n("Player Collision Binary")},
                                                     {NovusFileType::SoundCompressedData, i18n("Sound Compressed Data")},
                                                     {NovusFileType::UIGeneratedData, i18n("UI Generated Data")},
                                                     {NovusFileType::LightClippingBinary, i18n("Light Clipping Binary")},
                                                     {NovusFileType::UnderwaterBinary, i18n("Underwater Binary")},
                                                     {NovusFileType::SkyVisibilityBinary, i18n("Sky Visibility Binary")},
                                                     {NovusFileType::Terrain, i18n("Terrain")},
                                                     {NovusFileType::StainingTemplate, i18n("Staining Template")},
                                                     {NovusFileType::PreBoneDeformer, i18n("Pre Bone Deformer")},
                                                     {NovusFileType::EnvironmentBinary, i18n("Environment Binary")},
                                                     {NovusFileType::EnvironmentSoundScapeBinary, i18n("Environment Sound Scape Binary")},
                                                     {NovusFileType::AmbientSet, i18n("Ambient Set")},
                                                     {NovusFileType::ObjectBehaviorSetBinary, i18n("Object Behavior Set Binary")},
                                                     {NovusFileType::Pap, i18n("PAP")},
                                                     {NovusFileType::Png, i18n("PNG")},
                                                     {NovusFileType::Fdt, i18n("FDT")},
                                                     {NovusFileType::PhysicsBinary, i18n("Physics Binary")},
                                                     {NovusFileType::AttachOffset, i18n("Attach Offset")},
                                                     {NovusFileType::BindPoint, i18n("Bind Point")},
                                                     {NovusFileType::GrassZoneData, i18n("Grass Zone Data")},
                                                     {NovusFileType::GrassGridData, i18n("Grass Grid Data")},
                                                     {NovusFileType::ShaderParameterMap, i18n("Shader Parameter Map")},
                                                     {NovusFileType::CloudDataBinary, i18n("Cloud Data Binary")}};

const static QMap<NovusFileType, QString> typeToIcon{{NovusFileType::Unknown, QStringLiteral("unknown")},
                                                     {NovusFileType::ExcelList, QStringLiteral("x-office-spreadsheet")},
                                                     {NovusFileType::ExcelHeader, QStringLiteral("x-office-spreadsheet")},
                                                     {NovusFileType::ExcelData, QStringLiteral("x-office-spreadsheet")},
                                                     {NovusFileType::Model, QStringLiteral("shape-cuboid-symbolic")},
                                                     {NovusFileType::Texture, QStringLiteral("viewimage-symbolic")},
                                                     {NovusFileType::ShaderPackage, QStringLiteral("paint-pattern-symbolic")},
                                                     {NovusFileType::CharaMakeParams, QStringLiteral("step_object_SoftBody-symbolic")},
                                                     {NovusFileType::Skeleton, QStringLiteral("user-symbolic")},
                                                     {NovusFileType::Dictionary, QStringLiteral("accessories-dictionary-symbolic")},
                                                     {NovusFileType::Material, QStringLiteral("map-globe-symbolic")},
                                                     {NovusFileType::LuaBytecode, QStringLiteral("text-x-lua")},
                                                     {NovusFileType::HardwareCursor, QStringLiteral("cursor-arrow-symbolic")},
                                                     {NovusFileType::SharedGroup, QStringLiteral("object-group-symbolic")},
                                                     {NovusFileType::TimelineMotion, QStringLiteral("preferences-desktop-animations")},
                                                     {NovusFileType::Shader, QStringLiteral("paint-pattern-symbolic")},
                                                     {NovusFileType::SoundCompressedData, QStringLiteral("music-note-16th-symbolic")}};

const static QMap<NovusFileType, std::function<const char *(Platform, physis_Buffer)>> typeToDebug{
    {NovusFileType::LayerGroupBinary, physis_lgb_debug},
    {NovusFileType::LayerVariableBinary, physis_lvb_debug},
    {NovusFileType::SharedGroup, physis_sgb_debug},
    {NovusFileType::UILayoutDefinition, physis_uld_debug},
    {NovusFileType::CutsceneBinary, physis_cutb_debug},
    {NovusFileType::Material, physis_mtrl_debug},
    {NovusFileType::AnimatedVisualEffect, physis_avfx_debug},
    {NovusFileType::PlayerCollisionBinary, physis_pcb_debug},
    {NovusFileType::SoundCompressedData, physis_scd_debug},
    {NovusFileType::Shader, physis_shcd_debug},
    {NovusFileType::ShaderPackage, physis_shpk_debug},
    {NovusFileType::ExcelData, physis_exd_debug},
    {NovusFileType::ExcelHeader, physis_exh_debug},
    {NovusFileType::Dictionary, physis_dic_debug},
    {NovusFileType::Model, physis_mdl_debug},
    {NovusFileType::LightClippingBinary, physis_lcb_debug},
    {NovusFileType::UnderwaterBinary, physis_uwb_debug},
    {NovusFileType::SkyVisibilityBinary, physis_svb_debug},
    {NovusFileType::Terrain, physis_tera_debug},
    {NovusFileType::Skeleton, physis_skeleton_debug},
    {NovusFileType::StainingTemplate, physis_stm_debug},
    {NovusFileType::PreBoneDeformer, physis_pbd_debug},
    {NovusFileType::CharaMakeParams, physis_cmp_debug},
    {NovusFileType::TimelineMotion, physis_tmb_debug},
    {NovusFileType::EnvironmentBinary, physis_envb_debug},
    {NovusFileType::EnvironmentSoundScapeBinary, physis_essb_debug},
    {NovusFileType::AmbientSet, physis_amb_debug},
    {NovusFileType::ObjectBehaviorSetBinary, physis_obsb_debug},
    {NovusFileType::Pap, physis_pap_debug},
    {NovusFileType::Fdt, physis_fdt_debug},
    {NovusFileType::PhysicsBinary, physis_phyb_debug},
    {NovusFileType::AttachOffset, physis_atch_debug},
    {NovusFileType::BindPoint, physis_eid_debug},
    {NovusFileType::Texture, physis_tex_debug},
    {NovusFileType::GrassGridData, physis_ggd_debug},
    {NovusFileType::GrassZoneData, physis_gzd_debug},
    {NovusFileType::ShaderParameterMap, physis_spm_debug},
    {NovusFileType::CloudDataBinary, physis_cldb_debug}};

const static QMap<std::array<uint8_t, 4>, NovusFileType> magicToType{
    {{0x70, 0x61, 0x70, 0x20}, NovusFileType::Pap},
    {{0x43, 0x55, 0x54, 0x42}, NovusFileType::CutsceneBinary},
    {{0x53, 0x45, 0x44, 0x42}, NovusFileType::SoundCompressedData},
    {{0x53, 0x47, 0x42, 0x31}, NovusFileType::SharedGroup},
    {{0x58, 0x46, 0x56, 0x41}, NovusFileType::AnimatedVisualEffect},
    {{0x45, 0x4E, 0x56, 0x42}, NovusFileType::EnvironmentBinary},
    {{0x4F, 0x42, 0x53, 0x42}, NovusFileType::ObjectBehaviorSetBinary},
    {{0x62, 0x6C, 0x6B, 0x73}, NovusFileType::Skeleton},
    {{0x45, 0x58, 0x44, 0x46}, NovusFileType::ExcelData},
    {{0x45, 0x58, 0x48, 0x46}, NovusFileType::ExcelHeader},
    {{0x53, 0x68, 0x43, 0x64}, NovusFileType::Shader},
    {{0x53, 0x68, 0x50, 0x6B}, NovusFileType::ShaderPackage},
    {{0x1B, 0x4C, 0x75, 0x61}, NovusFileType::LuaBytecode},
    {{0x89, 0x50, 0x4E, 0x47}, NovusFileType::Png},
    {{0x20, 0x64, 0x67, 0x67}, NovusFileType::GrassGridData},
    {{0x53, 0x56, 0x42, 0x31}, NovusFileType::SkyVisibilityBinary},
    {{0x55, 0x57, 0x42, 0x31}, NovusFileType::UnderwaterBinary},
    {{0x4C, 0x56, 0x42, 0x31}, NovusFileType::LayerVariableBinary},
    {{0x4C, 0x43, 0x42, 0x31}, NovusFileType::LightClippingBinary},
    {{0x41, 0x4D, 0x42, 0x00}, NovusFileType::AmbientSet},
};

const static QMap<std::array<uint8_t, 2>, NovusFileType> shortMagicToType{
    {{0x4D, 0x53}, NovusFileType::StainingTemplate},
};

NovusFileType FileTypes::getFileType(const QString &extension)
{
    return extensionToType.value(extension, NovusFileType::Unknown);
}

QString FileTypes::getFiletypeName(const NovusFileType fileType)
{
    if (typeToName.contains(fileType)) {
        return typeToName.value(fileType);
    }
    return typeToName.value(NovusFileType::Unknown);
}

QString FileTypes::getFiletypeIcon(const NovusFileType fileType)
{
    if (typeToIcon.contains(fileType)) {
        return typeToIcon.value(fileType);
    }
    return typeToIcon.value(NovusFileType::Unknown);
}

QString FileTypes::printDebugInformation(const NovusFileType fileType, const Platform platform, const physis_Buffer buffer)
{
    if (typeToDebug.contains(fileType)) {
        const auto stringPtr = typeToDebug[fileType](platform, buffer);
        if (stringPtr != nullptr) {
            return QString::fromStdString(stringPtr);
        }
    }
    return i18n("No debug information available. If this is unexpected, please report this a bug (and include the file path!)");
}

NovusFileType FileTypes::guessFileType(const physis_Buffer buffer)
{
    std::array<uint8_t, 4> magic{};
    if (buffer.size >= 4) {
        std::memcpy(magic.data(), buffer.data, 4);

        if (magicToType.contains(magic)) {
            return magicToType[magic];
        }

        std::array<uint8_t, 2> shortMagic{};
        std::memcpy(shortMagic.data(), magic.data(), 2);
        if (shortMagicToType.contains(shortMagic)) {
            return shortMagicToType[shortMagic];
        }
    }
    return NovusFileType::Unknown;
}

bool FileTypes::isDebugInformationApplicable(const NovusFileType fileType)
{
    if (fileType == NovusFileType::LuaBytecode) {
        // Lua bytecode is literally just that: bytecode. We won't have a way to show that unless I write a nice parser.
        return false;
    }
    if (fileType == NovusFileType::Unknown) {
        // Unknown files have no useful debug representation, of course.
        return false;
    }
    return true;
}
