#include "render/LambertLighting.h"

#include "math/vec.h"

#include <algorithm>
#include <cmath>

namespace IMD {

    // Вычисляет диффузную составляющую освещения
    static Vec3 diffuse(const Material* material, const ILight* light, const Vec3& normal, const Vec3& direction, float attenuation = 1.f)
    {
        if (!light->enabled()) return Vec3(0.f, 0.f, 0.f);

        float intensity = std::max(0.f, normal.dot(direction));

        Vec3 color(
            material->diffuseColor.x * light->color().x,
            material->diffuseColor.y * light->color().y,
            material->diffuseColor.z * light->color().z
        );

        return color * (intensity * light->intensity() * attenuation);
    }

    Vec3 LambertLighting::illuminate(const RenderContext& context, const Vec3& position, const Vec3& normal, size_t materialIndex) const // Вычисляет итоговый цвет точки с учётом освещения
    {
        if (!context.scene) return Vec3(0.f, 0.f, 0.f);

        const Material* material = context.scene->material(materialIndex);

        if (!material) return Vec3(0.f, 0.f, 0.f);

        Vec3 N = normal.normalize(); // Единичный вектор нормали
        Vec3 res = material->emissionColor; // Собственное свечение материала

        if (N.length() <= EPSILON) return res;

        // Фоновое освещение
        if (context.ambientLight && context.ambientLight->enabled()) {
            Vec3 ambient(
                material->ambientColor.x * context.ambientLight->color().x,
                material->ambientColor.y * context.ambientLight->color().y,
                material->ambientColor.z * context.ambientLight->color().z
            );

            res += ambient * context.ambientLight->intensity();
        }

        // Направленные источники света
        for (const DirectionalLight* light : context.directionalLights) {
            if (!light || !light->enabled()) continue;

            Vec3 L = -light->direction().normalize(); // Направление от точки к источнику света

            res += diffuse(material, light, N, L);
        }

        // Точечные источники света
        for (const PointLight* light : context.pointLights) {
            if (!light || !light->enabled()) continue;

            Vec3 delta = light->position() - position;
            float distance = delta.length();

            if (distance <= 0.f || distance >= light->range()) continue;

            Vec3 L = delta / distance;
            float attenuation = 1.f - distance / light->range();

            res += diffuse(material, light, N, L, attenuation);
        }

        // Прожекторы
        for (const SpotLight* light : context.spotLights) {
            if (!light || !light->enabled()) continue;

            Vec3 delta = light->position() - position;
            float distance = delta.length();

            if (distance <= 0.f || distance >= light->range()) continue;

            Vec3 L = delta / distance;
            Vec3 D = light->direction().normalize();

            // Угол между направлением прожектора и направлением на точку
            float cosAngle = D.dot(-L);

            float innerCos = std::cos(light->innerAngle());
            float outerCos = std::cos(light->outerAngle());

            if (cosAngle <= outerCos) continue;

            float spotFactor = 1.f;

            if (innerCos > outerCos) {
                spotFactor = std::clamp((cosAngle - outerCos) / (innerCos - outerCos), 0.f, 1.f);
            }

            float attenuation = (1.f - distance / light->range()) * spotFactor;

            res += diffuse(material, light, N, L, attenuation);
        }

        return res;
    }

}