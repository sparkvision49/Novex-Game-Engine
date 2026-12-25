#pragma once

#include <SDL3/SDL.h>
#include <vector>
#include <string>
#include "Engine.h"
#include "Color.h"


struct Rect {
    std::string name;
    int x;
    int y;
    int w;
    int h;
};

class Graphics {
    private:
        static std::vector<Rect> rects;
    public:
        static void setBgColor(int r, int g, int b, int a);
        static void setBgColor(Color color);
        static void createRect(std::string name, int x, int y, int w, int h);
        static bool changeRectPos(std::string name, int x, int y);
        static bool showRect(std::string name, int r, int g, int b, int a);
        static void showRect(std::string name, Color color);
        static void update();
};