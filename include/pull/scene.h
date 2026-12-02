#ifndef __IMD_SCENE_H__
#define __IMD_SCENE_H__

#include "math/vec.h"
#include "pull/tri.h"
#include "material/material.h"
#include "texture/textureResource.h"

#include <array>
#include <cstddef>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

namespace IMD {
    enum class MaterialMap { // Тип текстурной карты материала
        Ambient, // Карта фонового освещения
        Diffuse, // Карта диффузного цвета
        Specular, // Карта зеркального освещения
        Shininess, // Карта блеска поверхности
        Opacity, // Карта прозрачности
        Bump, // Карта рельефа поверхности
        Displacement, // Карта смещения поверхности
        Decal, // Карта наложения изображения
        Reflection // Карта отражения
    };

    class Scene // Класс сцены
    {
    private:
        static constexpr size_t MATERIAL_MAP_COUNT = 9;

        /// Пулы данных сцены

        std::vector<Vec3> __v; // Вершины
        std::vector<Vec3> __vn; // Нормали вершин
        std::vector<Vec3> __vt; // Текстурные координаты
        std::vector<Material> __mtl; // Материалы
        std::vector<Tri> __tris; // Треугольники
        std::vector<std::string> __objs; // Названия объектов
        std::vector<std::string> __grps; // Названия групп
        std::vector<std::string> __smthGrps; // Названия сглаживающих групп
        std::vector<std::string> __mtlLibs; // Подключённые библиотеки материалов
        std::vector<TextureResource> __txr; // Загруженные текстуры

        std::unordered_map<std::string, size_t> __txrCache; // Кэш текстур по нормализованным путям
        std::vector<std::filesystem::path> __mtlDirs; // Директории MTL-файлов для материалов
        std::vector<std::array<size_t, MATERIAL_MAP_COUNT>> __mtlTxrIds; // Индексы текстурных карт для каждого материала

    private:
        static size_t mapIndex(MaterialMap map) noexcept; // Возвращает индекс текстурной карты
        static std::string mapPath(const Material& material, MaterialMap map); // Возвращает путь к текстурной карте
        static void mapPath(Material& material, MaterialMap map, const std::string& filepath); // Назначает путь текстурной карте

        size_t loadTextureResolved(const std::string& filepath, const std::filesystem::path& baseDirectory); // Загружает текстуру с учётом базовой директории

        void refreshMaterialTextures(size_t material); // Обновляет текстуры материала
        void refreshAllMaterialTextures(); // Обновляет текстуры всех материалов

    public:
        Scene() = default;

        void clear() noexcept; // Очищает данные сцены

        /// Работа с OBJ-файлами
        void loadObjFile(const std::string& filepath); // Загружает сцену из .obj файла
        void saveFile(const std::string& filepath) const; // Сохраняет сцену в .obj файл

        /// Работа с материалами
        size_t addMaterial(const Material& material); // Добавляет материал в сцену
        size_t findMaterial(const std::string& name) const noexcept; // Находит материал по имени
        Material* material(size_t index) noexcept; // Возвращает указатель на материал по индексу
        const Material* material(size_t index) const noexcept; // Возвращает указатель на материал по индексу
        bool material(size_t index, const Material& material); // Заменяет материал по индексу
        size_t materialNumber() const noexcept; // Возвращает количество материалов

        /// Работа с текстурными картами
        bool texture(size_t material, MaterialMap map, const std::string& filepath); // Назначает текстурную карту материалу
        const std::string* texture(size_t material, MaterialMap map) const noexcept; // Возвращает путь к текстурной карте материала

        /// Загрузка и получение текстур
        size_t loadTexture(const std::string& filepath); // Загружает текстуру
        const Texture* texture(const std::string& filepath) const noexcept; // Возвращает загруженную текстуру по пути
        const Texture* materialTexture(size_t material, MaterialMap map) const noexcept; // Возвращает текстуру материала
        size_t textureNumber() const noexcept; // Возвращает количество загруженных текстур

        /// Работа с MTL-файлами
        void loadMaterialFile(const std::string& filepath); // Загружает материалы из .mtl файла
        void saveMaterialFile(const std::string& filepath) const; // Сохраняет материалы в .mtl файл

        /// Получение геометрии сцены
        const std::vector<Vec3>& vertices() const noexcept; // Возвращает список вершин
        const std::vector<Vec3>& normals() const noexcept; // Возвращает список нормалей
        const std::vector<Vec3>& texcoords() const noexcept; // Возвращает список текстурных координат
        const std::vector<Tri>& triangles() const noexcept; // Возвращает список треугольников
    };
}

#endif