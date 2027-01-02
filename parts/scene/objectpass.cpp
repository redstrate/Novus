// SPDX-FileCopyrightText: 2025 Joshua Goins <josh@redstrate.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "objectpass.h"
#include "device.h"
#include "primitives.h"
#include "rendermanager.h"
#include "scenepart.h"
#include "simplerenderer.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include "scenestate.h"
#include "utility.h"

#include <glm/gtc/type_ptr.hpp>

ObjectPass::ObjectPass(RenderManager *renderer, SceneState *appState)
    : m_renderer(renderer)
    , m_device(m_renderer->device())
    , m_appState(appState)
{
    createPipeline();
    createBillboardPipeline();

    // for billboard textures
    VkSamplerCreateInfo samplerInfo = {};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter = VK_FILTER_LINEAR;
    samplerInfo.minFilter = VK_FILTER_LINEAR;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    samplerInfo.maxLod = 1.0f;

    vkCreateSampler(m_device.device, &samplerInfo, nullptr, &m_sampler);

    m_pointLightTexture = addTexture(QStringLiteral(":/point.png"));
    m_spotLightTexture = addTexture(QStringLiteral(":/spot.png"));
    m_planeLightTexture = addTexture(QStringLiteral(":/plane.png"));
    m_directionalLightTexture = addTexture(QStringLiteral(":/directional.png"));
    m_lineLightTexture = addTexture(QStringLiteral(":/line.png"));
    m_chairTexture = addTexture(QStringLiteral(":/chair.png"));
    m_soundTexture = addTexture(QStringLiteral(":/sound.png"));
    m_eobjTexture = addTexture(QStringLiteral(":/eobj.png"));
    m_poprangeTexture = addTexture(QStringLiteral(":/poprange.png"));
    m_envLocationTexture = addTexture(QStringLiteral(":/envlocation.png"));
    m_specularLightTexture = addTexture(QStringLiteral(":/specular.png"));
    m_enpcTexture = addTexture(QStringLiteral(":/enpc.png"));
    m_avfxTexture = addTexture(QStringLiteral(":/avfx.png"));
    m_targetMarkerTexture = addTexture(QStringLiteral(":/targetmarker.png"));

    Primitives::Initialize(m_renderer);
}

ObjectPass::~ObjectPass()
{
    Primitives::Cleanup(m_renderer);

    vkDestroyPipelineLayout(m_device.device, m_pipelineLayout, nullptr);
    vkDestroyPipeline(m_device.device, m_pipeline, nullptr);
}

void ObjectPass::render(const VkCommandBuffer commandBuffer, Camera &camera, const Scene &scene, const std::vector<DrawObjectInstance> &models)
{
    if (dynamic_cast<SimpleRenderer *>(m_renderer->renderer())) {
        VkDebugUtilsLabelEXT labelExt{};
        labelExt.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT;
        labelExt.pLabelName = "Object Pass";
        m_renderer->device().beginDebugMarker(commandBuffer, labelExt);

        addScene(commandBuffer, camera, m_appState->rootScene, scene);

        // Draw AABB boundaries
        if (scene.debugFrustumCulling) {
            for (const auto &model : models) {
                vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline);

                const auto scale = glm::vec3{
                    (model.lastBoundingBox.max[0] - model.lastBoundingBox.min[0]) / 2.0f,
                    (model.lastBoundingBox.max[1] - model.lastBoundingBox.min[1]) / 2.0f,
                    (model.lastBoundingBox.max[2] - model.lastBoundingBox.min[2]) / 2.0f,
                };
                const auto offset = glm::vec3{
                    (model.lastBoundingBox.min[0] + model.lastBoundingBox.max[0]) / 2.0f,
                    (model.lastBoundingBox.min[1] + model.lastBoundingBox.max[1]) / 2.0f,
                    (model.lastBoundingBox.min[2] + model.lastBoundingBox.max[2]) / 2.0f,
                };

                const glm::mat4 vp = camera.perspective * camera.view;
                vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(glm::mat4), &vp);

                auto m = glm::mat4(1.0f);
                m = glm::translate(m, offset);
                m = glm::scale(m, scale);
                vkCmdPushConstants(commandBuffer,
                                   m_pipelineLayout,
                                   VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                                   sizeof(glm::mat4),
                                   sizeof(glm::mat4),
                                   &m);

                constexpr auto color = glm::vec4(0, 0, 1, 1);
                vkCmdPushConstants(commandBuffer,
                                   m_pipelineLayout,
                                   VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                                   sizeof(glm::mat4) * 2,
                                   sizeof(glm::vec4),
                                   &color);

                constexpr auto discardCubeLines = glm::vec4(1);
                vkCmdPushConstants(commandBuffer,
                                   m_pipelineLayout,
                                   VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                                   sizeof(glm::mat4) * 2 + sizeof(glm::vec4),
                                   sizeof(glm::vec4),
                                   &discardCubeLines);

                Primitives::DrawCube(commandBuffer);
            }
        }

        m_renderer->device().endDebugMarker(commandBuffer);
    } else {
        qWarning() << "Can't render object pass in non-simple renderer for now!!";
    }
}

void ObjectPass::createPipeline()
{
    auto debugVertexShader = m_device.loadShaderFromDisk(":/shaders/debug.vert.spv");
    auto debugFragmentShader = m_device.loadShaderFromDisk(":/shaders/debug.frag.spv");

    VkPipelineShaderStageCreateInfo vertexShaderStageInfo = {};
    vertexShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vertexShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertexShaderStageInfo.module = debugVertexShader;
    vertexShaderStageInfo.pName = "main";

    VkPipelineShaderStageCreateInfo fragmentShaderStageInfo = {};
    fragmentShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fragmentShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragmentShaderStageInfo.module = debugFragmentShader;
    fragmentShaderStageInfo.pName = "main";

    const std::array shaderStages = {vertexShaderStageInfo, fragmentShaderStageInfo};

    VkVertexInputBindingDescription vertexBindingDescription = {};
    vertexBindingDescription.stride = sizeof(glm::vec3);

    VkVertexInputAttributeDescription positionAttributeDescription = {};
    positionAttributeDescription.format = VK_FORMAT_R32G32B32_SFLOAT;

    VkPipelineVertexInputStateCreateInfo vertexInputInfo = {};
    vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInputInfo.vertexBindingDescriptionCount = 1;
    vertexInputInfo.pVertexBindingDescriptions = &vertexBindingDescription;
    vertexInputInfo.vertexAttributeDescriptionCount = 1;
    vertexInputInfo.pVertexAttributeDescriptions = &positionAttributeDescription;

    VkPipelineInputAssemblyStateCreateInfo inputAssembly = {};
    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineViewportStateCreateInfo viewportState = {};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rasterizer = {};
    rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.polygonMode = VK_POLYGON_MODE_LINE;
    rasterizer.cullMode = VK_CULL_MODE_NONE;
    rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisampling = {};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState colorBlendAttachment = {};
    colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    VkPipelineColorBlendStateCreateInfo colorBlending = {};
    colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &colorBlendAttachment;

    constexpr std::array dynamicStates = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};

    VkPipelineDynamicStateCreateInfo dynamicState = {};
    dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = dynamicStates.size();
    dynamicState.pDynamicStates = dynamicStates.data();

    VkPushConstantRange pushConstant = {};
    pushConstant.size = sizeof(glm::mat4) * 2 + sizeof(glm::vec4) * 2;
    pushConstant.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

    VkPipelineLayoutCreateInfo pipelineLayoutInfo = {};
    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.pushConstantRangeCount = 1;
    pipelineLayoutInfo.pPushConstantRanges = &pushConstant;

    vkCreatePipelineLayout(m_device.device, &pipelineLayoutInfo, nullptr, &m_pipelineLayout);

    VkPipelineDepthStencilStateCreateInfo depthStencil = {};
    depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencil.depthTestEnable = VK_TRUE;
    depthStencil.depthWriteEnable = VK_TRUE;
    depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;
    depthStencil.maxDepthBounds = 1.0f;

    auto renderer = dynamic_cast<SimpleRenderer *>(m_renderer->renderer());
    if (!renderer) {
        return;
    }

    VkGraphicsPipelineCreateInfo pipelineInfo = {};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.stageCount = shaderStages.size();
    pipelineInfo.pStages = shaderStages.data();
    pipelineInfo.pVertexInputState = &vertexInputInfo;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState = &multisampling;
    pipelineInfo.pColorBlendState = &colorBlending;
    pipelineInfo.pDynamicState = &dynamicState;
    pipelineInfo.pDepthStencilState = &depthStencil;
    pipelineInfo.layout = m_pipelineLayout;
    pipelineInfo.renderPass = renderer->renderPass();

    vkCreateGraphicsPipelines(m_device.device, nullptr, 1, &pipelineInfo, nullptr, &m_pipeline);

    vkDestroyShaderModule(m_device.device, debugVertexShader, nullptr);
    vkDestroyShaderModule(m_device.device, debugFragmentShader, nullptr);
}

void ObjectPass::createBillboardPipeline()
{
    VkDescriptorSetLayoutBinding colorSamplerBinding = {};
    colorSamplerBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    colorSamplerBinding.descriptorCount = 1;
    colorSamplerBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    colorSamplerBinding.binding = 1;

    VkDescriptorSetLayoutCreateInfo layoutInfo = {};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = 1;
    layoutInfo.pBindings = &colorSamplerBinding;

    vkCreateDescriptorSetLayout(m_device.device, &layoutInfo, nullptr, &m_setLayout);

    auto debugVertexShader = m_device.loadShaderFromDisk(":/shaders/billboard.vert.spv");
    auto debugFragmentShader = m_device.loadShaderFromDisk(":/shaders/billboard.frag.spv");

    VkPipelineShaderStageCreateInfo vertexShaderStageInfo = {};
    vertexShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vertexShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertexShaderStageInfo.module = debugVertexShader;
    vertexShaderStageInfo.pName = "main";

    VkPipelineShaderStageCreateInfo fragmentShaderStageInfo = {};
    fragmentShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fragmentShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragmentShaderStageInfo.module = debugFragmentShader;
    fragmentShaderStageInfo.pName = "main";

    const std::array shaderStages = {vertexShaderStageInfo, fragmentShaderStageInfo};

    VkPipelineVertexInputStateCreateInfo vertexInputInfo = {};
    vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

    VkPipelineInputAssemblyStateCreateInfo inputAssembly = {};
    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineViewportStateCreateInfo viewportState = {};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rasterizer = {};
    rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.cullMode = VK_CULL_MODE_NONE;
    rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisampling = {};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState colorBlendAttachment = {};
    colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    colorBlendAttachment.blendEnable = VK_TRUE;
    colorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    colorBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;

    VkPipelineColorBlendStateCreateInfo colorBlending = {};
    colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &colorBlendAttachment;

    constexpr std::array dynamicStates = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};

    VkPipelineDynamicStateCreateInfo dynamicState = {};
    dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = dynamicStates.size();
    dynamicState.pDynamicStates = dynamicStates.data();

    VkPushConstantRange pushConstant = {};
    pushConstant.size = sizeof(glm::mat4) * 2 + sizeof(glm::vec4) * 2;
    pushConstant.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

    VkPipelineLayoutCreateInfo pipelineLayoutInfo = {};
    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.pushConstantRangeCount = 1;
    pipelineLayoutInfo.pPushConstantRanges = &pushConstant;
    pipelineLayoutInfo.setLayoutCount = 1;
    pipelineLayoutInfo.pSetLayouts = &m_setLayout;

    vkCreatePipelineLayout(m_device.device, &pipelineLayoutInfo, nullptr, &m_billboardPipelineLayout);

    VkPipelineDepthStencilStateCreateInfo depthStencil = {};
    depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;
    depthStencil.maxDepthBounds = 1.0f;

    auto renderer = dynamic_cast<SimpleRenderer *>(m_renderer->renderer());
    if (!renderer) {
        return;
    }

    VkGraphicsPipelineCreateInfo pipelineInfo = {};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.stageCount = shaderStages.size();
    pipelineInfo.pStages = shaderStages.data();
    pipelineInfo.pVertexInputState = &vertexInputInfo;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState = &multisampling;
    pipelineInfo.pColorBlendState = &colorBlending;
    pipelineInfo.pDynamicState = &dynamicState;
    pipelineInfo.pDepthStencilState = &depthStencil;
    pipelineInfo.layout = m_billboardPipelineLayout;
    pipelineInfo.renderPass = renderer->renderPass();

    vkCreateGraphicsPipelines(m_device.device, nullptr, 1, &pipelineInfo, nullptr, &m_billboardPipeline);

    vkDestroyShaderModule(m_device.device, debugVertexShader, nullptr);
    vkDestroyShaderModule(m_device.device, debugFragmentShader, nullptr);
}

void ObjectPass::addScene(const VkCommandBuffer commandBuffer, Camera &camera, const ObjectScene &scene, const Scene &renderScene)
{
    for (const auto &lgb : scene.lgbFiles | std::views::values) {
        for (uint32_t i = 0; i < lgb.num_chunks; i++) {
            const auto &chunk = lgb.chunks[i];
            for (uint32_t j = 0; j < chunk.num_layers; j++) {
                const auto &layer = chunk.layers[j];
                if (!scene.isSgb() && !m_appState->visibleLayerIds.contains(layer.id)) {
                    continue;
                }

                addLayer(commandBuffer, camera, layer, scene.combinedTransformation, renderScene);
            }
        }
    }

    for (const auto &lgb : scene.embeddedLgbs) {
        for (uint32_t j = 0; j < lgb.layer_count; j++) {
            const auto &layer = lgb.layers[j];
            if (!scene.isSgb() && !m_appState->visibleLayerIds.contains(layer.id)) {
                continue;
            }

            addLayer(commandBuffer, camera, layer, scene.combinedTransformation, renderScene);
        }
    }

    for (const auto &dropIn : scene.dropIns | std::views::values) {
        for (const auto &layer : dropIn.layers) {
            for (const auto &object : layer.objects) {
                vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline);

                glm::mat4 vp = camera.perspective * camera.view;

                vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(glm::mat4), &vp);

                auto m = glm::mat4(1.0f);
                m = glm::translate(m, glm::make_vec3(object.position));

                vkCmdPushConstants(commandBuffer,
                                   m_pipelineLayout,
                                   VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                                   sizeof(glm::mat4),
                                   sizeof(glm::mat4),
                                   &m);

                auto color = glm::vec4(0.5, 0.5, 0.5, 1);
                if (m_appState->selectedDropInObject && m_appState->selectedDropInObject.value() == &object) {
                    color = glm::vec4(1, 0, 0, 1);
                }

                vkCmdPushConstants(commandBuffer,
                                   m_pipelineLayout,
                                   VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                                   sizeof(glm::mat4) * 2,
                                   sizeof(glm::vec4),
                                   &color);

                constexpr auto discardCubeLines = glm::vec4(1);
                vkCmdPushConstants(commandBuffer,
                                   m_pipelineLayout,
                                   VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                                   sizeof(glm::mat4) * 2 + sizeof(glm::vec4),
                                   sizeof(glm::vec4),
                                   &discardCubeLines);

                Primitives::DrawCube(commandBuffer);
            }
        }
    }

    for (const auto &nestedScene : scene.nestedScenes | std::views::values) {
        if (!scene.isSgb() && m_appState->visibleLayerIds.contains(nestedScene.originatingSgbLayerId)) {
            addScene(commandBuffer, camera, nestedScene, renderScene);
        }
    }
}

void ObjectPass::addLayer(VkCommandBuffer commandBuffer,
                          const Camera &camera,
                          const physis_Layer &layer,
                          const Transformation &rootTransformation,
                          const Scene &renderScene)
{
    for (uint32_t z = 0; z < layer.num_objects; z++) {
        const auto &object = layer.objects[z];

        glm::mat4 vp = camera.perspective * camera.view;

        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline);

        vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(glm::mat4), &vp);

        const auto combinedTransform = addTransformation(rootTransformation, object.transform);

        const auto setModel = [this, &combinedTransform, &commandBuffer](const glm::vec3 relativePosition, const glm::vec3 scaleMultiplier = glm::vec3(1)) {
            auto m = glm::mat4(1.0f);
            m = glm::translate(m,
                               glm::vec3{combinedTransform.translation[0], combinedTransform.translation[1], combinedTransform.translation[2]}
                                   + relativePosition);
            m *= glm::mat4_cast(glm::quat(glm::vec3(combinedTransform.rotation[0], combinedTransform.rotation[1], combinedTransform.rotation[2])));
            m = glm::scale(m, glm::vec3{combinedTransform.scale[0], combinedTransform.scale[1], combinedTransform.scale[2]} * scaleMultiplier);

            vkCmdPushConstants(commandBuffer,
                               m_pipelineLayout,
                               VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                               sizeof(glm::mat4),
                               sizeof(glm::mat4),
                               &m);
        };
        setModel({});

        // Used for billboards
        auto billboardColor = glm::vec4(1, 1, 1, 0.5);
        if (m_appState->selectedObject && m_appState->selectedObject.value() == &object) {
            billboardColor = glm::vec4(1);
        }

        // Used for debug meshes
        auto debugColor = glm::vec4(0.5, 0.5, 0.5, 1.0);
        if (m_appState->selectedObject && m_appState->selectedObject.value() == &object) {
            debugColor = glm::vec4(1, 0, 0, 1);
        }

        vkCmdPushConstants(commandBuffer,
                           m_pipelineLayout,
                           VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                           sizeof(glm::mat4) * 2,
                           sizeof(glm::vec4),
                           &debugColor);

        auto discardCubeLines = glm::vec4(0);
        vkCmdPushConstants(commandBuffer,
                           m_pipelineLayout,
                           VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                           sizeof(glm::mat4) * 2 + sizeof(glm::vec4),
                           sizeof(glm::vec4),
                           &discardCubeLines);

        const auto decideBasedOnTrigger = [this, commandBuffer](const physis_TriggerBoxInstanceObject &trigger) {
            auto discardCubeLines = glm::vec4(0);
            vkCmdPushConstants(commandBuffer,
                               m_pipelineLayout,
                               VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                               sizeof(glm::mat4) * 2 + sizeof(glm::vec4),
                               sizeof(glm::vec4),
                               &discardCubeLines);

            switch (trigger.trigger_box_shape) {
            case TriggerBoxShape::Box: {
                discardCubeLines = glm::vec4(1);
                vkCmdPushConstants(commandBuffer,
                                   m_pipelineLayout,
                                   VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                                   sizeof(glm::mat4) * 2 + sizeof(glm::vec4),
                                   sizeof(glm::vec4),
                                   &discardCubeLines);

                Primitives::DrawCube(commandBuffer);
            } break;
            case TriggerBoxShape::Sphere:
                Primitives::DrawSphere(commandBuffer);
                break;
            case TriggerBoxShape::Cylinder:
                Primitives::DrawCylinder(commandBuffer);
                break;
            case TriggerBoxShape::Plane:
                Primitives::DrawPlane(commandBuffer);
                break;
                // Unsupported ones
            case TriggerBoxShape::None:
            case TriggerBoxShape::Mesh:
            case TriggerBoxShape::PlaneTwoSided:
                break;
            }
        };

        const auto decideBasedOnRange = [this, commandBuffer](const physis_RangeInstanceObject &range) {
            switch (range.shape) {
            case RangeShape::Box: {
                const glm::vec4 discardCubeLines = glm::vec4(1);
                vkCmdPushConstants(commandBuffer,
                                   m_pipelineLayout,
                                   VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                                   sizeof(glm::mat4) * 2 + sizeof(glm::vec4),
                                   sizeof(glm::vec4),
                                   &discardCubeLines);

                Primitives::DrawCube(commandBuffer);
            } break;
            case RangeShape::Sphere:
                Primitives::DrawSphere(commandBuffer);
                break;
            case RangeShape::Cylinder:
                Primitives::DrawCylinder(commandBuffer);
                break;
            case RangeShape::Plane:
                Primitives::DrawPlane(commandBuffer);
                break;
            case RangeShape::None:
                break;
            }
        };

        const auto pos = glm::make_vec3(combinedTransform.translation);

        switch (object.data.tag) {
        case physis_LayerEntry::Tag::MapRange:
            decideBasedOnTrigger(object.data.map_range._0.parent_data);
            break;
        case physis_LayerEntry::Tag::EventRange:
            decideBasedOnTrigger(object.data.event_range._0.parent_data);
            break;
        case physis_LayerEntry::Tag::ExitRange:
            decideBasedOnTrigger(object.data.exit_range._0.parent_data);
            break;
        case physis_LayerEntry::Tag::PrefetchRange:
            decideBasedOnTrigger(object.data.prefetch_range._0.parent_data);
            break;
        case physis_LayerEntry::Tag::CollisionBox: {
            if (renderScene.collision) {
                decideBasedOnTrigger(object.data.collision_box._0.parent_data);
            }
        } break;
        case physis_LayerEntry::Tag::PopRange: {
            // Only show positions when the PopRange is selected to reduce the noise...
            if (m_appState->selectedObject && m_appState->selectedObject.value() == &object) {
                for (uint32_t i = 0; i < object.data.pop_range._0.position_count; i++) {
                    setModel({object.data.pop_range._0.positions[i][0], object.data.pop_range._0.positions[i][1], object.data.pop_range._0.positions[i][2]},
                             glm::vec3(0.1));
                    Primitives::DrawCube(commandBuffer);
                }
            }
            drawBillboard(commandBuffer, camera, m_poprangeTexture, billboardColor, pos);
        } break;
        case physis_LayerEntry::Tag::ClientPath: {
            // Only show positions when the PopRange is selected to reduce the noise...
            if (m_appState->selectedObject && m_appState->selectedObject.value() == &object) {
                for (uint32_t i = 0; i < object.data.client_path._0.parent_data.control_point_count; i++) {
                    setModel({object.data.client_path._0.parent_data.control_points[i].position[0],
                              object.data.client_path._0.parent_data.control_points[i].position[1],
                              object.data.client_path._0.parent_data.control_points[i].position[2]},
                             glm::vec3(0.1));
                    Primitives::DrawCube(commandBuffer);
                }
            }
            drawBillboard(commandBuffer, camera, m_poprangeTexture, billboardColor, pos);
        } break;
        case physis_LayerEntry::Tag::Light: {
            auto lightColor = glm::vec4(object.data.light._0.color.red / 255.0f,
                                        object.data.light._0.color.green / 255.0f,
                                        object.data.light._0.color.blue / 255.0f,
                                        object.data.light._0.color.alpha / 255.0f);
            if (m_appState->selectedObject && m_appState->selectedObject.value() == &object) {
                lightColor = billboardColor;
            }
            switch (object.data.light._0.shape) {
            case LightShape::None:
                break;
            case LightShape::World:
                drawBillboard(commandBuffer, camera, m_directionalLightTexture, lightColor, pos);
                break;
            case LightShape::Point:
                drawBillboard(commandBuffer, camera, m_pointLightTexture, lightColor, pos);
                break;
            case LightShape::Spot:
                drawBillboard(commandBuffer, camera, m_spotLightTexture, lightColor, pos);
                break;
            case LightShape::Flat:
                drawBillboard(commandBuffer, camera, m_planeLightTexture, lightColor, pos);
                break;
            case LightShape::Line:
                drawBillboard(commandBuffer, camera, m_lineLightTexture, lightColor, pos);
                break;
            case LightShape::Specular:
                drawBillboard(commandBuffer, camera, m_specularLightTexture, lightColor, pos);
                break;
            default:
                qWarning() << "Unsupported light type for billboard:" << static_cast<int>(object.data.light._0.shape);
                break;
            }
        } break;
        case physis_LayerEntry::Tag::BgPart:
        case physis_LayerEntry::Tag::SharedGroup:
            break;
        case physis_LayerEntry::Tag::ChairMarker:
            drawBillboard(commandBuffer, camera, m_chairTexture, billboardColor, pos);
            break;
        case physis_LayerEntry::Tag::Sound: {
            // they're also sized i think
            const glm::vec4 discardCubeLines = glm::vec4(1);
            vkCmdPushConstants(commandBuffer,
                               m_pipelineLayout,
                               VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                               sizeof(glm::mat4) * 2 + sizeof(glm::vec4),
                               sizeof(glm::vec4),
                               &discardCubeLines);

            Primitives::DrawCube(commandBuffer);

            drawBillboard(commandBuffer, camera, m_soundTexture, billboardColor, pos);
        } break;
        case physis_LayerEntry::Tag::EventObject:
            drawBillboard(commandBuffer, camera, m_eobjTexture, billboardColor, pos);
            break;
        case physis_LayerEntry::Tag::EnvLocation:
            drawBillboard(commandBuffer, camera, m_envLocationTexture, billboardColor, pos);
            break;
        case physis_LayerEntry::Tag::EventNpc:
            drawBillboard(commandBuffer, camera, m_enpcTexture, billboardColor, pos);
            break;
        case physis_LayerEntry::Tag::Vfx:
            drawBillboard(commandBuffer, camera, m_avfxTexture, billboardColor, pos);
            break;
        case physis_LayerEntry::Tag::TargetMarker:
            drawBillboard(commandBuffer, camera, m_targetMarkerTexture, billboardColor, pos);
            break;
        case physis_LayerEntry::Tag::DoorRange:
            decideBasedOnRange(object.data.door_range._0.parent_data);
            break;
        case physis_LayerEntry::Tag::ClickableRange:
            decideBasedOnRange(object.data.door_range._0.parent_data);
            break;
        case physis_LayerEntry::Tag::SphereCastRange:
            Primitives::DrawSphere(commandBuffer);
            break;
        default: {
            constexpr auto discardCubeLines = glm::vec4(1);
            vkCmdPushConstants(commandBuffer,
                               m_pipelineLayout,
                               VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                               sizeof(glm::mat4) * 2 + sizeof(glm::vec4),
                               sizeof(glm::vec4),
                               &discardCubeLines);

            Primitives::DrawCube(commandBuffer);
        } break;
        }
    }
}

void ObjectPass::drawBillboard(const VkCommandBuffer commandBuffer,
                               const Camera &camera,
                               const Texture &texture,
                               const glm::vec4 color,
                               const glm::vec3 position)
{
    const auto distance = glm::distance(camera.position, position);
    if (distance > MAX_DEBUG_DRAW_DISTANCE) {
        return;
    }

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_billboardPipeline);
    vkCmdBindDescriptorSets(commandBuffer,
                            VK_PIPELINE_BIND_POINT_GRAPHICS,
                            m_billboardPipelineLayout,
                            0,
                            1,
                            &m_cachedBillboardTextures[texture.image],
                            0,
                            nullptr);

    glm::mat4 vp = camera.perspective * camera.view;
    vp = glm::translate(vp, position);
    vkCmdPushConstants(commandBuffer, m_billboardPipelineLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(glm::mat4), &vp);
    vkCmdPushConstants(commandBuffer,
                       m_billboardPipelineLayout,
                       VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                       sizeof(glm::mat4),
                       sizeof(glm::mat4),
                       &camera.view);

    vkCmdPushConstants(commandBuffer,
                       m_billboardPipelineLayout,
                       VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                       sizeof(glm::mat4) * 2,
                       sizeof(glm::vec4),
                       &color);

    constexpr auto scale = glm::vec4(1, 1, 1, 0);
    vkCmdPushConstants(commandBuffer,
                       m_billboardPipelineLayout,
                       VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                       sizeof(glm::mat4) * 2 + sizeof(glm::vec4),
                       sizeof(glm::vec4),
                       &scale);

    vkCmdDraw(commandBuffer, 4, 1, 0, 0);
}

Texture ObjectPass::addTexture(const QString &path)
{
    QImage image(path);

    // TODO: haha, no
    physis_Texture texture{};
    texture.attribute = TextureAttribute_TEXTURE_TYPE2_D;
    texture.format = TextureFormat::B8G8R8A8_UNORM;
    texture.width = image.width();
    texture.height = image.height();
    texture.depth = 1;
    texture.data = image.bits();
    texture.data_size = image.sizeInBytes();
    texture.mip_levels = 1;
    texture.layers = 1;

    auto tex = m_renderer->addGameTexture(texture);
    m_renderer->device().nameTexture(tex, path.toStdString());

    VkDescriptorSet set;

    VkDescriptorSetAllocateInfo allocateInfo = {};
    allocateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocateInfo.descriptorPool = m_device.descriptorPool;
    allocateInfo.descriptorSetCount = 1;
    allocateInfo.pSetLayouts = &m_setLayout;

    vkAllocateDescriptorSets(m_device.device, &allocateInfo, &set);
    if (set == VK_NULL_HANDLE) {
        qWarning("Failed to allocate a new descriptor set!");
    }

    VkDescriptorImageInfo imageInfo = {};
    imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    imageInfo.imageView = tex.imageView;
    imageInfo.sampler = m_sampler;

    VkWriteDescriptorSet tableDescriptorWrite = {};
    tableDescriptorWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    tableDescriptorWrite.dstSet = set;
    tableDescriptorWrite.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    tableDescriptorWrite.descriptorCount = 1;
    tableDescriptorWrite.pImageInfo = &imageInfo;
    tableDescriptorWrite.dstBinding = 1;

    vkUpdateDescriptorSets(m_device.device, 1, &tableDescriptorWrite, 0, nullptr);

    m_cachedBillboardTextures[tex.image] = set;

    return tex;
}
