
#ifndef __IMD_TRIANGLE_INTERSECT_H__
#define __IMD_TRIANGLE_INTERSECT_H__

#include "ray/irayIntersect.h"

#include <cstddef>
#include <vector>

namespace IMD
{
    class Scene;

    class TriangleIntersector final : public IRayIntersect
    {
    private:
        struct AABB // Ограничивающий параллелепипед
        {
            Vec3 min;
            Vec3 max;

            bool intersect(const Ray& ray, float minDistance, float maxDistance) const noexcept;
        };

        struct BVHNode // Узел BVH
        {
            AABB bounds;

            size_t left = 0;
            size_t right = 0;

            size_t start = 0;
            size_t count = 0;

            bool isLeaf() const noexcept
            {
                return this->count > 0;
            }
        };

    private:
        const Scene* __scene = nullptr;

        const Vec3* __vertices = nullptr;
        size_t __verticesNumber = 0;

        const Vec3* __normals = nullptr;
        size_t __normalsNumber = 0;

        std::vector<BVHNode> __nodes;
        std::vector<size_t> __triangleIndices;

        static constexpr size_t __maxTrianglesPerLeaf = 4;

    private:
        void buildBVH(); // Построить BVH
        size_t buildNode(size_t start, size_t end);

        AABB triangleBounds(size_t triangleIndex) const noexcept;
        Vec3 triangleCentroid(size_t triangleIndex) const noexcept;

        bool intersectTriangle(
            const Ray& ray,
            size_t triangleIndex,
            float minDistance,
            float maxDistance,
            float& distance,
            float& u,
            float& v
        ) const noexcept;

    public:
        TriangleIntersector(
            const Scene* scene = nullptr,
            const Vec3* vertices = nullptr,
            size_t verticesNumber = 0,
            const Vec3* normals = nullptr,
            size_t normalsNumber = 0
        );

        void scene(const Scene* value);
        void vertices(const Vec3* value, size_t number);
        void normals(const Vec3* value, size_t number);

        const Scene* scene() const noexcept;
        const Vec3* vertices() const noexcept;
        const Vec3* normals() const noexcept;

        void rebuild();

        bool intersect(
            const Ray& ray,
            float minDistance,
            float maxDistance,
            Hit& hit
        ) const override;
    };
}

#endif
