#pragma once

#include <algorithm>
#include <cmath>
#include <limits>

namespace industrial_frontier
{
    struct MachineTargetRay
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        float dx = 0.0f;
        float dy = 0.0f;
        float dz = 1.0f;
    };

    struct MachineTargetBounds
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        float halfX = 1.0f;
        float minY = 0.0f;
        float maxY = 2.0f;
        float halfZ = 1.0f;
        float yawRadians = 0.0f;
    };

    struct MachineMenuTargeting
    {
        static float IntersectionDistance(const MachineTargetRay& ray,
            const MachineTargetBounds& box, float reach)
        {
            if (reach <= 0.0f || box.halfX <= 0.0f || box.halfZ <= 0.0f ||
                box.minY > box.maxY)
                return -1.0f;
            const float c = std::cos(box.yawRadians);
            const float s = std::sin(box.yawRadians);
            const float ox = ray.x - box.x;
            const float oy = ray.y - box.y;
            const float oz = ray.z - box.z;
            const float localOrigin[3] = {c * ox + s * oz, oy,
                -s * ox + c * oz};
            const float localDir[3] = {c * ray.dx + s * ray.dz, ray.dy,
                -s * ray.dx + c * ray.dz};
            const float minValue[3] = {-box.halfX, box.minY, -box.halfZ};
            const float maxValue[3] = {box.halfX, box.maxY, box.halfZ};
            float near = 0.0f;
            float far = reach;
            for (int i = 0; i < 3; ++i)
            {
                if (std::abs(localDir[i]) <= 0.00001f)
                {
                    if (localOrigin[i] < minValue[i] ||
                        localOrigin[i] > maxValue[i])
                        return -1.0f;
                    continue;
                }
                float enter = (minValue[i] - localOrigin[i]) / localDir[i];
                float leave = (maxValue[i] - localOrigin[i]) / localDir[i];
                if (enter > leave)
                    std::swap(enter, leave);
                near = std::max(near, enter);
                far = std::min(far, leave);
                if (near > far)
                    return -1.0f;
            }
            return near <= reach ? near : -1.0f;
        }

        static float AssistedDistance(const MachineTargetRay& ray,
            const MachineTargetBounds& box, float reach)
        {
            const float forwardLength = std::sqrt(ray.dx * ray.dx +
                ray.dy * ray.dy + ray.dz * ray.dz);
            if (forwardLength < 0.00001f || reach <= 0.0f)
                return -1.0f;
            const float fx = ray.dx / forwardLength;
            const float fy = ray.dy / forwardLength;
            const float fz = ray.dz / forwardLength;
            const float cx = box.x - ray.x;
            const float cy = box.y + 0.5f * (box.minY + box.maxY) - ray.y;
            const float cz = box.z - ray.z;
            const float along = cx * fx + cy * fy + cz * fz;
            if (along <= 0.20f || along > reach)
                return -1.0f;
            const float offsetSquared = std::max(0.0f,
                cx * cx + cy * cy + cz * cz - along * along);
            const float horizontalRadius = std::max(box.halfX, box.halfZ);
            const float tolerance = std::min(2.05f,
                0.4f + 0.62f * horizontalRadius + 0.07f * along);
            if (offsetSquared > tolerance * tolerance)
                return -1.0f;
            return along;
        }
    };
}
