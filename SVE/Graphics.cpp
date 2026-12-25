#include <SDL3/SDL.h>
#include <vector>
#include <iostream>
#include "Graphics.h"
#include "Engine.h"


std::vector<Rect> Graphics::rects;



void Graphics::setBgColor(int r = 0, int g = 0, int b = 0, int a = 255) {
    SDL_SetRenderDrawColor(Engine::renderer, r, g, b, a);
    SDL_RenderClear(Engine::renderer);
};
void Graphics::setBgColor(Color color) {
    Graphics::setBgColor(color.r, color.g, color.b, color.a);
};


void Graphics::createRect(std::string name, int x, int y, int w, int h) {
    rects.push_back({name, x, y, w, h});
};
bool Graphics::changeRectPos(std::string name, int x, int y) {
    int andis = 0;
    int tr = 0;
    for (int i = 0; i < rects.size(); i++) {
        if (rects[i].name == name) {
            tr++;
            andis = i;
            break;
        }
    }

    rects[andis].x = x;
    rects[andis].y = y;

    return true;
};


bool Graphics::showRect(std::string name, int r, int g, int b, int a) {

    for (const auto& item : rects) {

        if (item.name == name) {

            SDL_FRect rect = {
                (float)item.x,
                (float)item.y,
                (float)item.w,
                (float)item.h
            };

            SDL_SetRenderDrawColor(
                Engine::renderer, r, g, b, a
            );

            return SDL_RenderFillRect(
                Engine::renderer, &rect
            );
        }
    }

    std::cout << "Rect not found: " << name << '\n';
    return false;
}

void Graphics::showRect(std::string name, Color color) {
    Graphics::showRect(name, color.r, color.g, color.b, color.a);
};


void Graphics::update() {
    SDL_RenderPresent(Engine::renderer);
};
