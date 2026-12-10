#include <SDL2/SDL.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static const int SCREEN_W = 1280;
static const int SCREEN_H = 720;

static void logLine(const char* message) {
    FILE* file = std::fopen("/data/ORBIT CRAFT.log", "a");
    if (file) { std::fprintf(file, "%s\n", message); std::fclose(file); }
}

// Match the proven PS4 Calculator shutdown behavior: do not return from main.
static void stayAlive() {
    for (;;) SDL_Delay(1000);
}

static void fill(SDL_Renderer* renderer, int x, int y, int w, int h,
                 Uint8 r, Uint8 g, Uint8 b) {
    SDL_Rect rect{x, y, w, h};
    SDL_SetRenderDrawColor(renderer, r, g, b, 255);
    SDL_RenderFillRect(renderer, &rect);
}

int main(int, char**) {
    logLine("ORBIT_CRAFT: ENTRY");

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        logLine("ORBIT_CRAFT: SDL_INIT_FAILED");
        for (;;) SDL_Delay(1000);
    }
    logLine("ORBIT_CRAFT: SDL_INIT_OK");

    OrbisUserServiceInitializeParams userParams{};
    userParams.priority = ORBIS_KERNEL_PRIO_FIFO_LOWEST;
    int userId = -1;
    if (sceUserServiceInitialize(&userParams) != 0)
        logLine("ORBIT_CRAFT: USER_SERVICE_INIT_FAILED");
    if (sceUserServiceGetInitialUser(&userId) != 0 || userId < 0) {
        userId = -1;
        logLine("ORBIT_CRAFT: INITIAL_USER_UNAVAILABLE");
    }
    if (scePadInit() != 0) logLine("ORBIT_CRAFT: PAD_INIT_FAILED");
    int pad = userId >= 0
        ? scePadOpen(userId, ORBIS_PAD_PORT_TYPE_STANDARD, 0, nullptr)
        : -1;
    if (pad < 0) logLine("ORBIT_CRAFT: PAD_OPEN_FAILED");
    else logLine("ORBIT_CRAFT: PAD_OPEN_OK");

    SDL_Window* window = SDL_CreateWindow(
        "ORBIT CRAFT", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        SCREEN_W, SCREEN_H, SDL_WINDOW_SHOWN);
    if (!window) {
        logLine("ORBIT_CRAFT: WINDOW_CREATE_FAILED");
        for (;;) SDL_Delay(1000);
    }
    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) renderer = SDL_CreateRenderer(window, -1, 0);
    if (!renderer) {
        logLine("ORBIT_CRAFT: RENDERER_CREATE_FAILED");
        for (;;) SDL_Delay(1000);
    }
    SDL_RenderSetLogicalSize(renderer, SCREEN_W, SCREEN_H);
    logLine("ORBIT_CRAFT: RENDERER_READY");

    bool running = true;
    OrbisPadData state{};
    Uint32 previous = 0;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)
                running = false;
        }

        if (pad >= 0 && scePadReadState(pad, &state) == 0) {
            const Uint32 pressed = state.buttons & ~previous;
            if (pressed & ORBIS_PAD_BUTTON_OPTIONS) running = false;
            previous = state.buttons;
        }

        SDL_SetRenderDrawColor(renderer, 9, 14, 25, 255);
        SDL_RenderClear(renderer);

        // ORBIT CRAFT v0.1 native startup screen.
        fill(renderer, 0, 0, SCREEN_W, 8, 35, 145, 235);
        fill(renderer, 76, 92, 1128, 536, 15, 24, 42);
        fill(renderer, 76, 92, 1128, 3, 39, 91, 150);

        // Simple orbital mark, drawn without external font or image dependencies.
        SDL_SetRenderDrawColor(renderer, 65, 170, 245, 255);
        SDL_Rect ring{150, 190, 150, 150};
        SDL_RenderDrawRect(renderer, &ring);
        SDL_Rect core{197, 237, 56, 56};
        SDL_RenderFillRect(renderer, &core);
        SDL_SetRenderDrawColor(renderer, 220, 235, 250, 255);
        SDL_RenderDrawLine(renderer, 140, 265, 310, 265);
        SDL_RenderDrawLine(renderer, 225, 180, 225, 350);

        fill(renderer, 360, 205, 590, 18, 55, 82, 119);
        fill(renderer, 360, 250, 420, 10, 39, 61, 89);
        fill(renderer, 360, 285, 510, 10, 39, 61, 89);
        fill(renderer, 360, 370, 720, 2, 37, 58, 84);
        fill(renderer, 360, 410, 360, 54, 24, 82, 135);
        fill(renderer, 360, 490, 720, 8, 31, 48, 70);

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    logLine("ORBIT_CRAFT: EXIT_REQUESTED");
    if (pad >= 0) {
        scePadClose(pad);
        logLine("ORBIT_CRAFT: PAD_CLOSED");
    }
    SDL_DestroyRenderer(renderer);
    logLine("ORBIT_CRAFT: RENDERER_DESTROYED");
    SDL_DestroyWindow(window);
    logLine("ORBIT_CRAFT: WINDOW_DESTROYED");
    SDL_Quit();
    logLine("ORBIT_CRAFT: SDL_CLEANUP_DONE");

    // Returning from main after SDL teardown can trigger a PS4 crash.
    // Keep the process alive, matching the tested PS4 Calculator pattern.
    stayAlive();
}
