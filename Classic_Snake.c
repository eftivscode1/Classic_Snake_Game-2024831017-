
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_mixer.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>
#define FPS 10
int fps = FPS;      
Uint32 delay;    
TTF_Font *titleFont;
TTF_Font *menuFont; 
#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600
#define CELL_SIZE 20
#define GRID_WIDTH (WINDOW_WIDTH / CELL_SIZE)
#define GRID_HEIGHT (WINDOW_HEIGHT / CELL_SIZE)
#define MAX_SNAKE_LENGTH 1000

typedef struct { int x; int y; } Point;

typedef enum { UP, DOWN, LEFT, RIGHT } Direction;

typedef struct {
    Point body[MAX_SNAKE_LENGTH];
    int length;
    Direction dir;
} Snake;

typedef struct {
    Point position;
} Food;

SDL_Window *window = NULL;
SDL_Renderer *renderer = NULL;
TTF_Font *font = NULL;

/* ---------- AUDIO ---------- */
Mix_Chunk *snd_move = NULL;
Mix_Chunk *snd_food = NULL;
Mix_Chunk *snd_gameover = NULL;
Mix_Chunk *snd_start = NULL;

/* ---------- GAME STATE ---------- */
Snake snake;
Food food;

bool running = true;
bool gameOver = false;
bool showMenu = true;

int score = 0;

/* ---------- PREVDIR---------- */
Direction prevDir;

/* ---------- AUDIO SYSTEM ---------- */
void playSound(int type)//can use enum here
{
    switch(type)
    {
        case 0: Mix_PlayChannel(-1, snd_move, 0); break;
        case 1: Mix_PlayChannel(-1, snd_food, 0); break;
        case 2: Mix_PlayChannel(-1, snd_gameover, 0); break;
        case 3: Mix_PlayChannel(-1, snd_start, 0); break;
    }
}

/* ---------- TEXT ---------- */
void drawText(const char *text, int x, int y, SDL_Color color,TTF_Font *useFont)
{
    SDL_Surface *surface = TTF_RenderText_Solid(useFont, text, color);
    if (!surface) return;

    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_Rect rect = {x, y, surface->w, surface->h};

    SDL_RenderCopy(renderer, texture, NULL, &rect);

    SDL_FreeSurface(surface);
    SDL_DestroyTexture(texture);
}

/* ---------- FOOD ---------- */
bool isFoodOnSnake(int x, int y)
{
    for(int i = 0; i < snake.length; i++)
        if(snake.body[i].x == x && snake.body[i].y == y)
            return true;
    return false;
}

void generateFood()
{
    int x, y;
    do {
        x = rand() % GRID_WIDTH;
        y = rand() % GRID_HEIGHT;
    } while(isFoodOnSnake(x, y));

    food.position.x = x;
    food.position.y = y;
}

/* ---------- INIT ---------- */
void initSnake()
{
    snake.length = 3;

    snake.body[0].x = 10; snake.body[0].y = 10;
    snake.body[1].x = 9;  snake.body[1].y = 10;
    snake.body[2].x = 8;  snake.body[2].y = 10;

    snake.dir = RIGHT;
    prevDir = RIGHT;
}

/* ---------- MOVE ---------- */
void moveSnake()
{
    Point newHead = snake.body[0];

    switch(snake.dir)
    {
        case UP: newHead.y--; break;
        case DOWN: newHead.y++; break;
        case LEFT: newHead.x--; break;
        case RIGHT: newHead.x++; break;
    }

    if(newHead.x < 0 || newHead.x >= GRID_WIDTH ||
       newHead.y < 0 || newHead.y >= GRID_HEIGHT)
    {
        gameOver = true;
        playSound(2);
        return;
    }

    for(int i = 0; i < snake.length; i++)
    {
        if(newHead.x == snake.body[i].x &&
           newHead.y == snake.body[i].y)
        {
            gameOver = true;
            playSound(2);
            return;
        }
    }

    for(int i = snake.length; i > 0; i--)
        snake.body[i] = snake.body[i - 1];

    snake.body[0] = newHead;

    if(newHead.x == food.position.x &&
       newHead.y == food.position.y)
    {
        snake.length++;
        score += 10;
        // Increase speed every 30 points
fps = FPS + (score / 5);

if(fps > 20)
    fps = 20;

delay = 1000 / fps;

        generateFood();
        playSound(1);
    }
}

/* ---------- INPUT  ---------- */
void handleInput()
{
    SDL_Event event;

    while(SDL_PollEvent(&event))
    {
        if(event.type == SDL_QUIT)
            running = false;

        if(event.type == SDL_KEYDOWN)
        {
            SDL_Keycode key = event.key.keysym.sym;

            if(showMenu)
            {
                if(key == SDLK_RETURN)
                {
                    showMenu = false;
                    gameOver = false;
                    score = 0;
                    initSnake();
                    generateFood();
                    playSound(3);
                }
            }
            else if(!gameOver)
            {
                if(key == SDLK_UP && snake.dir != DOWN)
                {
                    snake.dir = UP;
                }
                else if(key == SDLK_DOWN && snake.dir != UP)
                {
                    snake.dir = DOWN;
                }
                else if(key == SDLK_LEFT && snake.dir != RIGHT)
                {
                    snake.dir = LEFT;
                }
                else if(key == SDLK_RIGHT && snake.dir != LEFT)
                {
                    snake.dir = RIGHT;
                }

                /* play move sound ONLY when direction changes */
                if(snake.dir != prevDir)
                {
                    playSound(0);
                    prevDir = snake.dir;
                }
            }
            else
            {
                if(key == SDLK_r)
                {
                    gameOver = false;
                    score = 0;
                    initSnake();
                    generateFood();
                                 fps = FPS;
                                delay = 1000 / fps;
                }
            }
        }
    }
}

/* ---------- UPDATE ---------- */
void update()   
{
    if(!showMenu && !gameOver)
        moveSnake();
}

/* ---------- RENDER ---------- */
void drawGrid()
{
    SDL_SetRenderDrawColor(renderer, 40, 40, 40, 255);

    for(int x = 0; x < WINDOW_WIDTH; x += CELL_SIZE)
        SDL_RenderDrawLine(renderer, x, 0, x, WINDOW_HEIGHT);

    for(int y = 0; y < WINDOW_HEIGHT; y += CELL_SIZE)
        SDL_RenderDrawLine(renderer, 0, y, WINDOW_WIDTH, y);
}

void renderSnake()
{
    for(int i = 0; i < snake.length; i++)
    {
        SDL_Rect r = {
            snake.body[i].x * CELL_SIZE,
            snake.body[i].y * CELL_SIZE,
            CELL_SIZE,
            CELL_SIZE
        };

        if(i == 0)
            SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
        else
            SDL_SetRenderDrawColor(renderer, 0, 180, 0, 255);

        SDL_RenderFillRect(renderer, &r);
    }
}

void renderFood()
{
    SDL_Rect r = {
        food.position.x * CELL_SIZE,
        food.position.y * CELL_SIZE,
        CELL_SIZE,
        CELL_SIZE
    };

    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
    SDL_RenderFillRect(renderer, &r);
}

void renderMenu()
{
    SDL_Color white = {255,255,255,255};
   
    drawText("CLASSIC SNAKE", 100, 250, white,titleFont);
    drawText("Press ENTER to Start", 180, 400, white,menuFont);
}

void renderGameOver()
{
 SDL_Rect panel = {
    WINDOW_WIDTH/2 - 371,
    WINDOW_HEIGHT/2 - 161,
    742,
    322
};

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderFillRect(renderer, &panel);

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderDrawRect(renderer, &panel);

    SDL_Color black = {0,0,0,255};

    char buf[64];
    sprintf(buf, "Score: %d", score);

    drawText("GAME OVER", 150, 250, black,titleFont);
    drawText(buf, 250, 310, black,menuFont);
    drawText("Press R To restart", 200, 370, black,menuFont);
}

void render()
{
    SDL_SetRenderDrawColor(renderer, 20, 20, 20, 255);
    SDL_RenderClear(renderer);

    if(showMenu)
        renderMenu();
    else
    {
        drawGrid();
        renderSnake();
        renderFood();

        char buf[64];
        sprintf(buf, "Score: %d", score);
        SDL_Color white = {255,255,255,255};
        drawText(buf, 10, 10, white,font);

        if(gameOver)
            renderGameOver();
    }

    SDL_RenderPresent(renderer);
}

/* ---------- INIT SDL ---------- */
bool initSDL()
{
    if(SDL_Init(SDL_INIT_VIDEO) < 0) return false;
    if(TTF_Init() == -1) return false;

    if(Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0)
        return false;

        window = SDL_CreateWindow("Snake",
                                SDL_WINDOWPOS_CENTERED,
                                SDL_WINDOWPOS_CENTERED,
                                WINDOW_WIDTH,
                                WINDOW_HEIGHT,
                                0);

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
font = TTF_OpenFont("baklava.ttf", 24);

titleFont = TTF_OpenFont("baklava.ttf", 50);
menuFont = TTF_OpenFont("baklava.ttf", 24);
    snd_move = Mix_LoadWAV("move.wav");
    snd_food = Mix_LoadWAV("food.wav");
    snd_gameover = Mix_LoadWAV("gameover.wav");
    snd_start = Mix_LoadWAV("start.wav");

    return window && renderer && font;
}

/* ---------- CLEANUP ---------- */
void cleanup()
{
    Mix_FreeChunk(snd_move);
    Mix_FreeChunk(snd_food);
    Mix_FreeChunk(snd_gameover);
    Mix_FreeChunk(snd_start);

    Mix_CloseAudio();

    // TTF_CloseFont(font);
      TTF_CloseFont(titleFont);
        TTF_CloseFont(menuFont);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    TTF_Quit();
    SDL_Quit();
}

/* ---------- MAIN ---------- */
int main(int argc, char *argv[])
{
        srand(time(NULL));

    if(!initSDL())
        return 1;

        delay = 1000 / FPS;

    while(running)
    {
        Uint32 start = SDL_GetTicks();

        handleInput();
        update();
        render();

            Uint32 frame = SDL_GetTicks() - start;
            if(frame < delay)
                SDL_Delay(delay - frame);
        }

    cleanup();
    return 0;
}
