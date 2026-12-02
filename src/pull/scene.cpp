
#include "pull/scene.h"
#include "consts/consts.h"

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>

#include <algorithm>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace IMD {

    static size_t findOrAdd(std::vector<std::string>& values, const std::string& name) // Возвращает индекс существующего или добавленного имени
    {
        const auto it(std::find(values.begin(), values.end(), name));

        if (it != values.end()) return static_cast<size_t>(std::distance(values.begin(), it));

        values.push_back(name);
        return values.size() - 1;
    }

    static std::string trim(const std::string& value) // Удаляет пробельные символы по краям строки
    {
        size_t first(value.find_first_not_of(" \t\r\n"));

        if (first == std::string::npos) return {};

        size_t last(value.find_last_not_of(" \t\r\n"));

        return value.substr(first, last - first + 1);
    }

    static std::string removeComment(const std::string& value) // Удаляет комментарий из строки
    {
        size_t pos(value.find('#'));

        if (pos == std::string::npos) return value;

        return value.substr(0, pos);
    }

    static std::string parseMapPath(const std::string& value) // Возвращает путь текстурной карты без комментария
    {
        return trim(removeComment(value));
    }

    static std::string normalizePath(const std::filesystem::path& filepath) // Нормализует путь к файлу
    {
        std::error_code err;

        std::filesystem::path res(std::filesystem::absolute(filepath, err));

        if (err) res = filepath;

        res = res.lexically_normal();

        return res.string();
    }

    static size_t parseIndex(const std::string& value, size_t number, bool required) // Преобразует индекс OBJ в индекс массива
    {
        if (value.empty()) {
            if (required) throw std::runtime_error("Missing required OBJ index");

            return INVALID_INDEX;
        }

        const bool negative(value.front() == '-');
        const char* begin(value.data() + (negative || value.front() == '+' ? 1 : 0));
        size_t idx(0);

        const auto [end, err] = std::from_chars(begin, value.data() + value.size(), idx);

        if (err != std::errc{} || end != value.data() + value.size())
            throw std::runtime_error("Invalid OBJ index: " + value);

        if (idx == 0) throw std::runtime_error("OBJ index cannot be zero");

        if (idx > number)
            throw std::runtime_error("OBJ index is out of range: " + value);

        return negative ? number - idx : idx - 1;
    }

    static void parseFaceVertex(const std::string& token, size_t vertexNumber, size_t texcoordNumber, size_t normalNumber, Tri& tri, size_t corner) // Разбирает индексы вершины, координаты и нормали
    {
        const size_t firstSlash(token.find('/'));

        if (firstSlash == std::string::npos) {
            tri.v[corner] = parseIndex(token, vertexNumber, true);

            return;
        }

        const size_t secondSlash(token.find('/', firstSlash + 1));

        const std::string v(token.substr(0, firstSlash));

        tri.v[corner] = parseIndex(v, vertexNumber, true);

        if (secondSlash == std::string::npos) {
            const std::string vt(token.substr(firstSlash + 1));

            tri.vt[corner] = parseIndex(vt, texcoordNumber, false);

            return;
        }

        const std::string vt(token.substr(firstSlash + 1, secondSlash - firstSlash - 1));

        const std::string vn(token.substr(secondSlash + 1));

        tri.vt[corner] = parseIndex(vt, texcoordNumber, false);

        tri.vn[corner] = parseIndex(vn, normalNumber, false);
    }

    static std::string makeFaceIndex(size_t idx, size_t vt, size_t vn) // Формирует запись индексов вершины для OBJ
    {
        const std::string v(std::to_string(idx + 1));

        if (vt == INVALID_INDEX && vn == INVALID_INDEX) {
            return v;
        }

        if (vt != INVALID_INDEX && vn == INVALID_INDEX) {
            return v + "/" + std::to_string(vt + 1);
        }

        if (vt == INVALID_INDEX && vn != INVALID_INDEX) {
            return v + "//" + std::to_string(vn + 1);
        }

        return v + "/" +
            std::to_string(vt + 1) + "/" +
            std::to_string(vn + 1);
    }

    size_t Scene::mapIndex(MaterialMap map) noexcept // Возвращает индекс текстурной карты
    {
        switch (map) {
            case MaterialMap::Ambient:       return 0;
            case MaterialMap::Diffuse:       return 1;
            case MaterialMap::Specular:      return 2;
            case MaterialMap::Shininess:     return 3;
            case MaterialMap::Opacity:       return 4;
            case MaterialMap::Bump:          return 5;
            case MaterialMap::Displacement:  return 6;
            case MaterialMap::Decal:         return 7;
            case MaterialMap::Reflection:    return 8;
            default:                         return INVALID_INDEX;
        }
    }

    std::string Scene::mapPath(const Material& material, MaterialMap map) // Возвращает путь к текстурной карте
    {
        switch (map) {
            case MaterialMap::Ambient:
                return material.ambientMap;

            case MaterialMap::Diffuse:
                return material.diffuseMap;

            case MaterialMap::Specular:
                return material.specularMap;

            case MaterialMap::Shininess:
                return material.shininessMap;

            case MaterialMap::Opacity:
                return material.opacityMap;

            case MaterialMap::Bump:
                return material.bumpMap;

            case MaterialMap::Displacement:
                return material.displacementMap;

            case MaterialMap::Decal:
                return material.decalMap;

            case MaterialMap::Reflection:
                return material.reflectionMap;

            default:
                return {};
        }
    }

    void Scene::mapPath(Material& material, MaterialMap map, const std::string& filepath) // Назначает путь текстурной карте
    {
        switch (map) {
            case MaterialMap::Ambient:
                material.ambientMap = filepath;
                break;

            case MaterialMap::Diffuse:
                material.diffuseMap = filepath;
                break;

            case MaterialMap::Specular:
                material.specularMap = filepath;
                break;

            case MaterialMap::Shininess:
                material.shininessMap = filepath;
                break;

            case MaterialMap::Opacity:
                material.opacityMap = filepath;
                break;

            case MaterialMap::Bump:
                material.bumpMap = filepath;
                break;

            case MaterialMap::Displacement:
                material.displacementMap = filepath;
                break;

            case MaterialMap::Decal:
                material.decalMap = filepath;
                break;

            case MaterialMap::Reflection:
                material.reflectionMap = filepath;
                break;

            default:
                break;
        }
    }

    size_t Scene::loadTextureResolved(const std::string& filepath, const std::filesystem::path& baseDirectory) // Загружает текстуру относительно базовой директории
    {
        if (filepath.empty())
            return INVALID_INDEX;

        std::filesystem::path path(filepath);

        if (path.is_relative())
            path = baseDirectory / path;

        const std::string key(normalizePath(path));

        const auto cached(this->__txrCache.find(key)); // Проверяет наличие текстуры в кэше

        if (cached != this->__txrCache.end())
            return cached->second;

        SDL_Surface* const source(IMG_Load(key.c_str())); // Загружает изображение

        if (source == nullptr)
            return INVALID_INDEX;

        SDL_Surface* const converted(SDL_ConvertSurface(source, SDL_PIXELFORMAT_RGB24)); // Преобразует изображение в RGB24

        SDL_DestroySurface(source);

        if (converted == nullptr)
            return INVALID_INDEX;

        const size_t width(static_cast<size_t>(converted->w));
        const size_t height(static_cast<size_t>(converted->h));

        if (width == 0 || height == 0 || width > std::numeric_limits<size_t>::max() / height) {
            SDL_DestroySurface(converted);
            return INVALID_INDEX;
        }

        std::vector<Vec3> pixels;
        pixels.reserve(width * height);

        const auto* surfacePixels =
            static_cast<const unsigned char*>(converted->pixels);

        for (size_t y = 0; y < height; ++y) {
            const unsigned char* row =
                surfacePixels + y * converted->pitch;

            for (size_t x = 0; x < width; ++x) {
                const size_t offset(x * 3);

                const float r(row[offset + 0] / 255.f);
                const float g(row[offset + 1] / 255.f);
                const float b(row[offset + 2] / 255.f);

                pixels.emplace_back(r, g, b);
            }
        }

        SDL_DestroySurface(converted);

        TextureResource resource;
        resource.filepath = key;

        if (!resource.texture.create(width, height, pixels)) {
            return INVALID_INDEX;
        }

        const size_t idx(this->__txr.size());

        this->__txr.push_back(std::move(resource));
        this->__txrCache.emplace(key, idx);

        return idx;
    }

    size_t Scene::loadTexture(const std::string& filepath) // Загружает текстуру
    {
        return this->loadTextureResolved(filepath, std::filesystem::current_path());
    }

    const Texture* Scene::texture(const std::string& filepath) const noexcept // Возвращает загруженную текстуру по пути
    {
        if (filepath.empty())
            return nullptr;

        const std::string key(normalizePath(std::filesystem::path(filepath)));

        const auto it(this->__txrCache.find(key));

        if (it == this->__txrCache.end())
            return nullptr;

        if (it->second >= this->__txr.size())
            return nullptr;

        return &this->__txr[it->second].texture;
    }

    void Scene::refreshMaterialTextures(size_t material) // Обновляет текстуры материала
    {
        if (material >= this->__mtl.size())
            return;

        if (material >= this->__mtlTxrIds.size())
            return;

        const std::filesystem::path baseDirectory(
            material < this->__mtlDirs.size()
                ? this->__mtlDirs[material]
                : std::filesystem::current_path());

        auto& indices = this->__mtlTxrIds[material];

        indices.fill(INVALID_INDEX);

        for (size_t i = 0; i < MATERIAL_MAP_COUNT; ++i) {
            const MaterialMap map(
                static_cast<MaterialMap>(i));

            const std::string filepath(
                this->mapPath(this->__mtl[material], map));

            if (filepath.empty())
                continue;

            indices[i] = this->loadTextureResolved(filepath, baseDirectory);
        }
    }

    void Scene::refreshAllMaterialTextures() // Обновляет текстуры всех материалов
    {
        for (size_t i = 0; i < this->__mtl.size(); ++i)
            this->refreshMaterialTextures(i);
    }

    const Texture* Scene::materialTexture(size_t material, MaterialMap map) const noexcept // Возвращает текстуру материала
    {
        if (material >= this->__mtlTxrIds.size())
            return nullptr;

        const size_t idx(this->mapIndex(map));

        if (idx == INVALID_INDEX)
            return nullptr;

        const size_t textureIdx(this->__mtlTxrIds[material][idx]);

        if (textureIdx == INVALID_INDEX)
            return nullptr;

        if (textureIdx >= this->__txr.size())
            return nullptr;

        return &this->__txr[textureIdx].texture;
    }

    size_t Scene::textureNumber() const noexcept // Возвращает количество загруженных текстур
    {
        return this->__txr.size();
    }

    void Scene::clear() noexcept // Очищает данные сцены
    {
        this->__v.clear();
        this->__vn.clear();
        this->__vt.clear();

        this->__mtl.clear();
        this->__tris.clear();

        this->__objs.clear();
        this->__grps.clear();
        this->__smthGrps.clear();

        this->__mtlLibs.clear();

        this->__txr.clear();
        this->__txrCache.clear();

        this->__mtlDirs.clear();
        this->__mtlTxrIds.clear();
    }

    size_t Scene::addMaterial(const Material& material) // Добавляет материал в сцену
    {
        const size_t idx(this->findMaterial(material.name));

        if (idx != INVALID_INDEX) {
            this->material(idx, material);
            return idx;
        }

        this->__mtl.push_back(material);

        this->__mtlDirs.emplace_back(std::filesystem::current_path());

        std::array<size_t, MATERIAL_MAP_COUNT> indices;
        indices.fill(INVALID_INDEX);

        this->__mtlTxrIds.push_back(indices);

        this->refreshMaterialTextures(this->__mtl.size() - 1);

        return this->__mtl.size() - 1;
    }

    size_t Scene::findMaterial(const std::string& name) const noexcept // Находит материал по имени
    {
        for (size_t i = 0; i < this->__mtl.size(); ++i) {
            if (this->__mtl[i].name == name)
                return i;
        }

        return INVALID_INDEX;
    }

    Material* Scene::material(size_t idx) noexcept // Возвращает указатель на материал по индексу
    {
        if (idx >= this->__mtl.size())
            return nullptr;

        return &this->__mtl[idx];
    }

    const Material* Scene::material(size_t idx) const noexcept // Возвращает указатель на материал по индексу
    {
        if (idx >= this->__mtl.size())
            return nullptr;

        return &this->__mtl[idx];
    }

    bool Scene::material(size_t idx, const Material& material) // Заменяет материал по индексу
    {
        if (idx >= this->__mtl.size())
            return false;

        this->__mtl[idx] = material;

        this->refreshMaterialTextures(idx);

        return true;
    }

    size_t Scene::materialNumber() const noexcept // Возвращает количество материалов
    {
        return this->__mtl.size();
    }

    bool Scene::texture(size_t material, MaterialMap map, const std::string& filepath) // Назначает текстурную карту материалу
    {
        if (material >= this->__mtl.size())
            return false;

        if (this->mapIndex(map) == INVALID_INDEX)
            return false;

        this->mapPath(this->__mtl[material], map, filepath);

        this->refreshMaterialTextures(material);

        return true;
    }

    const std::string* Scene::texture(size_t material, MaterialMap map) const noexcept // Возвращает путь к текстурной карте материала
    {
        if (material >= this->__mtl.size())
            return nullptr;

        switch (map) {
            case MaterialMap::Ambient:
                return &this->__mtl[material].ambientMap;

            case MaterialMap::Diffuse:
                return &this->__mtl[material].diffuseMap;

            case MaterialMap::Specular:
                return &this->__mtl[material].specularMap;

            case MaterialMap::Shininess:
                return &this->__mtl[material].shininessMap;

            case MaterialMap::Opacity:
                return &this->__mtl[material].opacityMap;

            case MaterialMap::Bump:
                return &this->__mtl[material].bumpMap;

            case MaterialMap::Displacement:
                return &this->__mtl[material].displacementMap;

            case MaterialMap::Decal:
                return &this->__mtl[material].decalMap;

            case MaterialMap::Reflection:
                return &this->__mtl[material].reflectionMap;

            default:
                return nullptr;
        }
    }

    void Scene::loadMaterialFile(const std::string& filepath) // Загружает материалы из MTL-файла
    {
        std::ifstream file(filepath);

        if (!file.is_open()) {
            throw std::runtime_error("Cannot open MTL file: " + filepath);
        }

        const std::filesystem::path mtlPath(filepath);

        const std::filesystem::path mtlDirectory(
            mtlPath.has_parent_path()
                ? mtlPath.parent_path()
                : std::filesystem::current_path());

        size_t currentMaterial(INVALID_INDEX);

        std::string line;

        while (std::getline(file, line)) {
            line = trim(removeComment(line));

            if (line.empty())
                continue;

            std::istringstream ss(line);

            std::string cmd;
            ss >> cmd;

            if (cmd == "newmtl") {
                std::string name;
                std::getline(ss, name);

                name = trim(name);

                if (name.empty())
                    continue;

                currentMaterial = this->findMaterial(name);

                if (currentMaterial == INVALID_INDEX) {
                    Material material;
                    material.name = name;

                    currentMaterial = this->addMaterial(material);
                }
                else {
                    this->__mtl[currentMaterial] = Material{};
                    this->__mtl[currentMaterial].name = name;
                }

                this->__mtlDirs[currentMaterial] =
                    mtlDirectory;

                this->__mtlTxrIds[currentMaterial].fill(INVALID_INDEX);

                continue;
            }

            if (currentMaterial == INVALID_INDEX)
                continue;

            Material& material = this->__mtl[currentMaterial];

            if (cmd == "Ka") {
                ss >> material.ambientColor.x
                   >> material.ambientColor.y
                   >> material.ambientColor.z;
            }
            else if (cmd == "Kd") {
                ss >> material.diffuseColor.x
                   >> material.diffuseColor.y
                   >> material.diffuseColor.z;
            }
            else if (cmd == "Ks") {
                ss >> material.specularColor.x
                   >> material.specularColor.y
                   >> material.specularColor.z;
            }
            else if (cmd == "Ke") {
                ss >> material.emissionColor.x
                   >> material.emissionColor.y
                   >> material.emissionColor.z;
            }
            else if (cmd == "Ns") {
                ss >> material.shininess;
            }
            else if (cmd == "Ni") {
                ss >> material.opticalDensity;
            }
            else if (cmd == "d") {
                ss >> material.opacity;
            }
            else if (cmd == "Tr") {
                float transparency(0.f);
                ss >> transparency;

                material.opacity = 1.f - transparency;
            }
            else if (cmd == "illum") {
                ss >> material.illuminationModel;
            }
            else if (cmd == "Kr") {
                ss >> material.reflectivity;
                material.reflectivity = std::clamp(material.reflectivity, 0.f, 1.f);
            }
            else if (cmd == "map_Ka" || cmd == "map_Kd" || cmd == "map_Ks" || cmd == "map_Ns" || cmd == "map_d" || cmd == "bump" || cmd == "map_Bump" || cmd == "map_bump" || cmd == "disp" || cmd == "decal" || cmd == "refl") {
                std::string value;
                std::getline(ss, value);

                value = parseMapPath(value);

                if (cmd == "map_Ka")
                    material.ambientMap = value;

                else if (cmd == "map_Kd")
                    material.diffuseMap = value;

                else if (cmd == "map_Ks")
                    material.specularMap = value;

                else if (cmd == "map_Ns")
                    material.shininessMap = value;

                else if (cmd == "map_d")
                    material.opacityMap = value;

                else if (cmd == "bump" || cmd == "map_Bump" || cmd == "map_bump")
                    material.bumpMap = value;

                else if (cmd == "disp")
                    material.displacementMap = value;

                else if (cmd == "decal")
                    material.decalMap = value;

                else if (cmd == "refl")
                    material.reflectionMap = value;
            }
        }

        if (file.bad()) {
            throw std::runtime_error("Error while reading MTL file: " + filepath);
        }

        this->refreshAllMaterialTextures(); // Загружает текстуры материалов
    }

    void Scene::saveMaterialFile(const std::string& filepath) const // Сохраняет материалы в MTL-файл
    {
        std::ofstream file(filepath);

        if (!file.is_open()) {
            throw std::runtime_error("Cannot save MTL file: " + filepath);
        }

        file << std::setprecision(std::numeric_limits<float>::max_digits10);

        for (const Material& m : this->__mtl) {
            file << "newmtl " << m.name << '\n';

            file << "Ka "
                 << m.ambientColor.x << ' '
                 << m.ambientColor.y << ' '
                 << m.ambientColor.z << '\n';

            file << "Kd "
                 << m.diffuseColor.x << ' '
                 << m.diffuseColor.y << ' '
                 << m.diffuseColor.z << '\n';

            file << "Ks "
                 << m.specularColor.x << ' '
                 << m.specularColor.y << ' '
                 << m.specularColor.z << '\n';

            file << "Ke "
                 << m.emissionColor.x << ' '
                 << m.emissionColor.y << ' '
                 << m.emissionColor.z << '\n';

            file << "Ns " << m.shininess << '\n';
            file << "Ni " << m.opticalDensity << '\n';
            file << "d " << m.opacity << '\n';
            file << "illum " << m.illuminationModel << '\n';
            file << "Kr " << m.reflectivity << '\n';

            if (!m.ambientMap.empty())
                file << "map_Ka " << m.ambientMap << '\n';

            if (!m.diffuseMap.empty())
                file << "map_Kd " << m.diffuseMap << '\n';

            if (!m.specularMap.empty())
                file << "map_Ks " << m.specularMap << '\n';

            if (!m.shininessMap.empty())
                file << "map_Ns " << m.shininessMap << '\n';

            if (!m.opacityMap.empty())
                file << "map_d " << m.opacityMap << '\n';

            if (!m.bumpMap.empty())
                file << "map_Bump " << m.bumpMap << '\n';

            if (!m.displacementMap.empty())
                file << "disp " << m.displacementMap << '\n';

            if (!m.decalMap.empty())
                file << "decal " << m.decalMap << '\n';

            if (!m.reflectionMap.empty())
                file << "refl " << m.reflectionMap << '\n';

            file << '\n';
        }

        if (!file) {
            throw std::runtime_error("Error while writing MTL file: " + filepath);
        }
    }

    void Scene::loadObjFile(const std::string& filepath) // Загружает сцену из OBJ-файла
    {
        this->clear();

        std::ifstream file(filepath);

        if (!file.is_open()) {
            throw std::runtime_error("Cannot open OBJ file: " + filepath);
        }

        const std::filesystem::path objPath(filepath);

        const std::filesystem::path objDirectory(
            objPath.has_parent_path()
                ? objPath.parent_path()
                : std::filesystem::current_path());

        size_t currentObject(INVALID_INDEX);
        std::vector<size_t> currentGroups;

        size_t currentSmoothGroup(INVALID_INDEX);
        size_t currentMaterial(INVALID_INDEX);

        std::string line;

        while (std::getline(file, line)) {
            line = trim(removeComment(line));

            if (line.empty())
                continue;

            std::istringstream ss(line);

            std::string cmd;
            ss >> cmd;

            if (cmd == "v") {
                Vec3 v;

                if (!(ss >> v.x >> v.y >> v.z)) {
                    throw std::runtime_error("Invalid OBJ vertex");
                }

                this->__v.push_back(v);
            }
            else if (cmd == "vn") {
                Vec3 vn;

                if (!(ss >> vn.x >> vn.y >> vn.z)) {
                    throw std::runtime_error("Invalid OBJ normal");
                }

                this->__vn.push_back(vn);
            }
            else if (cmd == "vt") {
                Vec3 vt{};

                if (!(ss >> vt.x)) {
                    throw std::runtime_error("Invalid OBJ texture coordinate");
                }

                ss >> vt.y;
                ss >> vt.z;

                this->__vt.push_back(vt);
            }
            else if (cmd == "o") {
                std::string name;
                std::getline(ss, name);

                currentObject = findOrAdd(this->__objs, trim(name));
            }
            else if (cmd == "g") {
                currentGroups.clear();

                std::string name;

                while (ss >> name) {
                    currentGroups.push_back(findOrAdd(this->__grps, name));
                }
            }
            else if (cmd == "s") {
                std::string name;
                ss >> name;

                if (name.empty() || name == "off" || name == "0") {
                    currentSmoothGroup = INVALID_INDEX;
                }
                else {
                    currentSmoothGroup = findOrAdd(this->__smthGrps, name);
                }
            }
            else if (cmd == "usemtl") {
                std::string name;
                std::getline(ss, name);

                name = trim(name);

                currentMaterial = this->findMaterial(name);

                if (currentMaterial == INVALID_INDEX) {
                    Material material;
                    material.name = name;

                    currentMaterial = this->addMaterial(material);
                }
            }
            else if (cmd == "mtllib") {
                std::string name;

                while (ss >> name)
                    this->__mtlLibs.push_back(name);
            }
            else if (cmd == "f") {
                std::vector<std::string> vertices;

                std::string token;

                while (ss >> token)
                    vertices.push_back(token);

                if (vertices.size() < 3) {
                    throw std::runtime_error("OBJ face must contain at least 3 vertices");
                }

                for (size_t i = 1; i + 1 < vertices.size(); ++i) { // Разбивает грань на треугольники веером
                    Tri tri;

                    parseFaceVertex(vertices[0], this->__v.size(), this->__vt.size(), this->__vn.size(), tri, 0);

                    parseFaceVertex(vertices[i], this->__v.size(), this->__vt.size(), this->__vn.size(), tri, 1);

                    parseFaceVertex(vertices[i + 1], this->__v.size(), this->__vt.size(), this->__vn.size(), tri, 2);

                    tri.m = currentMaterial;

                    tri.objIdx = currentObject;
                    tri.grps = currentGroups;
                    tri.smthGrp = currentSmoothGroup;

                    this->__tris.push_back(std::move(tri));
                }
            }
        }

        if (file.bad()) {
            throw std::runtime_error("Error while reading OBJ file: " + filepath);
        }

        for (const std::string& library : this->__mtlLibs) {
            const std::filesystem::path mtlPath(objDirectory / library);

            this->loadMaterialFile(mtlPath.string());
        }
    }

    void Scene::saveFile(const std::string& filepath) const // Сохраняет сцену в OBJ-файл
    {
        std::ofstream file(filepath);

        if (!file.is_open()) {
            throw std::runtime_error("Cannot save OBJ file: " + filepath);
        }

        file << std::setprecision(std::numeric_limits<float>::max_digits10);

        for (const std::string& library : this->__mtlLibs)
            file << "mtllib " << library << '\n';

        if (!this->__mtlLibs.empty())
            file << '\n';

        for (const Vec3& v : this->__v) {
            file << "v "
                 << v.x << ' '
                 << v.y << ' '
                 << v.z << '\n';
        }

        file << '\n';

        for (const Vec3& vt : this->__vt) {
            file << "vt "
                 << vt.x << ' '
                 << vt.y << ' '
                 << vt.z << '\n';
        }

        file << '\n';

        for (const Vec3& vn : this->__vn) {
            file << "vn "
                 << vn.x << ' '
                 << vn.y << ' '
                 << vn.z << '\n';
        }

        file << '\n';

        size_t previousObject(INVALID_INDEX);
        std::vector<size_t> previousGroups;

        size_t previousSmoothGroup(INVALID_INDEX);
        size_t previousMaterial(INVALID_INDEX);

        for (const Tri& tri : this->__tris) {

            if (tri.objIdx != previousObject) {
                if (tri.objIdx != INVALID_INDEX) {
                    if (tri.objIdx >= this->__objs.size()) {
                        throw std::runtime_error("Invalid object index in scene");
                    }

                    file << "o "
                         << this->__objs[tri.objIdx] << '\n';
                }

                previousObject = tri.objIdx;
            }

            if (tri.grps != previousGroups) {
                if (!tri.grps.empty()) {
                    file << "g";

                    for (size_t group : tri.grps) {
                        if (group >= this->__grps.size()) {
                            throw std::runtime_error("Invalid group index in scene");
                        }

                        file << ' ' << this->__grps[group];
                    }

                    file << '\n';
                }

                previousGroups = tri.grps;
            }

            if (tri.smthGrp != previousSmoothGroup) {
                if (tri.smthGrp == INVALID_INDEX) {
                    file << "s off\n";
                }
                else {
                    if (tri.smthGrp >= this->__smthGrps.size()) {
                        throw std::runtime_error("Invalid smoothing group index in scene");
                    }

                    file << "s "
                         << this->__smthGrps[tri.smthGrp] << '\n';
                }

                previousSmoothGroup = tri.smthGrp;
            }

            if (tri.m != previousMaterial) {
                if (tri.m != INVALID_INDEX) {
                    if (tri.m >= this->__mtl.size()) {
                        throw std::runtime_error("Invalid material index in scene");
                    }

                    file << "usemtl "
                         << this->__mtl[tri.m].name << '\n';
                }

                previousMaterial = tri.m;
            }

            for (size_t corner = 0; corner < 3; ++corner) {
                if (tri.v[corner] >= this->__v.size()) {
                    throw std::runtime_error("Invalid vertex index in triangle");
                }

                if (tri.vt[corner] != INVALID_INDEX && tri.vt[corner] >= this->__vt.size()) {
                    throw std::runtime_error("Invalid texture coordinate index in triangle");
                }

                if (tri.vn[corner] != INVALID_INDEX && tri.vn[corner] >= this->__vn.size()) {
                    throw std::runtime_error("Invalid normal index in triangle");
                }
            }

            file << "f ";

            for (size_t corner = 0; corner < 3; ++corner) {
                if (corner != 0)
                    file << ' ';

                file << makeFaceIndex(tri.v[corner], tri.vt[corner], tri.vn[corner]);
            }

            file << '\n';
        }

        if (!file) {
            throw std::runtime_error("Error while writing OBJ file: " + filepath);
        }
    }

    const std::vector<Vec3>& Scene::vertices() const noexcept // Возвращает список вершин
    {
        return this->__v;
    }

    const std::vector<Vec3>& Scene::normals() const noexcept // Возвращает список нормалей
    {
        return this->__vn;
    }

    const std::vector<Vec3>& Scene::texcoords() const noexcept // Возвращает список текстурных координат
    {
        return this->__vt;
    }

    const std::vector<Tri>& Scene::triangles() const noexcept // Возвращает список треугольников
    {
        return this->__tris;
    }

}
