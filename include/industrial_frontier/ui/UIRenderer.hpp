#pragma once

#ifdef DrawText
#pragma push_macro("DrawText")
#undef DrawText
#define INDUSTRIAL_FRONTIER_UI_RESTORE_DRAWTEXT_MACRO
#endif

#include <memory>
#include <vector>
#include <cstdint>
#include <string>
#include <string_view>

namespace industrial_frontier
{
    struct UIColor
    {
        float r = 1.0f;
        float g = 1.0f;
        float b = 1.0f;
        float a = 1.0f;
    };

    class UIRenderer
    {
    public:
        UIRenderer();
        ~UIRenderer();

        UIRenderer(const UIRenderer&) = delete;
        UIRenderer& operator=(const UIRenderer&) = delete;

        bool Initialize();
        void Shutdown();
        void BeginFrame(int width, int height);
        void EndFrame();
        void DrawRectangle(float x, float y, float width, float height, UIColor color);
        void DrawTerrainMap(float x, float y, float size,
            std::shared_ptr<const std::vector<std::uint8_t>> rgba,
            int pixelWidth, int pixelHeight, std::uint64_t revision);
        void DrawIcon(std::string_view iconId, float x, float y,
            float width, float height);
        void DrawText(std::string_view text, float x, float y, float scale, UIColor color);
        float MeasureText(std::string_view text, float scale);
        float TextHeight(float scale) const;

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}

#ifdef INDUSTRIAL_FRONTIER_UI_RESTORE_DRAWTEXT_MACRO
#pragma pop_macro("DrawText")
#undef INDUSTRIAL_FRONTIER_UI_RESTORE_DRAWTEXT_MACRO
#endif
