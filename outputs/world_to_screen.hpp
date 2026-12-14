#pragma once

#include <windows.h>
#include <cmath>
#include <cstdint>
#include <optional>

#include "offsets.hpp"

namespace cs2 {

struct WorldPoint {
    float x, y, z;
};

struct ScreenPoint {
    float x, y;
};

struct ViewMatrix {
    float rows[4][4];
};

inline std::optional<ViewMatrix> ReadViewMatrix(HANDLE process, std::uintptr_t clientBase)
{
    if (clientBase == 0) {
        return std::nullopt;
    }

    const auto address = clientBase + cs2_dumper::offsets::client_dll::dwViewMatrix;
    ViewMatrix matrix{};
    SIZE_T bytesRead = 0;
    if (!ReadProcessMemory(process, reinterpret_cast<LPCVOID>(address),
                           &matrix, sizeof(matrix), &bytesRead) ||
        bytesRead != sizeof(matrix)) {
        return std::nullopt;
    }

    return matrix;
}

inline std::optional<ScreenPoint> ProjectToViewport(const WorldPoint& world,
                                                     const ViewMatrix& matrix,
                                                     int width, int height)
{
    if (width <= 0 || height <= 0) {
        return std::nullopt;
    }

    const auto projectRow = [&world](const float (&row)[4]) {
        return row[0] * world.x + row[1] * world.y + row[2] * world.z + row[3];
    };

    const float w = projectRow(matrix.rows[3]);
    if (!std::isfinite(w) || w <= 0.001f) {
        return std::nullopt;
    }

    const float x = projectRow(matrix.rows[0]) / w;
    const float y = projectRow(matrix.rows[1]) / w;
    if (!std::isfinite(x) || !std::isfinite(y)) {
        return std::nullopt;
    }

    const ScreenPoint projected{(1.0f + x) * 0.5f * width, (1.0f - y) * 0.5f * height};
    if (!std::isfinite(projected.x) || !std::isfinite(projected.y)) return std::nullopt;
    return projected;
}

inline std::optional<ScreenPoint> WorldToScreen(const WorldPoint& world,
                                                const ViewMatrix& matrix,
                                                int width, int height)
{
    const auto point = ProjectToViewport(world, matrix, width, height);
    if (!point || point->x < 0 || point->x > width || point->y < 0 || point->y > height) {
        return std::nullopt;
    }
    return point;
}

} // namespace cs2

