#include <glad/glad.h>
#include "Modules/ModuleRenderer.h"

#include <unordered_set>
#include <vector>

#include <glm/gtc/type_ptr.hpp>

#include "Core/Application.h"
#include "Math/Frustum.h"
#include "Modules/ModuleCamera.h"
#include "Modules/ModuleScene.h"
#include "Modules/ModuleWindow.h"
#include "Resources/DebugDraw.h"
#include "Scene/CameraComponent.h"
#include "Scene/GameObject.h"
#include "Scene/MeshComponent.h"
#include "Scene/TextureComponent.h"
#include "Scene/Transform.h"

namespace {

    void SetEnabled(GLenum capability, bool enabled)
    {
        if (enabled)
            glEnable(capability);
        else
            glDisable(capability);
    }

    const CameraComponent* FindCullingCamera(const GameObject& gameObject)
    {
        if (!gameObject.IsActive())
            return nullptr;

        if (const CameraComponent* camera = gameObject.GetComponent<CameraComponent>(); camera && camera->IsActive() && camera->IsCullingCamera())
            return camera;

        for (const auto& child : gameObject.GetChildren())
            if (const CameraComponent* found = FindCullingCamera(*child))
                return found;
        return nullptr;
    }

    void DrawCameraFrustums(const GameObject& gameObject)
    {
        if (!gameObject.IsActive())
            return;

        if (const CameraComponent* camera = gameObject.GetComponent<CameraComponent>(); camera && camera->IsActive())
            DebugDraw::Frustum(camera->ViewProjectionMatrix(), glm::vec3(1.0f, 0.85f, 0.2f));

        for (const auto& child : gameObject.GetChildren())
            DrawCameraFrustums(*child);
    }

    void DrawHighlight(const GameObject& gameObject)
    {
        if (!gameObject.IsActive())
            return;

        if (const MeshComponent* meshComponent = gameObject.GetComponent<MeshComponent>(); meshComponent && meshComponent->IsActive()) {
            glPushMatrix();
            glMultMatrixf(glm::value_ptr(gameObject.GetTransform().WorldMatrix()));
            meshComponent->GetMesh().Draw();
            glPopMatrix();
        }

        for (const auto& child : gameObject.GetChildren())
            DrawHighlight(*child);
    }

    void DrawBounds(const GameObject& gameObject, const Frustum& frustum)
    {
        if (!gameObject.IsActive())
            return;

        if (const MeshComponent* meshComponent = gameObject.GetComponent<MeshComponent>()) {
            const AABB bounds = meshComponent->GetWorldBounds();
            const glm::vec3 color = frustum.Intersects(bounds) ? glm::vec3(0.2f, 0.9f, 0.3f) : glm::vec3(0.9f, 0.2f, 0.2f);
            DebugDraw::Box(bounds, color);
        }

        for (const auto& child : gameObject.GetChildren())
            DrawBounds(*child, frustum);
    }

    // El transform local de cada nodo se apila sobre el del padre
    struct CullingContext {
        const Frustum& frustum;
        const ModuleScene& scene;
        const std::unordered_set<const GameObject*>& visibleStatics;

        bool IsVisible(const GameObject& gameObject, const MeshComponent& meshComponent) const
        {
            if (scene.IsInOctree(gameObject))
                return visibleStatics.count(&gameObject) > 0;
            return frustum.Intersects(meshComponent.GetWorldBounds());
        }
    };

    void DrawGameObject(const GameObject& gameObject, const ModuleRenderer::Settings& settings, const CullingContext& culling, ModuleRenderer::Stats& stats)
    {
        if (!gameObject.IsActive())
            return;

        const glm::mat4 local = gameObject.GetTransform().LocalMatrix();
        glPushMatrix();
        glMultMatrixf(glm::value_ptr(local));

        const MeshComponent* meshComponent = gameObject.GetComponent<MeshComponent>();
        if (meshComponent && meshComponent->IsActive() && settings.frustumCulling && !culling.IsVisible(gameObject, *meshComponent)) {
            ++stats.culled;
            meshComponent = nullptr;
        }

        if (meshComponent && meshComponent->IsActive()) {
            ++stats.drawn;
            const TextureComponent* texture = settings.textures ? gameObject.GetComponent<TextureComponent>() : nullptr;
			const bool useTexture = texture && texture->IsActive();

            if (texture)
                texture->Bind();
            else
				TextureComponent::Unbind();

            meshComponent->GetMesh().Draw();

            if (texture)
                TextureComponent::Unbind();

            if (meshComponent->IsDrawingNormals())
                meshComponent->DrawNormals();
        }

        for (const auto& child : gameObject.GetChildren())
            DrawGameObject(*child, settings, culling, stats);

        glPopMatrix();
    }

}

bool ModuleRenderer::Init()
{
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_NORMALIZE);
    return true;
}

UpdateStatus ModuleRenderer::PreUpdate()
{
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    return UpdateStatus::Continue;
}

UpdateStatus ModuleRenderer::PostUpdate()
{
    if (!sceneBuffer.IsValid())
        return UpdateStatus::Continue;

    const float aspect = static_cast<float>(sceneBuffer.Width()) / static_cast<float>(sceneBuffer.Height());
    ModuleCamera& camera = app.GetCamera();

    sceneBuffer.Bind();
    glClearColor(settings.clearColor[0], settings.clearColor[1], settings.clearColor[2], 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    // Options from the Configuration window
    SetEnabled(GL_DEPTH_TEST, settings.depthTest);
    SetEnabled(GL_CULL_FACE, settings.cullFace);
    SetEnabled(GL_LIGHTING, settings.lighting);
    glPolygonMode(GL_FRONT_AND_BACK, settings.wireframe ? GL_LINE : GL_FILL);

    glMatrixMode(GL_PROJECTION);
    const glm::mat4 projection = camera.ProjectionMatrix(aspect);
    const glm::mat4 view = camera.ViewMatrix();
    const CameraComponent* cullingCamera = FindCullingCamera(app.GetScene().GetRoot());
    const Frustum frustum(cullingCamera ? cullingCamera->ViewProjectionMatrix() : projection * view);

    glLoadMatrixf(glm::value_ptr(projection));
    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(glm::value_ptr(view));

    if (settings.showGrid)
        DrawGrid();

    glColor3f(1.0f, 1.0f, 1.0f);
    ModuleScene& scene = app.GetScene();
    const Octree& octree = scene.GetStaticOctree();
    std::vector<GameObject*> visibleList;
    octree.CollectIntersections(frustum, visibleList);
    const std::unordered_set<const GameObject*> visibleStatics(visibleList.begin(), visibleList.end());

    stats = Stats{};
    DrawGameObject(scene.GetRoot(), settings, CullingContext{ frustum, scene, visibleStatics }, stats);

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    if (settings.showAABBs)
        DrawBounds(app.GetScene().GetRoot(), frustum);
    DrawCameraFrustums(app.GetScene().GetRoot());

    if (settings.showOctree) {
        std::vector<AABB> nodes;
        octree.CollectNodeBounds(nodes);
        for (const AABB& node : nodes)
            DebugDraw::Box(node, glm::vec3(0.2f, 0.8f, 0.9f));
    }
    if (const GameObject* selected = scene.GetSelected()) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glEnable(GL_POLYGON_OFFSET_LINE);
        glPolygonOffset(-1.0f, -1.0f);
        glColor3f(1.0f, 0.6f, 0.1f);
        DrawHighlight(*selected);
        glDisable(GL_POLYGON_OFFSET_LINE);
    }

    if (settings.showPickRay && scene.HasPickRay()) {
        const Ray& ray = scene.GetPickRay();
        DebugDraw::Line(ray.origin, ray.PointAt(scene.GetPickDistance()), glm::vec3(1.0f, 0.2f, 0.9f));
    }
    glColor3f(1.0f, 1.0f, 1.0f);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    sceneBuffer.Unbind();

    const ModuleWindow& window = app.GetWindow();
    glViewport(0, 0, window.Width(), window.Height());

    return UpdateStatus::Continue;
}

void ModuleRenderer::CleanUp()
{
    sceneBuffer.Release();
}

void ModuleRenderer::DrawGrid() const
{
    constexpr int kHalfSize = 50;
    constexpr float kExtent = static_cast<float>(kHalfSize);

    const bool wasLit = glIsEnabled(GL_LIGHTING) == GL_TRUE;
    glDisable(GL_LIGHTING);
    glBegin(GL_LINES);

    glColor3f(0.35f, 0.35f, 0.35f);
    for (int i = -kHalfSize; i <= kHalfSize; ++i) {
        if (i == 0)
            continue;
        const float offset = static_cast<float>(i);
        glVertex3f(offset, 0.0f, -kExtent);
        glVertex3f(offset, 0.0f, kExtent);
        glVertex3f(-kExtent, 0.0f, offset);
        glVertex3f(kExtent, 0.0f, offset);
    }

    // World axes --> X red, Z blue
    glColor3f(0.8f, 0.2f, 0.2f);
    glVertex3f(-kExtent, 0.0f, 0.0f);
    glVertex3f(kExtent, 0.0f, 0.0f);
    glColor3f(0.2f, 0.4f, 0.9f);
    glVertex3f(0.0f, 0.0f, -kExtent);
    glVertex3f(0.0f, 0.0f, kExtent);

    glEnd();
    glColor3f(1.0f, 1.0f, 1.0f);
    if (wasLit)
        glEnable(GL_LIGHTING);
}
