#pragma once

struct Color
{
    int r;
    int g;
    int b;
    int a;
};



namespace COLOR {
    inline constexpr Color RED = {255,0,0,255};
    inline constexpr Color GREEN = {0,255,0,255};
    inline constexpr Color BLUE = {0,0,255,255};
    inline constexpr Color BLACK = {0,0,0,255};
    inline constexpr Color WHITE = {255,255,255,255};
}