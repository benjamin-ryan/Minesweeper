#include <stdio.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

enum State {
    HIDDEN,
    REVEALED,
    FLAGGED
};

typedef struct {
    int value;
    enum State state;
} Tile;

typedef struct {
    int x;
    int y;
} Coordinate;

typedef struct {
    int bombCount;
    int tileWidth;
    int tileHeight;
    int tileSize;
} GameMode;

const GameMode Easy = { 10, 10, 8, 40 };
const GameMode Medium = { 40, 18, 14, 40 };
const GameMode Hard = { 99, 24, 20, 40 };

void generateBombLocations(int range, int count, int bombs[count]) {
    int nums[range];
    for (int i = 0; i < range; i++) {
        nums[i] = i;
    }

    for (int i = 0; i < count; i++) {
        int j = i + rand() % (range - i);

        int temp = nums[i];
        nums[i] = nums[j];
        nums[j] = temp;

        bombs[i] = nums[i];
    }
}

Coordinate mapLinearTo2D(int linearPos, int width) {
    Coordinate coord;

    coord.y = linearPos / width;
    coord.x = linearPos % width;

    return coord;
}

void calculateMineProximity(int width, int height, Tile grid[height][width], int* bombs, int bombCount) {
    // grid[y][x]
    for (int i = 0; i < bombCount; i++) {
        Coordinate bombCoord = mapLinearTo2D(bombs[i], width);
        int x = bombCoord.x;
        int y = bombCoord.y;

        // Mark the bomb coordinate as a mine
        grid[y][x].value = -1;

        for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
                if (dy == 0 && dx == 0) continue;

                int nx = x + dx;
                int ny = y + dy;

                if (nx < 0 || ny < 0 || nx >= width || ny >= height) continue;
                if (grid[ny][nx].value == -1) continue;

                grid[ny][nx].value++;
            }
        }
    }
}

void initializeMinesweeper(int width, int height, int bombCount, Tile grid[height][width], int bombs[bombCount]) {
    // randomize the bomb locations
    generateBombLocations(width * height, bombCount, bombs);
    for (int i = 0; i < bombCount; i++) {
        printf("%d ", bombs[i]);
    }
    printf("\n");

    // construct board based off the bomb locations
    memset(grid, 0, sizeof(Tile) * width * height);
    calculateMineProximity(width, height, grid, bombs, bombCount);
}

void render(SDL_Renderer *renderer, SDL_Texture *texture, int width, int height, Tile grid[height][width], int size) {
    SDL_Color lightGreen = {179, 214, 101, 255};
    SDL_Color darkGreen = {172, 208, 94, 255};
    SDL_Color lightTan = {223, 195, 163, 255};
    SDL_Color darkTan = {210, 185, 157, 255};
    // First Pass - render the tile color
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            if (grid[y][x].state == HIDDEN || grid[y][x].state == FLAGGED) {
                SDL_Color color = ((x + y) % 2 == 0) ? lightGreen : darkGreen;
                SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
                SDL_FRect tile = {x * size, y * size, size, size};
                SDL_RenderFillRect(renderer, &tile);

                if (grid[y][x].state == FLAGGED) {
                    SDL_RenderTexture(renderer, texture, NULL, &tile);
                }
            } else {
                SDL_Color color = ((x + y) % 2 == 0) ? lightTan : darkTan;
                SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
                SDL_FRect tile = {x * size, y * size, size, size};
                SDL_RenderFillRect(renderer, &tile);
            }
        }
    }
    
    SDL_Color colors[9] = {
        {255, 255, 255, 255}, // 0 - White
        {  0,   0, 255, 255}, // 1 - Blue
        {  0, 255,   0, 255}, // 2 - Green
        {255,   0,   0, 255}, // 3 - Red
        {255,   0, 255, 255}, // 4 - Purple
        {255, 165,   0, 255}, // 5 - Orange
        {0,   128, 128, 255}, // 6 - Teal
        {255, 255,   0, 255}, // 7 - Yellow
        {255, 192, 203, 255}, // 8 - Pink
    };
    // Second Pass - render the numbers
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_SetRenderScale(renderer, 4.0f, 4.0f);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            if (grid[y][x].state == REVEALED && grid[y][x].value > 0) {
                SDL_Color color = colors[grid[y][x].value];
                SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);

                char buf[2];
                buf[0] = (char)('0' + grid[y][x].value);
                buf[1] = '\0';

                SDL_RenderDebugText(renderer, ((x * size) / 4) + 2, ((y * size) / 4) + 2, buf);
            }
        }
    }
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
}

void dfs(int x, int y, int width, int height, Tile grid[height][width]) {
    // Recursive DFS approach
    grid[y][x].state = REVEALED;

    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            int nx = x + dx;
            int ny = y + dy;

            if (dy == 0 && dx == 0) continue;
            if (nx < 0 || ny < 0 || nx >= width || ny >= height) continue;
            if (grid[ny][nx].value == -1) continue;
            if (grid[ny][nx].state == REVEALED) continue;

            if (grid[ny][nx].value == 0) {
                dfs(nx, ny, width, height, grid);
            } else {
                grid[ny][nx].state = REVEALED;
            }
        }
    }
}

bool input(const SDL_MouseButtonEvent *button, int size, int width, int height, Tile grid[height][width],
            int bombCount, int bombs[bombCount], bool *firstClick) {
    int x = button->x / (size);
    int y = button->y / (size);
    printf("x=%d y=%d\n", x, y);

    if (button->button == SDL_BUTTON_LEFT) {
        // Nothing happens when you click a flagged/revealed tile
        if (grid[y][x].state == FLAGGED || grid[y][x].state == REVEALED) return true;

        // First Click Safety - ensure the first reveal is on a 0 tile that expands
        if (*firstClick) {
            do {
                initializeMinesweeper(width, height, bombCount, grid, bombs);
            } while (grid[y][x].value != 0);

            *firstClick = false;
        }

        if (grid[y][x].value < 0) return false; // game over, clicked a bomb

        if (grid[y][x].value > 0) {
            grid[y][x].state = REVEALED; // Numbered tiles only reveal themselves
            return true;
        } else if (grid[y][x].value == 0) {
            // Expand to reveal entire empty section
            dfs(x, y, width, height, grid);
            return true;
        }
    } else if (button->button == SDL_BUTTON_RIGHT) {
        if (grid[y][x].state == REVEALED) return true; // Nothing happens when you flag a revealed tile

        if (grid[y][x].state == FLAGGED) {
            grid[y][x].state = HIDDEN; // If already flagged then remove the flag
            return true;
        }

        grid[y][x].state = FLAGGED;
    }
    return true;
}

bool checkWinConditions(int width, int height, Tile grid[height][width]) {
    for (int x = 0; x < width; x++) {
        for (int y = 0; y < height; y++) {
            // All numbered tiles are revealed
            if (grid[y][x].value >= 0 && grid[y][x].state != REVEALED) {
                return false;
            }
        }
    }
    return true;
}

int main(int argc, char *argv[]) {
    printf("Hello, World!\n");

    // Select the Game Mode
    GameMode currentMode = Easy;
    if (argc == 2) {
        if (strcmp(argv[1], "Easy") == 0) {
            currentMode = Easy;
        } else if (strcmp(argv[1], "Medium") == 0) {
            currentMode = Medium;
        } else if (strcmp(argv[1], "Hard") == 0) {
            currentMode = Hard;
        }
    }

    // Create the window and the renderer
    SDL_Window *window = SDL_CreateWindow("Minesweeper", currentMode.tileWidth * currentMode.tileSize, currentMode.tileHeight * currentMode.tileSize, 0);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, NULL);

    // Create texture for the flag icon
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, SDL_LoadBMP("flag.bmp"));

    // Create the array of bombs and the grid of tiles
    int bombs[currentMode.bombCount];
    Tile grid[currentMode.tileHeight][currentMode.tileWidth];
    initializeMinesweeper(currentMode.tileWidth, currentMode.tileHeight, currentMode.bombCount, grid, bombs);
   
    bool firstClick = true;
    bool running = true;
    while (running) {

        // Handle Player Input
        SDL_Event e;
        while(SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) {
                running = false;
            } else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                running = input(&e.button, currentMode.tileSize, currentMode.tileWidth, currentMode.tileHeight, grid,
                        currentMode.bombCount, bombs, &firstClick);

                if (!running) {
                    printf("Game Over! You Lose!\n");
                }
            }
        }

        // Clear the frame buffer
        SDL_RenderClear(renderer);

        // Draw the screen
        render(renderer, texture, currentMode.tileWidth, currentMode.tileHeight, grid, currentMode.tileSize);

        // Update the screen
        SDL_RenderPresent(renderer);

        if (checkWinConditions(currentMode.tileWidth, currentMode.tileHeight, grid)) {
            printf("Congratulations! You win!\n");
            while (running) {
                while (SDL_PollEvent(&e)) {
                    if (e.type == SDL_EVENT_QUIT) {
                        running = false;
                    }
                }
            }
        }
    }

    // Cleanup
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
