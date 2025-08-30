#ifndef STYLE_HPP
#define STYLE_HPP

#include <Particule/Core/ParticuleCore.hpp>
#include <Particule/Engine/ParticuleEngine.hpp>

using namespace Particule::Core;
using namespace Particule::Engine;

inline void DrawTextWithOutline(Font* font, const std::string& text, int x, int y, const Color& color, const Color& outlineColor, int size, int outlineThickness)
{
    for (int i = -outlineThickness; i <= outlineThickness; ++i)
    {
        for (int j = -outlineThickness; j <= outlineThickness; ++j)
        {
            if (i != 0 || j != 0)
            {
                font->DrawText(text, x + i, y + j, outlineColor, size);
            }
        }
    }
    font->DrawText(text, x, y, color, size);
};

inline void ButtonTextWithOutline(Font* font, const std::string& text, int x, int y, const Color& color, const Color& outlineColor, int size, int outlineThickness, bool hover)
{
    DrawTextWithOutline(font, text, x, y + 3, Color::Black, Color::Black, size, outlineThickness);
    if (hover)
        DrawTextWithOutline(font, text, x, y, Color::Black, Color::White, size, outlineThickness);
    else
        DrawTextWithOutline(font, text, x, y, color, outlineColor, size, outlineThickness);
}

inline void ButtonBox(int x, int y, int w, int h)
{
    DrawLine(x, y, x + w, y, Color::FromHex(0x3f1f1c));
    DrawRectFilled(x, y+1, w, h-1, Color::FromHex(0x4d2a26));
    DrawRectOutline(x-1, y-1, w+2, h+2, Color::FromHex(0x8e5e58));
    DrawRectOutline(x-2, y-2, w+4, h+4, Color::FromHex(0x6d403b));
}

#endif // STYLE_HPP