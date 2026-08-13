#include <iostream>
#include <SDL3/SDL.h>

int main() {
    if (SDL_Init(SDL_INIT_VIDEO)) {
        std::cout << "SDL Init" << std::endl;
    }
    else {
        std::cout << "SDL Cann't init" << std::endl;
    }

    return 0;
}
