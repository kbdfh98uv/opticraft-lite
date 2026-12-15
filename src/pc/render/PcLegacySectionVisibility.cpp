#include "pc/render/PcLegacySectionVisibility.h"

#if PLATFORM_PC_LEGACY

#include <array>

namespace
{
    constexpr int kVisibilityShortcutOpaqueCount = 256;

    int localIndex(int x, int y, int z)
    {
        return (y << 8) | (z << 4) | x;
    }

    std::uint8_t boundaryFaces(int x, int y, int z)
    {
        std::uint8_t faces = 0;
        if (y == 0) faces |= 1u << 0;
        if (y == 15) faces |= 1u << 1;
        if (z == 0) faces |= 1u << 2;
        if (z == 15) faces |= 1u << 3;
        if (x == 0) faces |= 1u << 4;
        if (x == 15) faces |= 1u << 5;
        return faces;
    }
}

PcLegacySectionVisibility::PcLegacySectionVisibility()
{
    setAllVisible();
}

void PcLegacySectionVisibility::build(
    const std::array<std::uint8_t, kCellCount> &opaqueCells, int opaqueCount)
{
    visibleByFace.fill(0);

    if (opaqueCount <= 0 || opaqueCount < kVisibilityShortcutOpaqueCount)
    {
        setAllVisible();
        return;
    }
    if (opaqueCount >= kCellCount)
        return;

    // A nonzero cell is either opaque or already visited. Copying once avoids
    // a second lookup and conditional branch for every neighbour.
    auto visited = opaqueCells;
    std::array<std::uint16_t, kCellCount> queue; // every entry is written before reading

    for (int y = 0; y < kSectionSize; ++y)
    {
        for (int z = 0; z < kSectionSize; ++z)
        {
            // Interior cells are reached by the flood fill, never used as seeds.
            const int xStep = (y == 0 || y == 15 || z == 0 || z == 15) ? 1 : 15;
            for (int x = 0; x < kSectionSize; x += xStep)
            {
                const std::uint8_t startFaces = boundaryFaces(x, y, z);
                if (startFaces == 0)
                    continue;

                const int startIndex = localIndex(x, y, z);
                if (visited[static_cast<std::size_t>(startIndex)])
                {
                    continue;
                }

                int queueRead = 0;
                int queueWrite = 0;
                std::uint8_t componentFaces = 0;
                queue[static_cast<std::size_t>(queueWrite++)] = static_cast<std::uint16_t>(startIndex);
                visited[static_cast<std::size_t>(startIndex)] = 1;

                while (queueRead < queueWrite)
                {
                    const int index = queue[static_cast<std::size_t>(queueRead++)];
                    const int cellX = index & 15;
                    const int cellZ = (index >> 4) & 15;
                    const int cellY = (index >> 8) & 15;
                    componentFaces |= boundaryFaces(cellX, cellY, cellZ);
                    // A single connected air component touching all six faces
                    // proves the entire visibility matrix. No other component
                    // can add any information, so terminate the flood fill.
                    if (componentFaces == kAllFaces)
                    {
                        setAllVisible();
                        return;
                    }

                    const auto enqueue = [&](int neighbour) {
                        const auto cell = static_cast<std::size_t>(neighbour);
                        if (visited[cell]) return;
                        visited[cell] = 1;
                        queue[static_cast<std::size_t>(queueWrite++)] = static_cast<std::uint16_t>(neighbour);
                    };
                    if (cellY > 0) enqueue(index - 256);
                    if (cellY < 15) enqueue(index + 256);
                    if (cellZ > 0) enqueue(index - 16);
                    if (cellZ < 15) enqueue(index + 16);
                    if (cellX > 0) enqueue(index - 1);
                    if (cellX < 15) enqueue(index + 1);
                }

                setComponentVisible(componentFaces);
            }
        }
    }
}

std::uint8_t PcLegacySectionVisibility::visibleFacesFrom(int face) const
{
    if (face < 0 || face >= kFaceCount)
        return kAllFaces;
    return visibleByFace[static_cast<std::size_t>(face)];
}

void PcLegacySectionVisibility::setAllVisible()
{
    visibleByFace.fill(kAllFaces);
}

void PcLegacySectionVisibility::setComponentVisible(std::uint8_t faces)
{
    for (int face = 0; face < kFaceCount; ++face)
    {
        if ((faces & (1u << face)) != 0)
            visibleByFace[static_cast<std::size_t>(face)] |= faces;
    }
}

#endif