// SPDX-FileCopyrightText: 2024 Joshua Goins <josh@redstrate.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

#include "novuscommon_export.h"

#include <physis.hpp>

enum class NovusFileType {
    Unknown,
    ExcelList,
    ExcelHeader,
    ExcelData,
    Model,
    Texture,
    ShaderPackage,
    CharaMakeParams,
    Skeleton,
    Dictionary,
    Material,
    LuaBytecode,
    HardwareCursor,
    SharedGroup,
    TimelineMotion,
    Shader,
    LayerGroupBinary,
    LayerVariableBinary,
    UILayoutDefinition,
    CutsceneBinary,
    AnimatedVisualEffect,
    PlayerCollisionBinary,
    SoundCompressedData,
    UIGeneratedData,
    LightClippingBinary,
    UnderwaterBinary,
    SkyVisibilityBinary,
    Terrain,
    StainingTemplate,
    PreBoneDeformer,
    EnvironmentBinary,
    EnvironmentSoundScapeBinary,
    AmbientSet,
    ObjectBehaviorSetBinary,
    Pap, // TODO: what would this be called?
    Png,
    Fdt,
    PhysicsBinary,
    AttachOffset,
    BindPoint,
    GrassZoneData,
    GrassGridData,
    ShaderParameterMap,
    CloudDataBinary,
};

class NOVUSCOMMON_EXPORT FileTypes
{
public:
    static NovusFileType getFileType(const QString &extension);

    static QString getFiletypeName(NovusFileType fileType);
    static QString getFiletypeIcon(NovusFileType fileType);
    static QString printDebugInformation(NovusFileType fileType, Platform platform, physis_Buffer buffer);
    static NovusFileType guessFileType(physis_Buffer buffer);
    static bool isDebugInformationApplicable(NovusFileType fileType);
};
