
#include <SDL3/SDL.h>

struct Player {
    float x;
    float y;
    float SPEED;
};

int main() {

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        return -1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "SDL3 Player",
        1000,
        600,
        0
    );

    if (window == nullptr) {
        SDL_Quit();
        return -1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window,
        nullptr
    );

    if (renderer == nullptr) {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }

    Player player = {0.0f, 0.0f, 5.0f};

    bool running = true;
    SDL_Event event;

    const Uint64 frameDelay = 1000 / 60;

    while (running) {

        Uint64 frameStart = SDL_GetTicks();

        // Events
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
        }

        // Keyboard
        const bool* key = SDL_GetKeyboardState(nullptr);

        if (key[SDL_SCANCODE_W])
            player.y -= player.SPEED;

        if (key[SDL_SCANCODE_S])
            player.y += player.SPEED;

        if (key[SDL_SCANCODE_A])
            player.x -= player.SPEED;

        if (key[SDL_SCANCODE_D])
            player.x += player.SPEED;

        // Background
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        // Player
        SDL_FRect rect = {
            player.x,
            player.y,
            50.0f,
            50.0f
        };

        SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
        SDL_RenderFillRect(renderer, &rect);

        // Present
        SDL_RenderPresent(renderer);

        // FPS Limiter
        Uint64 frameTime = SDL_GetTicks() - frameStart;

        if (frameTime < frameDelay) {
            SDL_Delay(static_cast<Uint32>(
                frameDelay - frameTime
            ));
        }
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
