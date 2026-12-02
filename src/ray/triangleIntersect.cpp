#include "ray/triangleIntersect.h"

#include "pull/scene.h"
#include "ray/hit.h"
#include "consts/consts.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <vector>

namespace IMD
{

    TriangleIntersector::TriangleIntersector(
        const Scene* scene,
        const Vec3* vertices,
        size_t verticesNumber,
        const Vec3* normals,
        size_t normalsNumber
    )
        : __scene(scene),
          __vertices(vertices),
          __verticesNumber(verticesNumber),
          __normals(normals),
          __normalsNumber(normalsNumber)
    {
        this->buildBVH();
    }


    void TriangleIntersector::scene(const Scene* value)
    {
        this->__scene = value;
        this->buildBVH();
    }

    void TriangleIntersector::vertices(const Vec3* value, size_t number)
    {
        this->__vertices = value;
        this->__verticesNumber = number;
        this->buildBVH();
    }

    void TriangleIntersector::normals(const Vec3* value, size_t number)
    {
        this->__normals = value;
        this->__normalsNumber = number;
    }

    const Scene* TriangleIntersector::scene() const noexcept
    {
        return this->__scene;
    }

    const Vec3* TriangleIntersector::vertices() const noexcept
    {
        return this->__vertices;
    }

    const Vec3* TriangleIntersector::normals() const noexcept
    {
        return this->__normals;
    }

    void TriangleIntersector::rebuild()
    {
        this->buildBVH();
    }


    bool TriangleIntersector::AABB::intersect(
        const Ray& ray,
        float minDistance,
        float maxDistance
    ) const noexcept
    {
        const float origin[3] = {
            ray.origin.x,
            ray.origin.y,
            ray.origin.z
        };

        const float direction[3] = {
            ray.direction.x,
            ray.direction.y,
            ray.direction.z
        };

        const float boxMin[3] = {
            this->min.x,
            this->min.y,
            this->min.z
        };

        const float boxMax[3] = {
            this->max.x,
            this->max.y,
            this->max.z
        };

        float tMin = minDistance;
        float tMax = maxDistance;

        for (size_t axis = 0; axis < 3; axis++)
        {
            // Параллельный луч не пересекает коробку, если находится снаружи.
            if (direction[axis] == 0.f)
            {
                if (origin[axis] < boxMin[axis] || origin[axis] > boxMax[axis])
                    return false;

                continue;
            }

            const float inverseDirection = 1.f / direction[axis];

            float t1 = (boxMin[axis] - origin[axis]) * inverseDirection;
            float t2 = (boxMax[axis] - origin[axis]) * inverseDirection;

            if (t1 > t2)
                std::swap(t1, t2);

            tMin = std::max(tMin, t1);
            tMax = std::min(tMax, t2);

            if (tMax < tMin)
                return false;
        }

        return true;
    }


    TriangleIntersector::AABB TriangleIntersector::triangleBounds(
        size_t triangleIndex
    ) const noexcept
    {
        const Tri& triangle = this->__scene->triangles()[triangleIndex];

        const Vec3& a = this->__vertices[triangle.v[0]];
        const Vec3& b = this->__vertices[triangle.v[1]];
        const Vec3& c = this->__vertices[triangle.v[2]];

        // Небольшой запас учитывает погрешность вычислений.
        constexpr float padding = 1e-5f;

        AABB bounds;

        bounds.min = {
            std::min({a.x, b.x, c.x}) - padding,
            std::min({a.y, b.y, c.y}) - padding,
            std::min({a.z, b.z, c.z}) - padding
        };

        bounds.max = {
            std::max({a.x, b.x, c.x}) + padding,
            std::max({a.y, b.y, c.y}) + padding,
            std::max({a.z, b.z, c.z}) + padding
        };

        return bounds;
    }

    Vec3 TriangleIntersector::triangleCentroid(size_t triangleIndex) const noexcept
    {
        const Tri& triangle = this->__scene->triangles()[triangleIndex];

        const Vec3& a = this->__vertices[triangle.v[0]];
        const Vec3& b = this->__vertices[triangle.v[1]];
        const Vec3& c = this->__vertices[triangle.v[2]];

        return (a + b + c) / 3.f;
    }


    void TriangleIntersector::buildBVH()
    {
        this->__nodes.clear();
        this->__triangleIndices.clear();

        if (!this->__scene || !this->__vertices || this->__verticesNumber == 0)
            return;

        const auto& triangles = this->__scene->triangles();

        if (triangles.empty())
            return;

        this->__triangleIndices.reserve(triangles.size());

        // Пропускаем треугольники с неверными индексами вершин.
        for (size_t i = 0; i < triangles.size(); i++)
        {
            const Tri& triangle = triangles[i];

            if (triangle.v[0] >= this->__verticesNumber ||
                triangle.v[1] >= this->__verticesNumber ||
                triangle.v[2] >= this->__verticesNumber)
                continue;

            this->__triangleIndices.push_back(i);
        }

        if (this->__triangleIndices.empty())
            return;

        this->__nodes.reserve(this->__triangleIndices.size() * 2);

        this->buildNode(0, this->__triangleIndices.size());
    }

    size_t TriangleIntersector::buildNode(size_t start, size_t end)
    {
        const size_t nodeIndex = this->__nodes.size();

        this->__nodes.emplace_back();

        const float maximum = std::numeric_limits<float>::max();
        const float minimum = std::numeric_limits<float>::lowest();

        AABB bounds;
        bounds.min = {maximum, maximum, maximum};
        bounds.max = {minimum, minimum, minimum};

        AABB centroidBounds = bounds;

        // Собираем границы узла и центроидов треугольников.
        for (size_t i = start; i < end; i++)
        {
            const size_t triangleIndex = this->__triangleIndices[i];

            const AABB triangleBox = this->triangleBounds(triangleIndex);
            const Vec3 centroid = this->triangleCentroid(triangleIndex);

            bounds.min.x = std::min(bounds.min.x, triangleBox.min.x);
            bounds.min.y = std::min(bounds.min.y, triangleBox.min.y);
            bounds.min.z = std::min(bounds.min.z, triangleBox.min.z);

            bounds.max.x = std::max(bounds.max.x, triangleBox.max.x);
            bounds.max.y = std::max(bounds.max.y, triangleBox.max.y);
            bounds.max.z = std::max(bounds.max.z, triangleBox.max.z);

            centroidBounds.min.x = std::min(centroidBounds.min.x, centroid.x);
            centroidBounds.min.y = std::min(centroidBounds.min.y, centroid.y);
            centroidBounds.min.z = std::min(centroidBounds.min.z, centroid.z);

            centroidBounds.max.x = std::max(centroidBounds.max.x, centroid.x);
            centroidBounds.max.y = std::max(centroidBounds.max.y, centroid.y);
            centroidBounds.max.z = std::max(centroidBounds.max.z, centroid.z);
        }

        this->__nodes[nodeIndex].bounds = bounds;

        const size_t count = end - start;

        // Небольшие группы треугольников становятся листьями.
        if (count <= __maxTrianglesPerLeaf)
        {
            this->__nodes[nodeIndex].start = start;
            this->__nodes[nodeIndex].count = count;

            return nodeIndex;
        }

        // Выбираем ось с наибольшим разбросом центроидов.
        const Vec3 extent = centroidBounds.max - centroidBounds.min;

        size_t axis = 0;

        if (extent.y > extent.x && extent.y >= extent.z)
            axis = 1;
        else if (extent.z > extent.x && extent.z > extent.y)
            axis = 2;

        const size_t middle = start + count / 2;

        // Делим треугольники пополам по центроидам.
        std::nth_element(
            this->__triangleIndices.begin() + start,
            this->__triangleIndices.begin() + middle,
            this->__triangleIndices.begin() + end,
            [this, axis](size_t a, size_t b)
            {
                const Vec3 ca = this->triangleCentroid(a);
                const Vec3 cb = this->triangleCentroid(b);

                if (axis == 0) return ca.x < cb.x;
                if (axis == 1) return ca.y < cb.y;

                return ca.z < cb.z;
            }
        );

        const size_t left = this->buildNode(start, middle);
        const size_t right = this->buildNode(middle, end);

        this->__nodes[nodeIndex].left = left;
        this->__nodes[nodeIndex].right = right;

        return nodeIndex;
    }


    bool TriangleIntersector::intersectTriangle(
        const Ray& ray,
        size_t triangleIndex,
        float minDistance,
        float maxDistance,
        float& distance,
        float& u,
        float& v
    ) const noexcept
    {
        const Tri& triangle = this->__scene->triangles()[triangleIndex];

        const Vec3& a = this->__vertices[triangle.v[0]];
        const Vec3& b = this->__vertices[triangle.v[1]];
        const Vec3& c = this->__vertices[triangle.v[2]];

        const Vec3 edge1 = b - a;
        const Vec3 edge2 = c - a;

        const Vec3 p = ray.direction.cross(edge2);

        const float determinant = edge1.dot(p);

        // Учитываем размер треугольника при проверке параллельности луча.
        const float determinantScale = std::sqrt(
            edge1.dot(edge1) * edge2.dot(edge2)
        );

        if (determinantScale == 0.f ||
            std::abs(determinant) <= determinantScale * 1e-7f)
            return false;

        const float inverseDeterminant = 1.f / determinant;

        const Vec3 t = ray.origin - a;

        u = t.dot(p) * inverseDeterminant;

        constexpr float barycentricEpsilon = 1e-6f;

        if (u < -barycentricEpsilon || u > 1.f + barycentricEpsilon)
            return false;

        const Vec3 q = t.cross(edge1);

        v = ray.direction.dot(q) * inverseDeterminant;

        if (v < -barycentricEpsilon ||
            u + v > 1.f + barycentricEpsilon)
            return false;

        distance = edge2.dot(q) * inverseDeterminant;

        // Отсекаем пересечения слишком близко к началу луча.
        return distance > minDistance && distance <= maxDistance;
    }


    bool TriangleIntersector::intersect(
        const Ray& ray,
        float minDistance,
        float maxDistance,
        Hit& hit
    ) const
    {
        if (this->__nodes.empty())
            return false;

        // Узлы, которые ещё нужно проверить.
        std::vector<size_t> stack;
        stack.reserve(64);
        stack.push_back(0);

        float closestDistance = maxDistance;

        size_t closestTriangle = std::numeric_limits<size_t>::max();

        float closestU = 0.f;
        float closestV = 0.f;

        while (!stack.empty())
        {
            const size_t nodeIndex = stack.back();
            stack.pop_back();

            const BVHNode& node = this->__nodes[nodeIndex];

            // Пропускаем узел, если луч не задевает его границы.
            if (!node.bounds.intersect(ray, minDistance, closestDistance))
                continue;

            if (node.isLeaf())
            {
                // Проверяем треугольники в листе.
                for (size_t i = node.start; i < node.start + node.count; i++)
                {
                    const size_t triangleIndex = this->__triangleIndices[i];

                    float distance;
                    float u;
                    float v;

                    if (!this->intersectTriangle( ray,triangleIndex,minDistance,closestDistance,distance,u,v ))
                        continue;

                    closestDistance = distance;
                    closestTriangle = triangleIndex;
                    closestU = u;
                    closestV = v;
                }
            }
            else
            {
                // Добавляем дочерние узлы для проверки.
                stack.push_back(node.left);
                stack.push_back(node.right);
            }
        }

        if (closestTriangle == std::numeric_limits<size_t>::max())
            return false;


        const Tri& triangle = this->__scene->triangles()[closestTriangle];

        const Vec3& a = this->__vertices[triangle.v[0]];
        const Vec3& b = this->__vertices[triangle.v[1]];
        const Vec3& c = this->__vertices[triangle.v[2]];

        const float w = 1.f - closestU - closestV;

        const Vec3 crossNormal = (b - a).cross(c - a);
        const float crossNormalLength = crossNormal.length();

        // Вырожденный треугольник не имеет корректной нормали.
        if (crossNormalLength <= EPSILON)
            return false;

        const Vec3 geometricNormal = crossNormal / crossNormalLength;

        Vec3 normal = geometricNormal;

        // Проверяем, что все три индекса нормалей допустимы.
        const bool hasNormals =
            this->__normals != nullptr &&
            triangle.vn[0] != INVALID_INDEX &&
            triangle.vn[1] != INVALID_INDEX &&
            triangle.vn[2] != INVALID_INDEX &&
            triangle.vn[0] < this->__normalsNumber &&
            triangle.vn[1] < this->__normalsNumber &&
            triangle.vn[2] < this->__normalsNumber;

        if (hasNormals)
        {
            normal =
                this->__normals[triangle.vn[0]] * w +
                this->__normals[triangle.vn[1]] * closestU +
                this->__normals[triangle.vn[2]] * closestV;

            // Если нормаль почти нулевая, используем геометрическую.
            if (normal.length() > EPSILON)
                normal = normal.normalize();
            else
                normal = geometricNormal;
        }

        // Записываем точку и расстояние до пересечения.
        hit.position = ray.at(closestDistance);
        hit.distance = closestDistance;

        hit.triangleIndex = closestTriangle;
        hit.materialIndex = triangle.m;

        // Ориентируем нормаль против направления луча.
        hit.faceNormal(ray.direction, geometricNormal);

        // Согласуем нормаль вершин с геометрической нормалью.
        if (normal.dot(hit.geometricNormal) < 0.f)
            normal = normal * -1.f;

        hit.normal = normal;

        return true;
    }
}