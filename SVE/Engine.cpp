#include "Engine.h"
#include <iostream>
#include <string>

SDL_Window* Engine::window = nullptr;
SDL_Renderer* Engine::renderer = nullptr;
int Engine::running = false;
SDL_Event Engine::event;


bool Engine::init(std::string title = "SVE", int width = 600, int height = 400) {

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        printf("SDL Init Error\n");
        return false;
    }

    window = SDL_CreateWindow(title.c_str(), width, height, 0);

    if (window == nullptr) {
        printf("Create Window Error\ncode:001SV\n");
        SDL_Quit();
        return false;
    }

    renderer = SDL_CreateRenderer(window, nullptr);

    if (renderer == nullptr) {
        printf("Create Renderer Error\ncode:002SV\n");
        SDL_DestroyWindow(window);
        SDL_Quit();
        return false;
    }

    running = true;
    return true;
}


void Engine::run() {
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {
            running = 0;
        }
    }
};


void Engine::setFPS(int fps) {
    SDL_Delay(1000 / fps);
};


void Engine::shutdown() {
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    renderer = nullptr;
    window = nullptr;

    SDL_Quit();
}