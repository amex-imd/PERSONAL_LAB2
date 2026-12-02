#ifndef __IMD_RENDER_CONTEXT_H__
#define __IMD_RENDER_CONTEXT_H__

#include "pull/scene.h"
#include "cam/cam.h"
#include "render/buf.h"
#include "proj/iproj.h"
#include "math/mat.h"
#include "ray/irayIntersect.h"


#include "light/ambientLight.h"
#include "light/directionalLight.h"
#include "light/pointLight.h"
#include "light/spotLight.h"

#include <vector>

namespace IMD {
    class ILightingModel;
    
    enum class RenderMode { // Режимы отрисовки
        Vertices, // Отображение только вершин
        Wireframe, // Каркасная отрисовка
        Solid, // Сплошная заливка без освещения
        Shaded // Отрисовка с учётом освещения
    };
    struct RenderSettings { // Настройки рендеринга
        RenderMode mode = RenderMode::Solid; // Режим отоборажения
        bool clearColorBuffer = true; // Цветовая очистка буфера перед рендерингом
        bool clearDepthBuffer = true; // Глубинная очистка буфера перед рендерингом
        bool multithreading = true; // Многопоточность
    };
    struct RenderContext { // Контекст рендеринга
        const Scene* scene = nullptr; // Указатель на загруженную сцену
        const Cam* camera = nullptr; // Указатель на камеру
        const IProj* projection = nullptr; // Указатель на проекцию
        Buf* buffer = nullptr; // Указатель на буфер
        const RenderSettings* settings = nullptr; // Указатель на настройки рендеринга
        const ILightingModel* lightingModel = nullptr;
        const IRayIntersect* rayIntersect = nullptr;

        const AmbientLight* ambientLight = nullptr; // Указатель на фоновый источник света
        std::vector<const DirectionalLight*> directionalLights; // Направленные источники света
        std::vector<const PointLight*> pointLights; // Точечные источники света
        std::vector<const SpotLight*> spotLights; // Прожекторы

        Mat4 modelMat = Mat4::identity(); // Матрица аффинных преобразований сцены

        RenderContext() = default;
    };
}

#endif