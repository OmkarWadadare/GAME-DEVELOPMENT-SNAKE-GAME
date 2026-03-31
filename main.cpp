#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#include <iostream>
#include <deque>
#include <ctime>

const int WIDTH = 800;
const int HEIGHT = 600;
const int CELL = 20;

enum Direction { UP, DOWN, LEFT, RIGHT };

struct Point {
    int x, y;
};

class SnakeGame {
private:
    SDL_Window* window;
    SDL_Renderer* renderer;

    std::deque<Point> snake;
    Point food;

    Direction dir;
    bool running;
    bool gameOver;

    int score;
    int speed; // milliseconds delay

    Mix_Chunk* eatSound;
    Mix_Chunk* gameOverSound;

public:
    SnakeGame() {
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
            std::cout << "SDL Init Failed: " << SDL_GetError() << std::endl;
            exit(1);
        }

        if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
            std::cout << "Mixer Init Failed: " << Mix_GetError() << std::endl;
        }

        window = SDL_CreateWindow("Snake SDL",
            SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED,
            WIDTH, HEIGHT, 0);

        if (!window) {
            std::cout << "Window Failed: " << SDL_GetError() << std::endl;
            exit(1);
    }

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    if (!renderer) {
        std::cout << "Renderer Failed: " << SDL_GetError() << std::endl;
        exit(1);
    }

    eatSound = Mix_LoadWAV("eat.mp3");
    gameOverSound = Mix_LoadWAV("gameover.mp3");

    if (!eatSound) std::cout << "Eat sound failed\n";
    if (!gameOverSound) std::cout << "Game over sound failed\n";

    reset();
}
    ~SnakeGame() {
        Mix_FreeChunk(eatSound);
        Mix_FreeChunk(gameOverSound);
        Mix_CloseAudio();

        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
    }

    void reset() {
        snake.clear();
        snake.push_back({WIDTH / 2, HEIGHT / 2});

        dir = RIGHT;
        running = true;
        gameOver = false;
        score = 0;
        speed = 120;

        spawnFood();
    }

    void spawnFood() {
        food.x = (rand() % (WIDTH / CELL)) * CELL;
        food.y = (rand() % (HEIGHT / CELL)) * CELL;
    }

    void handleEvents() {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;

            if (e.type == SDL_KEYDOWN) {
                switch (e.key.keysym.sym) {
                    case SDLK_UP:    if (dir != DOWN) dir = UP; break;
                    case SDLK_DOWN:  if (dir != UP) dir = DOWN; break;
                    case SDLK_LEFT:  if (dir != RIGHT) dir = LEFT; break;
                    case SDLK_RIGHT: if (dir != LEFT) dir = RIGHT; break;

                    case SDLK_r:
                        if (gameOver) reset();
                        break;
                }
            }
        }
    }

    void update() {
        if (gameOver) return;

        Point head = snake.front();

        switch (dir) {
            case UP:    head.y -= CELL; break;
            case DOWN:  head.y += CELL; break;
            case LEFT:  head.x -= CELL; break;
            case RIGHT: head.x += CELL; break;
        }

        // Collision with wall
        if (head.x < 0 || head.y < 0 || head.x >= WIDTH || head.y >= HEIGHT) {
            Mix_PlayChannel(-1, gameOverSound, 0);
            gameOver = true;
            return;
        }

        // Self collision
        for (auto &s : snake) {
            if (head.x == s.x && head.y == s.y) {
                Mix_PlayChannel(-1, gameOverSound, 0);
                gameOver = true;
                return;
            }
        }

        snake.push_front(head);

        // Eat food
        if (head.x == food.x && head.y == food.y) {
            Mix_PlayChannel(-1, eatSound, 0);
            score++;

            // Increase difficulty
            if (speed > 40) speed -= 1;

            spawnFood();
        } else {
            snake.pop_back();
        }
    }

    void render() {
        // Background
        SDL_SetRenderDrawColor(renderer, 15, 15, 25, 255);
        SDL_RenderClear(renderer);

        // Draw snake
        for (size_t i = 0; i < snake.size(); i++) {
            if (i == 0)
                SDL_SetRenderDrawColor(renderer, 0, 255, 100, 255);
            else
                SDL_SetRenderDrawColor(renderer, 0, 180, 80, 255);

            SDL_Rect rect = {snake[i].x, snake[i].y, CELL, CELL};
            SDL_RenderFillRect(renderer, &rect);
        }

        // Draw food
        SDL_SetRenderDrawColor(renderer, 255, 70, 70, 255);
        SDL_Rect foodRect = {food.x, food.y, CELL, CELL};
        SDL_RenderFillRect(renderer, &foodRect);

        SDL_RenderPresent(renderer);
    }

    void run() {
        while (running) {
            handleEvents();
            update();
            render();
            SDL_Delay(speed);
        }
    }
};

int main() {
    std::cout << "Starting game...\n";
    srand(time(0));
    SnakeGame game;
    game.run();
    return 0;
}