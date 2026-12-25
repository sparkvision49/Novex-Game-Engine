#pragma once

#include <SDL3/SDL.h>
#include <string>

class Engine {
    private:
        static SDL_Window* window;
        static SDL_Event event;
        
    public: 
    static bool init(std::string title, int width, int height);
    static void run();
    static void shutdown();
    static SDL_Renderer* renderer;
    static int running;
    static void setFPS(int fps);
};