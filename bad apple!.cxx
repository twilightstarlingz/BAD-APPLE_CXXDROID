#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VIDEO_FILE "Poop.txt"
#define AUDIO_FILE "track.mp3"

#define FPS 25

// Ukuran dasar tiap blok piksel (akan otomatis diskalakan ke layar HP)
#define CELL_WIDTH 8
#define CELL_HEIGHT 10

#define SCALE_X 1
#define SCALE_Y 1

#define MAX_FRAME_LINES 300
#define MAX_LINE_WIDTH 1024

int main(int argc, char *argv[]) {

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
        printf("SDL Error: %s\n", SDL_GetError());
        return 1;
    }

    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        printf("Audio Error: %s\n", Mix_GetError());
        SDL_Quit();
        return 1;
    }

    // Menggunakan FULLSCREEN_DESKTOP agar otomatis menyesuaikan resolusi layar HP
    SDL_Window *window = SDL_CreateWindow(
        "Bad Apple ASCII",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        0,
        0,
        SDL_WINDOW_FULLSCREEN_DESKTOP
    );

    if (!window) {
        printf("Window Error: %s\n", SDL_GetError());
        Mix_CloseAudio();
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(
        window,
        -1,
        SDL_RENDERER_ACCELERATED
    );

    if (!renderer) {
        renderer = SDL_CreateRenderer(
            window,
            -1,
            SDL_RENDERER_SOFTWARE
        );
    }

    if (!renderer) {
        printf("Renderer Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        Mix_CloseAudio();
        SDL_Quit();
        return 1;
    }

    // Mengatur resolusi logis agar gambar otomatis diperbesar dan rata tengah
    SDL_RenderSetLogicalSize(renderer, 800, 600);

    Mix_Music *music = Mix_LoadMUS(AUDIO_FILE);

    if (!music) {
        printf("Musik gagal dimuat: %s\n", Mix_GetError());
    }

    FILE *file = fopen(VIDEO_FILE, "r");

    if (!file) {
        printf("Poop.txt tidak ditemukan! atau kek taek\n");

        if (music)
            Mix_FreeMusic(music);

        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        Mix_CloseAudio();
        SDL_Quit();
        return 1;
    }

    char frame[MAX_FRAME_LINES][MAX_LINE_WIDTH];
    char line[MAX_LINE_WIDTH];

    int line_count = 0;
    int frame_number = 0;

    if (music) {
        Mix_PlayMusic(music, 1);
    }

    Uint32 start_time = SDL_GetTicks();

    int running = 1;
    SDL_Event event;

    while (running && fgets(line, sizeof(line), file)) {

        if (strstr(line, "---FRAME---") != NULL) {

            Uint32 target_time = (frame_number * 1000) / FPS;
            Uint32 elapsed = SDL_GetTicks() - start_time;

            if (elapsed < target_time) {
                SDL_Delay(target_time - elapsed);
            }

            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
            SDL_RenderClear(renderer);

            // Menghitung lebar & tinggi frame agar gambar tepat di tengah layar
            int max_cols = 0;
            for (int r = 0; r < line_count; r += SCALE_Y) {
                int len = strlen(frame[r]);
                if (len > 0 && frame[r][len - 1] == '\n') len--;
                if (len > max_cols) max_cols = len;
            }

            int total_w = (max_cols / SCALE_X) * CELL_WIDTH;
            int total_h = (line_count / SCALE_Y) * CELL_HEIGHT;

            int start_x = (800 - total_w) / 2;
            int start_y = (600 - total_h) / 2;
            if (start_x < 0) start_x = 0;
            if (start_y < 0) start_y = 0;

            int y = start_y;

            for (int row = 0; row < line_count; row += SCALE_Y) {

                int x = start_x;

                for (int col = 0;
                     frame[row][col] != '\0' &&
                     frame[row][col] != '\n';
                     col += SCALE_X) {

                    if (frame[row][col] != ' ') {

                        SDL_Rect rect = {
                            x,
                            y,
                            CELL_WIDTH,
                            CELL_HEIGHT
                        };

                        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
                        SDL_RenderFillRect(renderer, &rect);
                    }

                    x += CELL_WIDTH;
                }

                y += CELL_HEIGHT;
            }

            SDL_RenderPresent(renderer);

            line_count = 0;
            frame_number++;
        }
        else {
            if (line_count < MAX_FRAME_LINES) {
                strncpy(frame[line_count], line, MAX_LINE_WIDTH - 1);
                frame[line_count][MAX_LINE_WIDTH - 1] = '\0';
                line_count++;
            }
        }

        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = 0;
            }
            if (event.type == SDL_KEYDOWN &&
                event.key.keysym.sym == SDLK_ESCAPE) {
                running = 0;
            }
        }
    }

    fclose(file);

    Mix_HaltMusic();

    if (music)
        Mix_FreeMusic(music);

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    Mix_CloseAudio();
    SDL_Quit();

    return 0;
}
