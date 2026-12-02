#ifndef __IMD_MATERIAL_H__
#define __IMD_MATERIAL_H__

#include "math/vec.h"

#include <string>

namespace IMD
{
    struct Material // Структура материала
    {
        std::string name; // Название материала

        // Основные цвета
        Vec3 ambientColor = Vec3(0.f, 0.f, 0.f); // Цвет фонового освещения (Ka)
        Vec3 diffuseColor = Vec3(1.f, 1.f, 1.f); // Цвет диффузного отражения (Kd)
        Vec3 specularColor = Vec3(0.f, 0.f, 0.f); // Цвет зеркального отражения (Ks)
        Vec3 emissionColor = Vec3(0.f, 0.f, 0.f); // Цвет собственного свечения (Ke)

        // Параметры освещения
        float shininess = 0.f; // Степень зеркального блеска поверхности (Ns)
        float opacity = 1.f; // Непрозрачность материала (d)
        float opticalDensity = 1.f; // Показатель преломления материала (Ni)
        int illuminationModel = 2; // Модель освещения материала (illum)

        // Текстурные карты
        std::string ambientMap; // Текстура фонового освещения (map_Ka)
        std::string diffuseMap; // Текстура диффузного отражения (map_Kd)
        std::string specularMap; // Текстура зеркального отражения (map_Ks)
        std::string shininessMap; // Карта степени зеркального блеска (map_Ns)
        std::string opacityMap; // Карта непрозрачности (map_d)
        std::string bumpMap; // Карта рельефа поверхности (map_Bump / bump)
        std::string displacementMap; // Карта смещения вершин (disp)
        std::string decalMap; // Декальная текстура (decal)
        std::string reflectionMap; // Карта отражений (refl)

        float reflectivity = 0.f;
    };
}

#endif