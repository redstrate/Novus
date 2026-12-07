// SPDX-FileCopyrightText: 2024 Joshua Goins <josh@redstrate.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "mtrlpart.h"

#include "filecache.h"

#include <KLocalizedString>
#include <QFormLayout>
#include <QGroupBox>
#include <QScrollArea>
#include <QSpinBox>
#include <QVBoxLayout>
#include <physis.hpp>

#include "knownvalues.h"
#include "pathedit.h"
#include "texpart.h"

MtrlPart::MtrlPart(FileCache &cache, QWidget *parent)
    : QWidget(parent)
    , m_cache(cache)
{
    m_itemsLayout = new QVBoxLayout(this);

    auto shaderPackageLayout = new QFormLayout();
    m_itemsLayout->addLayout(shaderPackageLayout);

    m_shaderPackageName = new PathEdit();
    m_shaderPackageName->setReadOnly(true);
    shaderPackageLayout->addRow(i18n("Shader Package:"), m_shaderPackageName);

    m_tabWidget = new QTabWidget();
    m_itemsLayout->addWidget(m_tabWidget);

    auto propertiesTab = new QScrollArea();
    propertiesTab->setWidgetResizable(true);

    auto propertiesTabLayoutHolder = new QWidget();
    propertiesTab->setWidget(propertiesTabLayoutHolder);

    m_propertiesLayout = new QVBoxLayout();
    m_propertiesLayout->setSizeConstraints(QLayout::SetMinAndMaxSize, QLayout::SetMinAndMaxSize);
    propertiesTabLayoutHolder->setLayout(m_propertiesLayout);

    auto texturesTab = new QScrollArea();
    texturesTab->setWidgetResizable(true);

    auto texturesTabLayoutHolder = new QWidget();
    texturesTab->setWidget(texturesTabLayoutHolder);

    m_texturesLayout = new QVBoxLayout();
    m_texturesLayout->setSizeConstraints(QLayout::SetMinAndMaxSize, QLayout::SetMinAndMaxSize);
    texturesTabLayoutHolder->setLayout(m_texturesLayout);

    auto constantsTab = new QScrollArea();
    constantsTab->setWidgetResizable(true);

    auto constantsTabLayoutHolder = new QWidget();
    constantsTab->setWidget(constantsTabLayoutHolder);

    m_constantsLayout = new QVBoxLayout();
    m_constantsLayout->setSizeConstraints(QLayout::SetMinAndMaxSize, QLayout::SetMinAndMaxSize);
    constantsTabLayoutHolder->setLayout(m_constantsLayout);

    m_tabWidget->addTab(texturesTab, i18n("Textures"));
    m_tabWidget->addTab(propertiesTab, i18n("Parameters"));
    m_tabWidget->addTab(constantsTab, i18n("Constants"));

    setLayout(m_itemsLayout);

    rebuild();
}

MtrlPart::~MtrlPart()
{
    physis_shpk_free(&m_shpk);
}

void MtrlPart::load(const physis_Material &file)
{
    m_material = file;
    if (m_material.shpk_name != nullptr) {
        const QString shpkPath = QStringLiteral("shader/sm5/shpk/%1").arg(QString::fromUtf8(m_material.shpk_name));
        m_shaderPackageName->setPath(shpkPath);

        const auto shpkData = m_cache.read(shpkPath);
        if (shpkData.data != nullptr) {
            physis_shpk_free(&m_shpk);
            m_shpk = physis_shpk_parse(m_cache.platform(), shpkData);
        }
    }
    rebuild();
}

void MtrlPart::rebuild() const
{
    const QLayoutItem *child = nullptr;
    while ((child = m_propertiesLayout->takeAt(0)) != nullptr) {
        child->widget()->setParent(nullptr);
        child->widget()->deleteLater();
    }

    for (uint32_t i = 0; i < m_shpk.num_material_keys; i++) {
        const auto materialKey = m_shpk.material_keys[i];

        const auto groupBox = new QGroupBox();
        m_propertiesLayout->addWidget(groupBox);

        groupBox->setTitle(QString::fromStdString(nameFromCrc(materialKey.id)));

        uint32_t value = 0;

        bool found = false;
        for (uint32_t j = 0; j < m_material.num_shader_keys; j++) {
            const auto shaderKey = m_material.shader_keys[j];

            if (shaderKey.category == materialKey.id) {
                value = shaderKey.value;
                found = true;
            }
        }

        // Fall back to default value
        if (!found) {
            value = materialKey.default_value;
        }

        const auto layout = new QFormLayout();
        groupBox->setLayout(layout);

        const auto label = new QLabel();
        label->setText(QString::fromStdString(nameFromCrc(value)));
        label->setTextInteractionFlags(Qt::TextBrowserInteraction);

        layout->addRow(i18n("Value:"), label);
    }

    while ((child = m_texturesLayout->takeAt(0)) != nullptr) {
        child->widget()->setParent(nullptr);
        child->widget()->deleteLater();
    }

    for (uint32_t i = 0; i < m_material.num_samplers; i++) {
        const auto sampler = m_material.samplers[i];

        QString name = QString::fromStdString(nameFromCrc(sampler.texture_usage));

        const auto groupBox = new QGroupBox(name);
        m_texturesLayout->addWidget(groupBox);

        const auto layout = new QFormLayout();
        groupBox->setLayout(layout);

        if (sampler.texture_index < m_material.num_textures) {
            const auto file = m_cache.read(QString::fromUtf8(m_material.textures[sampler.texture_index]));

            const auto texWidget = new TexPart();
            texWidget->setMaximumHeight(50); // We don't need to see the textures at their full-size here
            Q_UNUSED(texWidget->loadTex(m_cache.platform(), file));
            layout->addWidget(texWidget);

            const auto texturePath = new PathEdit();
            texturePath->setPath(QString::fromStdString(m_material.textures[sampler.texture_index]));
            texturePath->setReadOnly(true);
            layout->addRow(i18n("Path:"), texturePath);
        }
    }

    while ((child = m_constantsLayout->takeAt(0)) != nullptr) {
        child->widget()->setParent(nullptr);
        child->widget()->deleteLater();
    }

    for (uint32_t i = 0; i < m_material.num_constants; i++) {
        const auto constant = m_material.constants[i];

        QString name = QString::fromStdString(nameFromCrc(constant.id));

        const auto valueLayout = new QHBoxLayout();
        m_constantsLayout->addLayout(valueLayout);

        const auto label = new QLabel();
        label->setText(name);
        label->setTextInteractionFlags(Qt::TextBrowserInteraction);
        valueLayout->addWidget(label);

        const auto firstElemSpinBox = new QDoubleSpinBox();
        firstElemSpinBox->setValue(constant.values[0]);
        firstElemSpinBox->setReadOnly(true);
        valueLayout->addWidget(firstElemSpinBox);

        const auto secondElemSpinBox = new QDoubleSpinBox();
        secondElemSpinBox->setValue(constant.values[1]);
        secondElemSpinBox->setReadOnly(true);
        valueLayout->addWidget(secondElemSpinBox);

        const auto thirdElemSpinBox = new QDoubleSpinBox();
        thirdElemSpinBox->setValue(constant.values[2]);
        thirdElemSpinBox->setReadOnly(true);
        valueLayout->addWidget(thirdElemSpinBox);

        const auto fourthElemSpinBox = new QDoubleSpinBox();
        fourthElemSpinBox->setValue(constant.values[3]);
        fourthElemSpinBox->setReadOnly(true);
        valueLayout->addWidget(fourthElemSpinBox);
    }
}

#include "moc_mtrlpart.cpp"
