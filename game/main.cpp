#include <Engine.h>
#include <Graphics.h>
#include <Keyboard.h>
#include <Color.h>

int main() {
    Engine::init("Title", 600, 400);

    while (Engine::running) {
        Engine::run();

        const bool* key = KeyBoard::getState();

        if (key[KEY_0]) Graphics::setBgColor(COLOR::BLACK);
        if (key[KEY_1]) Graphics::setBgColor(COLOR::WHITE);

        Graphics::update();
        Engine::setFPS(60);
    }
    Engine::shutdown();
}