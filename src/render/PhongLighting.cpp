#include "render/PhongLighting.h"
#include "consts/consts.h"
#include "math/vec.h"
#include "light/ilight.h"
#include "material/material.h"

#include <algorithm>
#include <cmath>

namespace IMD {

    // Вычисляет диффузную и зеркальную составляющие освещения
    static Vec3 phong(const Material* material, const ILight* light, const Vec3& N, const Vec3& L, const Vec3& V, float attenuation = 1.f)
    {
        if (!light->enabled()) return Vec3(0.f, 0.f, 0.f);

        float diffuseIntensity = std::max(0.f, N.dot(L));

        if (diffuseIntensity <= 0.f) return Vec3(0.f, 0.f, 0.f);

        // Диффузная составляющая
        Vec3 diffuseColor(material->diffuseColor.x * light->color().x, material->diffuseColor.y * light->color().y, material->diffuseColor.z * light->color().z);

        Vec3 diffuse = diffuseColor * (diffuseIntensity * light->intensity() * attenuation);

        // Отражённый вектор света
        Vec3 R = (N * (2.f * N.dot(L)) - L).normalize();

        // Зеркальная составляющая
        float specularIntensity = std::pow(std::max(0.f, R.dot(V)), material->shininess);

        Vec3 specularColor(material->specularColor.x * light->color().x, material->specularColor.y * light->color().y, material->specularColor.z * light->color().z);

        Vec3 specular = specularColor * (specularIntensity * light->intensity() * attenuation);

        return diffuse + specular;
    }

    Vec3 PhongLighting::illuminate(const RenderContext& context, const Vec3& position, const Vec3& normal, size_t materialIndex) const // Вычисляет итоговый цвет точки с учётом освещения
    {
        if (!context.scene || !context.camera) return Vec3(0.f, 0.f, 0.f);

        const Material* material = context.scene->material(materialIndex);

        if (!material) return Vec3(0.f, 0.f, 0.f);

        Vec3 N = normal.normalize(); // Единичный вектор нормали
        Vec3 V = (context.camera->position() - position).normalize(); // Направление на камеру
        Vec3 res = material->emissionColor; // Собственное свечение материала

        if (N.length() <= EPSILON) return res;

        // Фоновое освещение
        if (context.ambientLight && context.ambientLight->enabled()) {
            Vec3 ambient( material->ambientColor.x * context.ambientLight->color().x, material->ambientColor.y * context.ambientLight->color().y, material->ambientColor.z * context.ambientLight->color().z);

            res += ambient * context.ambientLight->intensity();
        }

        // Направленные источники света
        for (const DirectionalLight* light : context.directionalLights) {
            if (!light || !light->enabled()) continue;

            Vec3 L = -light->direction().normalize();

            res += phong(material, light, N, L, V);
        }

        // Точечные источники света
        for (const PointLight* light : context.pointLights) {
            if (!light || !light->enabled()) continue;

            Vec3 delta = light->position() - position;
            float distance = delta.length();

            if (distance <= EPSILON || distance >= light->range()) continue;

            Vec3 L = delta / distance;
            float attenuation = 1.f - distance / light->range();

            res += phong(material, light, N, L, V, attenuation);
        }

        // Прожекторы
        for (const SpotLight* light : context.spotLights) {
            if (!light || !light->enabled()) continue;

            Vec3 delta = light->position() - position;
            float distance = delta.length();

            if (distance <= EPSILON || distance >= light->range()) continue;

            Vec3 L = delta / distance;
            Vec3 D = light->direction().normalize();

            // Угол между направлением прожектора и направлением на точку
            float cosAngle = D.dot(-L);

            float innerCos = std::cos(light->innerAngle());
            float outerCos = std::cos(light->outerAngle());

            if (cosAngle <= outerCos) continue;

            float spotFactor = 1.f;

            if (innerCos > outerCos) spotFactor = std::clamp((cosAngle - outerCos) / (innerCos - outerCos), 0.f, 1.f);

            float attenuation = (1.f - distance / light->range()) * spotFactor;

            res += phong(material, light, N, L, V, attenuation);
        }

        return res;
    }

}