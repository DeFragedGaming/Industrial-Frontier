#pragma once

#include "industrial_frontier/renderer/Renderer.hpp"
#include "industrial_frontier/ui/UIRenderer.hpp"
#include "industrial_frontier/ui/WorldTerrainMap.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#ifdef DrawText
#pragma push_macro("DrawText")
#undef DrawText
#define INDUSTRIAL_FRONTIER_WORLDMAP_RESTORE_DRAWTEXT_MACRO
#endif

namespace industrial_frontier
{
    struct WorldMapLayout
    {
        float panelX = 0.0f;
        float panelY = 0.0f;
        float panelWidth = 0.0f;
        float panelHeight = 0.0f;
        float mapX = 0.0f;
        float mapY = 0.0f;
        float mapSide = 0.0f;
        bool sidebar = false;
    };

    class WorldMapOverlay
    {
    public:
        static WorldMapLayout Layout(int width, int height)
        {
            WorldMapLayout layout;
            layout.panelWidth = std::min(static_cast<float>(width) - 24.0f, 1080.0f);
            layout.panelHeight = std::min(static_cast<float>(height) - 24.0f, 840.0f);
            layout.panelX = (static_cast<float>(width) - layout.panelWidth) * 0.5f;
            layout.panelY = (static_cast<float>(height) - layout.panelHeight) * 0.5f;
            layout.sidebar = layout.panelWidth >= 750.0f;
            const float reserved = layout.sidebar ? 272.0f : 0.0f;
            const float usableWidth = layout.panelWidth - 48.0f - reserved;
            const float usableHeight = layout.panelHeight - 136.0f;
            layout.mapSide = std::max(1.0f, std::min(usableWidth, usableHeight));
            layout.mapX = layout.panelX + 24.0f + (usableWidth - layout.mapSide) * 0.5f;
            layout.mapY = layout.panelY + 64.0f + (usableHeight - layout.mapSide) * 0.5f;
            return layout;
        }

        static std::pair<float, float> MapPoint(const WorldMapLayout& layout,
            float worldOffsetX, float worldOffsetZ)
        {
            constexpr float radius = WorldTerrainMapImage::WorldRadius;
            return {
                layout.mapX + (0.5f + worldOffsetX / (2.0f * radius)) * layout.mapSide,
                layout.mapY + (0.5f + worldOffsetZ / (2.0f * radius)) * layout.mapSide
            };
        }

        static void Render(UIRenderer& ui, const WorldMapState& map,
            int width, int height)
        {
            if (!map.ready || width < 360 || height < 280)
                return;

            const UIColor canvas{0.013f, 0.027f, 0.032f, 0.94f};
            const UIColor panel{0.035f, 0.063f, 0.070f, 0.99f};
            const UIColor foreground{0.94f, 0.95f, 0.91f, 1.0f};
            const UIColor muted{0.63f, 0.72f, 0.70f, 1.0f};
            const UIColor accent{0.95f, 0.56f, 0.22f, 1.0f};
            const WorldMapLayout layout = Layout(width, height);
            const float x = layout.panelX;
            const float y = layout.panelY;
            const float w = layout.panelWidth;
            const float h = layout.panelHeight;
            const float side = layout.mapSide;
            ui.DrawRectangle(0.0f, 0.0f, static_cast<float>(width),
                static_cast<float>(height), canvas);
            ui.DrawRectangle(x - 2.0f, y - 2.0f, w + 4.0f, h + 4.0f,
                UIColor{0.33f, 0.40f, 0.37f, 1.0f});
            ui.DrawRectangle(x, y, w, h, panel);
            ui.DrawRectangle(x, y, w, 4.0f, accent);
            ui.DrawText("WORLD MAP", x + 22.0f, y + 19.0f, 1.30f, foreground);
            const std::string closeLabel = "M / ESC  CLOSE";
            ui.DrawText(closeLabel, x + w - ui.MeasureText(closeLabel, 0.91f) - 20.0f,
                y + 20.0f, 0.91f, muted);
            ui.DrawRectangle(x + 16.0f, y + 53.0f, w - 32.0f, 1.0f,
                UIColor{0.38f, 0.47f, 0.44f, 0.6f});

            ui.DrawRectangle(layout.mapX - 3.0f, layout.mapY - 3.0f,
                side + 6.0f, side + 6.0f, UIColor{0.52f, 0.55f, 0.49f, 1.0f});
            ui.DrawRectangle(layout.mapX - 1.0f, layout.mapY - 1.0f,
                side + 2.0f, side + 2.0f, UIColor{0.05f, 0.08f, 0.08f, 1.0f});
            ui.DrawTerrainMap(layout.mapX, layout.mapY, side, map.pixels,
                WorldTerrainMapImage::Width, WorldTerrainMapImage::Width,
                map.revision);

            for (int grid = 1; grid < 4; ++grid)
            {
                const float d = side * static_cast<float>(grid) / 4.0f;
                ui.DrawRectangle(layout.mapX + d, layout.mapY, 1.0f, side,
                    UIColor{0.96f, 0.98f, 0.91f, 0.13f});
                ui.DrawRectangle(layout.mapX, layout.mapY + d, side, 1.0f,
                    UIColor{0.96f, 0.98f, 0.91f, 0.13f});
            }
            ui.DrawRectangle(layout.mapX + side * 0.5f - 1.0f,
                layout.mapY + 4.0f, 2.0f, 14.0f, accent);
            const float compassScale = 0.95f;
            ui.DrawRectangle(layout.mapX + side * 0.5f - 11.0f,
                layout.mapY + 19.0f, 22.0f, 19.0f,
                UIColor{0.03f, 0.05f, 0.05f, 0.85f});
            ui.DrawText("N", layout.mapX + side * 0.5f -
                ui.MeasureText("N", compassScale) * 0.5f,
                layout.mapY + 20.0f, compassScale, foreground);

            std::vector<HUDMapOre> ores = map.ores;
            std::stable_sort(ores.begin(), ores.end(), [](const HUDMapOre& a, const HUDMapOre& b)
            {
                return a.offsetX * a.offsetX + a.offsetZ * a.offsetZ <
                    b.offsetX * b.offsetX + b.offsetZ * b.offsetZ;
            });
            std::vector<std::pair<float, float>> used;
            used.reserve(96);
            const float centerOffsetX = map.playerX - map.centerX;
            const float centerOffsetZ = map.playerZ - map.centerZ;
            for (const HUDMapOre& ore : ores)
            {
                if (used.size() >= 90)
                    break;
                const auto [px, py] = MapPoint(layout, ore.offsetX, ore.offsetZ);
                if (px < layout.mapX + 18.0f || py < layout.mapY + 18.0f ||
                    px > layout.mapX + side - 18.0f ||
                    py > layout.mapY + side - 18.0f)
                    continue;
                const auto [playerScreenX, playerScreenY] =
                    MapPoint(layout, centerOffsetX, centerOffsetZ);
                if (std::abs(px - playerScreenX) < 17.0f &&
                    std::abs(py - playerScreenY) < 17.0f)
                    continue;
                bool overlaps = false;
                for (const auto& point : used)
                {
                    if (std::abs(px - point.first) < 21.0f &&
                        std::abs(py - point.second) < 16.0f)
                    {
                        overlaps = true;
                        break;
                    }
                }
                if (overlaps)
                    continue;
                const float textScale = 0.87f;
                const float labelWidth = ui.MeasureText(ore.symbol, textScale);
                const UIColor mineralColor = MarkerColor(ore.symbol);
                ui.DrawRectangle(px - labelWidth * 0.5f - 5.0f,
                    py - 9.0f, labelWidth + 10.0f, 19.0f,
                    UIColor{0.015f, 0.035f, 0.036f, 0.94f});
                ui.DrawRectangle(px - labelWidth * 0.5f - 5.0f,
                    py - 9.0f, 2.0f, 19.0f, mineralColor);
                ui.DrawText(ore.symbol, px - labelWidth * 0.5f,
                    py - 7.0f, textScale, foreground);
                used.emplace_back(px, py);
            }

            const auto [playerX, playerY] = MapPoint(layout, centerOffsetX, centerOffsetZ);
            DrawPlayerMarker(ui, playerX, playerY, map.playerYawDegrees, accent);

            if (layout.sidebar)
            {
                const float rightX = layout.mapX + side + 26.0f;
                const float railWidth = x + w - rightX - 22.0f;
                ui.DrawText("CURRENT BIOME", rightX, layout.mapY + 8.0f,
                    0.87f, muted);
                ui.DrawText(map.biomeName.empty() ? "UNKNOWN" : map.biomeName,
                    rightX, layout.mapY + 31.0f, 1.08f, foreground);
                ui.DrawRectangle(rightX, layout.mapY + 68.0f,
                    std::max(1.0f, railWidth), 1.0f,
                    UIColor{0.36f, 0.46f, 0.43f, 0.57f});
                ui.DrawText("PLAYER POSITION", rightX, layout.mapY + 84.0f,
                    0.87f, muted);
                const std::string position = FormatPosition(map.playerX, map.playerZ);
                ui.DrawText(position, rightX, layout.mapY + 108.0f,
                    0.89f, foreground);
                ui.DrawText("ORE MARKERS", rightX, layout.mapY + 164.0f,
                    0.87f, muted);
                const std::array<std::pair<const char*, const char*>, 6> symbols{{
                    {"Cu", "Copper"}, {"Sn", "Tin"}, {"Fe", "Iron"},
                    {"Au", "Gold"}, {"Ag", "Silver"}, {"Pb", "Lead"}
                }};
                for (std::size_t i = 0; i < symbols.size(); ++i)
                {
                    const float rowY = layout.mapY + 189.0f + 27.0f * static_cast<float>(i);
                    if (rowY > layout.mapY + side - 26.0f)
                        break;
                    ui.DrawText(symbols[i].first, rightX, rowY, 0.95f,
                        MarkerColor(symbols[i].first));
                    ui.DrawText(symbols[i].second, rightX + 38.0f,
                        rowY, 0.89f, foreground);
                }
            }
            const float footerY = y + h - 57.0f;
            ui.DrawRectangle(x + 16.0f, footerY, w - 32.0f, 1.0f,
                UIColor{0.38f, 0.47f, 0.44f, 0.6f});
            ui.DrawText("768 m ACROSS   |   NORTH-UP   |   SURFACE DEPOSITS",
                x + 24.0f, footerY + 15.0f, 0.86f, muted);
        }

    private:
        static std::string FormatPosition(float x, float z)
        {
            std::ostringstream out;
            out << std::fixed << std::setprecision(0) << "X " << x << "    Z " << z;
            return out.str();
        }

        static UIColor MarkerColor(std::string_view symbol)
        {
            if (symbol == "Cu") return {0.85f, 0.54f, 0.31f, 1.0f};
            if (symbol == "Sn") return {0.76f, 0.81f, 0.85f, 1.0f};
            if (symbol == "Fe") return {0.75f, 0.47f, 0.34f, 1.0f};
            if (symbol == "Au") return {0.97f, 0.79f, 0.27f, 1.0f};
            if (symbol == "Ag") return {0.89f, 0.92f, 0.96f, 1.0f};
            if (symbol == "Pb") return {0.52f, 0.57f, 0.68f, 1.0f};
            return {0.85f, 0.90f, 0.82f, 1.0f};
        }

        static void Triangle(UIRenderer& ui,
            const std::array<std::pair<float, float>, 3>& points,
            UIColor color)
        {
            const float lowest = std::min({points[0].second, points[1].second, points[2].second});
            const float highest = std::max({points[0].second, points[1].second, points[2].second});
            for (int y = static_cast<int>(std::floor(lowest));
                 y <= static_cast<int>(std::ceil(highest)); ++y)
            {
                std::array<float, 3> intersections{};
                int count = 0;
                const float sampleY = static_cast<float>(y) + 0.5f;
                for (int edge = 0; edge < 3; ++edge)
                {
                    const auto& a = points[edge];
                    const auto& b = points[(edge + 1) % 3];
                    if ((a.second <= sampleY && sampleY < b.second) ||
                        (b.second <= sampleY && sampleY < a.second))
                        intersections[count++] = a.first +
                            (sampleY - a.second) * (b.first - a.first) / (b.second - a.second);
                }
                if (count >= 2)
                {
                    const float left = std::min(intersections[0], intersections[1]);
                    const float right = std::max(intersections[0], intersections[1]);
                    ui.DrawRectangle(left, static_cast<float>(y),
                        std::max(0.1f, right - left), 1.0f, color);
                }
            }
        }

        static void DrawPlayerMarker(UIRenderer& ui, float x, float y,
            float degrees, UIColor accent)
        {
            constexpr float radians = 3.14159265358979323846f / 180.0f;
            const float angle = degrees * radians;
            const float fx = std::cos(angle);
            const float fy = std::sin(angle);
            const auto point = [&](float side, float forward, float shift)
            {
                return std::pair<float, float>{
                    x + side * (-fy) + forward * fx + shift,
                    y + side * fx + forward * fy + shift};
            };
            Triangle(ui, {{point(0.0f, 19.0f, 1.0f),
                point(-11.0f, -12.0f, 1.0f), point(11.0f, -12.0f, 1.0f)}},
                UIColor{0.008f, 0.017f, 0.022f, 0.97f});
            Triangle(ui, {{point(0.0f, 16.0f, 0.0f),
                point(-8.0f, -9.0f, 0.0f), point(8.0f, -9.0f, 0.0f)}}, accent);
            ui.DrawRectangle(x - 2.0f, y - 2.0f, 4.0f, 4.0f,
                UIColor{1.0f, 0.99f, 0.88f, 1.0f});
        }
    };
}

#ifdef INDUSTRIAL_FRONTIER_WORLDMAP_RESTORE_DRAWTEXT_MACRO
#pragma pop_macro("DrawText")
#undef INDUSTRIAL_FRONTIER_WORLDMAP_RESTORE_DRAWTEXT_MACRO
#endif
