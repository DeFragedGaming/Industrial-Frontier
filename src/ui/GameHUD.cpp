#include "industrial_frontier/ui/TerrainMinimap.hpp"
#include "industrial_frontier/ui/GameHUD.hpp"
#include "industrial_frontier/ui/WorldTargetPresentation.hpp"
#include "industrial_frontier/ui/PolishHelpers.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cctype>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace industrial_frontier
{
    namespace
    {
        constexpr UIColor Accent{0.95f, 0.49f, 0.13f, 1.0f};
        constexpr UIColor Text{0.94f, 0.95f, 0.97f, 1.0f};
        constexpr UIColor Secondary{0.68f, 0.74f, 0.78f, 1.0f};
        constexpr UIColor Backdrop{0.02f, 0.035f, 0.055f, 0.79f};
        constexpr UIColor Shadow{0.012f, 0.018f, 0.025f, 0.96f};
        constexpr UIColor Alert{0.95f, 0.74f, 0.32f, 1.0f};

        void DrawCentered(UIRenderer& ui, std::string_view value, float centerX,
            float y, float scale, const UIColor& color)
        {
            ui.DrawText(value, centerX - ui.MeasureText(value, scale) * 0.5f,
                y, scale, color);
        }

        std::vector<std::string> WrapAssay(UIRenderer& ui,
            const std::string& assay, float maximumWidth, float scale)
        {
            std::vector<std::string> lines;
            std::string normalized;
            normalized.reserve(assay.size() + 4);
            for (std::size_t i = 0; i < assay.size(); ++i)
            {
                if (i + 1 < assay.size() && assay[i] == ' ' && assay[i + 1] == ' ')
                {
                    normalized += '\n';
                    while (i + 1 < assay.size() && assay[i + 1] == ' ')
                    {
                        ++i;
                    }
                    continue;
                }
                normalized += assay[i];
            }

            std::size_t separator = 0;
            while ((separator = normalized.find(", ", separator)) != std::string::npos)
            {
                normalized.replace(separator, 2, "\n");
                ++separator;
            }

            const auto gangue = normalized.find("GANGUE:");
            if (gangue != std::string::npos && gangue > 0 &&
                normalized[gangue - 1] != '\n')
            {
                normalized.insert(gangue, "\n");
            }

            std::istringstream input(normalized);
            std::string section;
            while (std::getline(input, section))
            {
                std::istringstream words(section);
                std::string line;
                std::string word;
                while (words >> word)
                {
                    const std::string candidate = line.empty() ? word : line + " " + word;
                    if (!line.empty() && ui.MeasureText(candidate, scale) > maximumWidth)
                    {
                        lines.push_back(line);
                        line = word;
                    }
                    else
                    {
                        line = candidate;
                    }
                }
                if (!line.empty())
                {
                    lines.push_back(line);
                }
            }
            return lines;
        }

        std::string PositionString(const HUDWorldState& world)
        {
            std::ostringstream stream;
            stream << std::fixed << std::setprecision(1)
                   << "X " << world.x
                   << "   Y " << world.y
                   << "   Z " << world.z;
            return stream.str();
        }

        void DrawCrosshair(UIRenderer& ui, int width, int height, bool pulse)
        {
            const float cx = static_cast<float>(width) * 0.5f;
            const float cy = static_cast<float>(height) * 0.5f;
            const float scale = std::clamp(
                static_cast<float>(std::min(width, height)) / 720.0f,
                0.8f, 1.4f);
            const float gap = 5.0f * scale;
            const float length = 8.0f * scale;
            const float thickness = std::max(2.0f * scale, 1.6f);
            const UIColor color = pulse ? Alert : Accent;

            const auto segment = [&](float x, float y, float w, float h)
            {
                ui.DrawRectangle(x - 1.0f, y - 1.0f,
                    w + 2.0f, h + 2.0f, Shadow);
                ui.DrawRectangle(x, y, w, h, color);
            };

            segment(cx - gap - length, cy - thickness * 0.5f,
                length, thickness);
            segment(cx + gap, cy - thickness * 0.5f,
                length, thickness);
            segment(cx - thickness * 0.5f, cy - gap - length,
                thickness, length);
            segment(cx - thickness * 0.5f, cy + gap,
                thickness, length);
            ui.DrawRectangle(cx - 1.0f, cy - 1.0f, 2.0f, 2.0f, Text);
        }

        UIColor OreMarkerColor(std::string_view symbol)
        {
            if (symbol == "Cu") return {0.80f, 0.50f, 0.30f, 1.0f};
            if (symbol == "Sn") return {0.74f, 0.77f, 0.82f, 1.0f};
            if (symbol == "Fe") return {0.72f, 0.47f, 0.35f, 1.0f};
            if (symbol == "Au") return {0.91f, 0.77f, 0.26f, 1.0f};
            if (symbol == "Ag") return {0.83f, 0.86f, 0.90f, 1.0f};
            if (symbol == "Pb") return {0.48f, 0.50f, 0.57f, 1.0f};
            if (symbol == "Zn") return {0.72f, 0.79f, 0.83f, 1.0f};
            if (symbol == "Mn") return {0.84f, 0.82f, 0.77f, 1.0f};
            return {0.94f, 0.95f, 0.97f, 1.0f};
        }

        void DrawFilledTriangle(UIRenderer& ui,
            const std::array<std::pair<float, float>, 3>& points,
            const UIColor& color)
        {
            const float minY = std::min({points[0].second, points[1].second, points[2].second});
            const float maxY = std::max({points[0].second, points[1].second, points[2].second});
            for (int y = static_cast<int>(std::floor(minY));
                 y <= static_cast<int>(std::ceil(maxY)); ++y)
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
                    {
                        intersections[count++] = a.first +
                            (sampleY - a.second) * (b.first - a.first) /
                            (b.second - a.second);
                    }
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

        void DrawPlayerArrow(UIRenderer& ui, float centerX, float centerY,
            float yawDegrees, const UIColor& color)
        {
            const float angle = yawDegrees * 3.14159265358979323846f / 180.0f;
            const float fx = std::cos(angle);
            const float fy = std::sin(angle);
            const auto point = [&](float side, float along, float shiftX, float shiftY)
            {
                return std::pair<float, float>{
                    centerX + side * (-fy) + along * fx + shiftX,
                    centerY + side * fx + along * fy + shiftY};
            };
            const std::array<std::pair<float, float>, 3> outline{{
                point(0.0f, 15.0f, 1.0f, 1.0f),
                point(-8.0f, -9.0f, 1.0f, 1.0f),
                point(8.0f, -9.0f, 1.0f, 1.0f)
            }};
            DrawFilledTriangle(ui, outline,
                UIColor{0.015f, 0.025f, 0.035f, 0.96f});
            const std::array<std::pair<float, float>, 3> interior{{
                point(0.0f, 12.2f, 0.0f, 0.0f),
                point(-5.5f, -6.2f, 0.0f, 0.0f),
                point(5.5f, -6.2f, 0.0f, 0.0f)
            }};
            DrawFilledTriangle(ui, interior, color);
            ui.DrawRectangle(centerX - 1.5f, centerY - 1.5f, 3.0f, 3.0f,
                UIColor{1.0f, 0.97f, 0.83f, 1.0f});
        }
    }

    void GameHUD::Reset()
    {
        m_feedbackRemaining = 0.0f;
        m_saveStatusRemaining = 0.0f;
        m_saveSucceeded = false;
        m_effectClock = 0.0f;
        m_fpsAccumulated = 0.0f;
        m_frameCount = 0;
        m_displayFps = 0;
    }

    void GameHUD::Update(float deltaTime)
    {
        const float elapsed = std::clamp(deltaTime, 0.0f, 0.5f);
        m_feedbackRemaining = std::max(0.0f, m_feedbackRemaining - elapsed);
        m_saveStatusRemaining = std::max(0.0f, m_saveStatusRemaining - elapsed);
        m_effectClock += elapsed;
        m_fpsAccumulated += elapsed;
        ++m_frameCount;
        if (m_fpsAccumulated >= 0.5f)
        {
            m_displayFps = static_cast<int>(
                std::round(static_cast<float>(m_frameCount) / m_fpsAccumulated));
            m_fpsAccumulated = 0.0f;
            m_frameCount = 0;
        }
    }

    void GameHUD::ToggleDetails()
    {
        m_showDetails = !m_showDetails;
    }

    void GameHUD::ReportDig(bool success)
    {
        m_lastDigSucceeded = success;
        m_feedbackRemaining = success ? 0.55f : 0.35f;
    }

    void GameHUD::ReportSaveStatus(bool success)
    {
        m_saveSucceeded = success;
        m_saveStatusRemaining = success ? 2.8f : 6.0f;
    }

    void GameHUD::Render(
        UIRenderer& ui,
        const HUDWorldState& world,
        int width,
        int height) const
    {
        if (width <= 0 || height <= 0)
        {
            return;
        }

        DrawCrosshair(ui, width, height,
            m_lastDigSucceeded && m_feedbackRemaining > 0.0f);

        if (world.minimapReady && width >= 620 && height >= 400)
        {
            constexpr float panelWidth = 238.0f;
            constexpr float panelHeight = 274.0f;
            constexpr float radius = 94.0f;
            constexpr float diameter = radius * 2.0f;
            const float panelX = static_cast<float>(width) - panelWidth - 18.0f;
            const float panelY = 82.0f;
            const float centerX = panelX + panelWidth * 0.5f;
            const float centerY = panelY + 120.0f;
            const float mapLeft = centerX - radius;
            const float mapTop = centerY - radius;

            ui.DrawRectangle(panelX - 1.0f, panelY - 1.0f,
                panelWidth + 2.0f, panelHeight + 2.0f, Shadow);
            ui.DrawRectangle(panelX, panelY, panelWidth, panelHeight, Backdrop);
            ui.DrawRectangle(panelX, panelY, 3.0f, panelHeight, Accent);
            ui.DrawText("MINIMAP", panelX + 14.0f, panelY + 10.0f, 0.98f, Text);

            ui.DrawTerrainMap(mapLeft, mapTop, diameter, world.minimapPixels,
                TerrainMinimapImage::Width, TerrainMinimapImage::Width,
                world.minimapRevision);

            for (int i = 0; i < 180; ++i)
            {
                const float angle = static_cast<float>(i) / 180.0f * 6.28318530718f;
                const float c = std::cos(angle);
                const float s = std::sin(angle);
                ui.DrawRectangle(centerX + c * (radius + 1.5f) - 1.3f,
                    centerY + s * (radius + 1.5f) - 1.3f,
                    2.6f, 2.6f, UIColor{0.92f, 0.93f, 0.94f, 0.96f});
                ui.DrawRectangle(centerX + c * (radius - 2.0f) - 0.9f,
                    centerY + s * (radius - 2.0f) - 0.9f,
                    1.8f, 1.8f, UIColor{0.08f, 0.11f, 0.14f, 0.88f});
            }

            const float northBadgeW = 22.0f;
            ui.DrawRectangle(centerX - northBadgeW * 0.5f, panelY + 28.0f,
                northBadgeW, 16.0f, UIColor{0.96f, 0.97f, 0.98f, 0.94f});
            ui.DrawText("N", centerX - ui.MeasureText("N", 0.92f) * 0.5f,
                panelY + 29.0f, 0.92f, UIColor{0.04f, 0.05f, 0.06f, 1.0f});

            for (const HUDMapOre& ore : world.minimapOres)
            {
                const float px = centerX + (ore.offsetX / HUDMinimapWorldRadius) * radius;
                const float py = centerY + (ore.offsetZ / HUDMinimapWorldRadius) * radius;
                const float dx = px - centerX;
                const float dy = py - centerY;
                const float distSq = dx * dx + dy * dy;
                if (distSq > (radius - 11.0f) * (radius - 11.0f) ||
                    distSq < 14.0f * 14.0f)
                {
                    continue;
                }
                const float scale = 0.82f;
                const float labelW = ui.MeasureText(ore.symbol, scale);
                const UIColor oreColor = OreMarkerColor(ore.symbol);
                ui.DrawRectangle(px - labelW * 0.5f - 4.0f, py - 2.0f,
                    labelW + 8.0f, ui.TextHeight(scale) + 3.5f,
                    UIColor{0.02f, 0.04f, 0.06f, 0.92f});
                ui.DrawRectangle(px - labelW * 0.5f - 4.0f, py - 2.0f,
                    2.5f, ui.TextHeight(scale) + 3.5f, oreColor);
                ui.DrawText(ore.symbol, px - labelW * 0.5f + 1.0f, py - 1.0f,
                    scale, UIColor{0.97f, 0.95f, 0.88f, 1.0f});
            }

            DrawPlayerArrow(ui, centerX, centerY, world.playerYawDegrees, Accent);

            const std::string biome = world.biomeName.empty() ? "UNKNOWN" : world.biomeName;
            const float biomeScale = 0.94f;
            const float biomeW = ui.MeasureText(biome, biomeScale);
            ui.DrawText(biome, centerX - biomeW * 0.5f,
                panelY + panelHeight - 28.0f, biomeScale, Text);
        }
        if (world.treeChopping)
        {
            const float cx = static_cast<float>(width) * 0.5f;
            const float cy = static_cast<float>(height) * 0.5f;
            for (int chip = 0; chip < 6; ++chip)
            {
                const float phase = std::fmod(m_effectClock * 2.9f +
                    static_cast<float>(chip) * 0.173f, 1.0f);
                const float side = chip % 2 == 0 ? 1.0f : -1.0f;
                const float x = cx + side * (12.0f + phase * (19.0f + chip * 2.0f));
                const float y = cy - 5.0f - 30.0f * phase +
                    26.0f * phase * phase + chip * 3.0f;
                ui.DrawRectangle(x, y, 2.0f + (chip % 3), 3.0f,
                    UIColor{0.72f, 0.47f, 0.22f, 0.78f * (1.0f - phase)});
            }
        }

        if (m_saveStatusRemaining > 0.0f && width > 420)
        {
            const std::string notice = m_saveSucceeded ? "WORLD SAVED" : "SAVE FAILED - CHECK LOG";
            const float scale = 0.95f;
            const float panelW = ui.MeasureText(notice, scale) + 25.0f;
            const float x = static_cast<float>(width) - panelW - 18.0f;
            const float y = 16.0f;
            const float fade = std::clamp(m_saveStatusRemaining * 1.6f, 0.0f, 1.0f);
            UIColor fadedBack = Backdrop;
            UIColor fadedText = Text;
            UIColor indicator = m_saveSucceeded
                ? UIColor{0.29f, 0.76f, 0.42f, 1.0f} : Alert;
            fadedBack.a *= fade;
            fadedText.a *= fade;
            indicator.a *= fade;
            ui.DrawRectangle(x, y, panelW, 27.0f, fadedBack);
            ui.DrawRectangle(x, y, 3.0f, 27.0f, indicator);
            ui.DrawText(notice, x + 12.0f, y + 6.0f, scale, fadedText);
        }
        if (IsResourceNotice(world.resourceNotice) && width > 440)
        {
            const float scale = 0.88f;
            std::string notice = world.resourceNotice;
            if (notice.size() > 56)
                notice = notice.substr(0, 53) + "...";
            const float panelW = std::min(ui.MeasureText(notice, scale) + 25.0f,
                static_cast<float>(width) - 30.0f);
            const float x = static_cast<float>(width) - panelW - 18.0f;
            const float y = m_saveStatusRemaining > 0.0f ? 49.0f : 16.0f;
            UIColor fadedBack = Backdrop;
            UIColor fadedAccent = Accent;
            UIColor fadedText = Text;
            fadedBack.a *= world.noticeOpacity;
            fadedAccent.a *= world.noticeOpacity;
            fadedText.a *= world.noticeOpacity;
            ui.DrawRectangle(x, y, panelW, 27.0f, fadedBack);
            ui.DrawRectangle(x, y, 3.0f, 27.0f, fadedAccent);
            ui.DrawText(notice, x + 12.0f, y + 6.0f, scale, fadedText);
        }

        float targetPanelBottom = static_cast<float>(height) * 0.5f + 48.0f;
        const WorldTargetPresentation presentation =
            TargetPresentation(world.targetMaterial, world.targetIsOre);
        if (m_showDetails && height >= 300 && world.hasTarget &&
            presentation != WorldTargetPresentation::Hidden)
        {
            const bool machine = presentation == WorldTargetPresentation::Detailed;
            const float centerX = static_cast<float>(width) * 0.5f;
            const float panelWidth = std::min(machine ? 410.0f : 276.0f,
                static_cast<float>(width) - 28.0f);
            const float panelX = centerX - panelWidth * 0.5f;
            const float panelY = static_cast<float>(height) * 0.5f + 43.0f;
            float titleScale = machine ? 1.12f : 0.83f;
            const float measuredTitle = ui.MeasureText(world.targetMaterial, titleScale);
            if (measuredTitle > panelWidth - 16.0f)
                titleScale *= (panelWidth - 16.0f) / measuredTitle;
            const float bodyScale = machine ? 0.98f : 0.75f;
            const float availableWidth = panelWidth - (machine ? 28.0f : 16.0f);

            std::vector<std::string> detailLines;
            if (world.targetIsOre && !world.targetAssay.empty())
            {
                detailLines = WrapAssay(ui, world.targetAssay,
                    availableWidth, bodyScale);
                const std::size_t maxLines = machine ? 3 : 2;
                if (detailLines.size() > maxLines)
                {
                    detailLines.resize(maxLines);
                    if (machine)
                        detailLines.back() = "MORE DETAILS: PRESS G";
                }
            }

            const float titleHeight = std::max(machine ? 18.0f : 14.0f,
                ui.TextHeight(titleScale) + (machine ? 4.0f : 2.0f));
            const float bodyHeight = std::max(machine ? 18.0f : 12.0f,
                ui.TextHeight(bodyScale) + (machine ? 4.0f : 2.0f));
            const float panelHeight = (machine ? 22.0f : 13.0f) +
                titleHeight + static_cast<float>(detailLines.size()) * bodyHeight;

            ui.DrawRectangle(panelX, panelY, panelWidth, panelHeight, Backdrop);
            ui.DrawRectangle(panelX, panelY, panelWidth,
                machine ? 2.0f : 1.0f, Accent);
            DrawCentered(ui, world.targetMaterial, centerX,
                panelY + (machine ? 9.0f : 5.0f), titleScale, Text);

            float lineY = panelY + (machine ? 9.0f : 5.0f) + titleHeight;
            for (const std::string& line : detailLines)
            {
                DrawCentered(ui, line, centerX, lineY, bodyScale, Secondary);
                lineY += bodyHeight;
            }
            targetPanelBottom = panelY + panelHeight;
            if (machine && world.furnaceTarget)
            {
                const auto drawBar = [&](float y, float fill,
                    const std::string& label, const UIColor& color)
                {
                    ui.DrawRectangle(panelX, y, panelWidth, 12.0f, Shadow);
                    ui.DrawRectangle(panelX + 2.0f, y + 2.0f,
                        (panelWidth - 4.0f) * std::clamp(fill, 0.0f, 1.0f),
                        8.0f, color);
                    DrawCentered(ui, label, centerX, y + 16.0f, 0.86f, Secondary);
                };
                const float fuelY = targetPanelBottom + 8.0f;
                drawBar(fuelY, world.furnaceFuelRatio, world.furnaceFuelLabel,
                    UIColor{0.93f, 0.58f, 0.18f, 1.0f});
                const float smeltY = fuelY + 38.0f;
                drawBar(smeltY, world.furnaceSmeltRatio, world.furnaceSmeltLabel,
                    UIColor{0.35f, 0.75f, 0.57f, 1.0f});
                targetPanelBottom = smeltY + 38.0f;
            }
            if (machine && !world.furnaceTarget && world.machineProgressActive)
            {
                const float workY = targetPanelBottom + 8.0f;
                const float fill = std::clamp(world.machineProgress, 0.0f, 1.0f);
                ui.DrawRectangle(panelX, workY, panelWidth, 11.0f, Shadow);
                ui.DrawRectangle(panelX + 2.0f, workY + 2.0f,
                    (panelWidth - 4.0f) * fill, 7.0f, Accent);
                DrawCentered(ui, world.machineProgressLabel, centerX,
                    workY + 15.0f, 0.83f, Secondary);
                targetPanelBottom = workY + 36.0f;
            }
            if (!world.currentHint.empty())
            {
                DrawCentered(ui, world.currentHint, centerX,
                    targetPanelBottom + 3.0f, 0.86f, Accent);
                targetPanelBottom += 22.0f;
            }
        }

        if (!world.placementHint.empty() && height >= 340)
        {
            const float centerX = static_cast<float>(width) * 0.5f;
            DrawCentered(ui, world.placementHint, centerX,
                targetPanelBottom + 8.0f, 0.88f,
                world.placementHint == "READY TO PLACE" ? Secondary : Alert);
            targetPanelBottom += 22.0f;
        }

        if (world.miningActive && height >= 280)
        {
            const float centerX = static_cast<float>(width) * 0.5f;
            const float centerY = static_cast<float>(height) * 0.5f;
            const float barWidth = std::min(310.0f,
                static_cast<float>(width) - 40.0f);
            const float barX = centerX - barWidth * 0.5f;
            const float barY = std::max(centerY + 81.0f,
                targetPanelBottom + 13.0f);
            const float progress = std::clamp(world.miningProgress, 0.0f, 1.0f);
            ui.DrawRectangle(barX - 3.0f, barY - 3.0f,
                barWidth + 6.0f, 20.0f, Shadow);
            ui.DrawRectangle(barX, barY, barWidth, 14.0f, Backdrop);
            ui.DrawRectangle(barX, barY, barWidth * progress, 14.0f, Accent);
            const bool chopping = world.miningName.find("TREE") != std::string::npos;
            std::string label = std::string(chopping ? "CHOPPING " : "MINING ") +
                world.miningName + "  " +
                std::to_string(world.miningHits) + "/" +
                std::to_string(world.miningHitsRequired) + " HITS";
            std::transform(label.begin(), label.end(), label.begin(),
                [](unsigned char c)
                {
                    return static_cast<char>(std::toupper(c));
                });
            const float textWidth = ui.MeasureText(label, 1.02f);
            ui.DrawText(label, centerX - textWidth * 0.5f,
                barY + 22.0f, 1.02f, Text);
        }
        else if (!world.miningFeedback.empty() &&
            !IsResourceNotice(world.miningFeedback) && height >= 280)
        {
            const float textWidth = ui.MeasureText(world.miningFeedback, 0.95f);
            ui.DrawText(world.miningFeedback,
                (static_cast<float>(width) - textWidth) * 0.5f,
                static_cast<float>(height) * 0.5f + 82.0f,
                0.95f, Accent);
        }

        if (!world.miningActive && m_feedbackRemaining > 0.0f && height >= 280)
        {
            const std::string feedback = m_lastDigSucceeded
                ? "EXCAVATING" : "NOTHING IN REACH";
            const float scale = 1.05f;
            const float x = std::max(8.0f,
                (static_cast<float>(width) - ui.MeasureText(feedback, scale)) * 0.5f);
            ui.DrawText(feedback, x,
                static_cast<float>(height) * 0.5f + 79.0f,
                scale, m_lastDigSucceeded ? Accent : Secondary);
        }

        if (!m_showDetails || width < 420 || height < 300)
        {
            return;
        }

        const float margin = 18.0f;
        const float panelWidth = std::min(360.0f,
            static_cast<float>(width) - margin * 2.0f);
        const float panelHeight = 90.0f;
        const float panelY = static_cast<float>(height) - panelHeight - margin;
        ui.DrawRectangle(margin, panelY,
            panelWidth, panelHeight, Backdrop);
        ui.DrawRectangle(margin, panelY, 3.0f, panelHeight, Accent);
        ui.DrawText("LOCATION", margin + 15.0f, panelY + 10.0f,
            1.1f, Accent);
        ui.DrawText(PositionString(world), margin + 15.0f,
            panelY + 33.0f, 1.25f, Text);

        std::ostringstream details;
        details << "CHUNKS " << world.loadedChunks
                << "   FPS " << (m_displayFps > 0
                    ? std::to_string(m_displayFps) : "--")
                << "   " << (world.grounded ? "GROUNDED" : "AIRBORNE");
        ui.DrawText(details.str(), margin + 15.0f,
            panelY + 62.0f, 1.05f, Secondary);

        if (world.terrainUpdating && width >= 760)
        {
            const std::string message = "UPDATING TERRAIN";
            const float scale = 1.15f;
            const float messageWidth = ui.MeasureText(message, scale);
            const float x = static_cast<float>(width) - messageWidth - 24.0f;
            const float y = static_cast<float>(height) - 52.0f;
            ui.DrawText(message, x, y, scale, Alert);
        }

        if (width >= 950)
        {
            const std::string hints = "LMB DIG/CHOP    E GATHER    C CRAFT    I BAG    F5 SAVE    ESC PAUSE";
            const float scale = 1.0f;
            const float x = static_cast<float>(width) -
                ui.MeasureText(hints, scale) - 18.0f;
            ui.DrawText(hints, std::max(x, margin + panelWidth + 16.0f),
                static_cast<float>(height) - 19.0f, scale, Secondary);
        }
    }
}
