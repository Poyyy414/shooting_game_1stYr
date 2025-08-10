#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_timer.h>
#include <stdio.h>
#include <SDL2/SDL_mixer.h>
#include <vector>
#include <iostream>
#include <SDL2/SDL_ttf.h>


#define WINDOW_WIDTH 1440
#define WINDOW_HEIGHT 700
#define HEALTH_BAR_WIDTH 100
#define HEALTH_BAR_HEIGHT 20
#define MAX_HEALTH 10
#define MAX_VELOCITY 5
#define ACCELERATION 1
#define BULLET_WIDTH 5
#define BULLET_HEIGHT 10

std::vector<Mix_Chunk*> sounds;
std::vector<Mix_Music*> music;

int loadMusic(const char* filename){
    Mix_Music *m = NULL;
    m = Mix_LoadMUS(filename);
    if (m == NULL){
        printf("Fail to Load Music. SDL Mixer error: %s\n", Mix_GetError());
        return -1;
    }

    music.push_back(m);
    return music.size()-1;
}
int loadSound(const char* filename){
    Mix_Chunk *m = NULL;
    m = Mix_LoadWAV(filename);
    if (m == NULL){
        printf("Fail to Load Music. SDL Mixer error: %s\n", Mix_GetError());
        return -1;
    }

    sounds.push_back(m);
    return sounds.size()-1;
}

int volume;
void setVolume(int v){
    volume = (MIX_MAX_VOLUME * v ) / 100;
    
}
int playMusic(int m){
    if(Mix_PlayingMusic() == 0){
        Mix_Volume(1, volume);
        Mix_PlayMusic(music[m], -1);

    }

    return 0;
}
int playSound(int s){

    

    Mix_Volume(-1, volume);
    Mix_PlayChannel(-1, sounds[s], 0);
    return 0;
}

int initMixer(){
    Mix_Init(MIX_INIT_MP3);
    SDL_Init(SDL_Init(SDL_INIT_AUDIO));

    if(Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048)< 0){
        printf("SDL_Mixer couldnt init. Err: %s\n", Mix_GetError());
        return -1;
    }setVolume(80);



    return 0;
}
void quitMixer(){
    for(int s =0;s<sounds.size();s++){
        Mix_FreeChunk(sounds[s]);
        sounds[s]=NULL;
    }

    for(int s =0;s<music.size();s++){
        Mix_FreeMusic(music[s]);
        music[s]=NULL;
    }

    Mix_Quit();
}

void togglePlay(){
    if(Mix_PausedMusic() == 1){
        Mix_ResumeMusic();
    } else {
        Mix_PausedMusic();
    }
}


// Function to check collision between two rectangles
int checkCollision(SDL_Rect rect1, SDL_Rect rect2) {
    // Calculate the sides of rect1
    int left1 = rect1.x;
    int right1 = rect1.x + rect1.w;
    int top1 = rect1.y;
    int bottom1 = rect1.y + rect1.h;

    // Calculate the sides of rect2
    int left2 = rect2.x;
    int right2 = rect2.x + rect2.w;
    int top2 = rect2.y;
    int bottom2 = rect2.y + rect2.h;

    // Check for no collision
    if (left1 >= right2 || right1 <= left2 || top1 >= bottom2 || bottom1 <= top2) {
        return 0; // No collision
    }

    // If there's some overlap, return collision
    return 1;
}

// Function to check if a point is inside a rectangle
int pointInRect(SDL_Point point, SDL_Rect rect) {
    return (point.x >= rect.x && point.x < rect.x + rect.w &&
            point.y >= rect.y && point.y < rect.y + rect.h);
}

// Function to check if the center of a rectangle is inside another rectangle
int centerInRect(SDL_Rect centerRect, SDL_Rect targetRect) {
    SDL_Point center = {centerRect.x + centerRect.w / 2, centerRect.y + centerRect.h / 2};
    return pointInRect(center, targetRect);
}

int main(int argc, char *argv[]) {

    // Initialize SDL and SDL Mixer
    if (SDL_Init(SDL_INIT_EVERYTHING) != 0) {
        printf("error initializing SDL: %s\n", SDL_GetError());
        return 1;
    }

    if (initMixer() != 0) {
        printf("error initializing SDL Mixer\n");
        SDL_Quit();
        return 1;
    }

    // Load sounds and music
    int explosion = loadSound("explosion.wav");
    if (explosion == -1) {
        printf("Failed to load explosion sound\n");
    }

    int engine = loadSound("engine.mp3");
    if(engine== -1){
        printf("Failed to load engine sound \n");
    }

    int game_over = loadSound("game-over.wav");
    if (game_over == -1) {
        printf("Failed to load game over sound\n");
    }

    int bullet = loadSound("bullet.wav");
    if(bullet == -1){
        printf("Failed to load bullet sound\n");
    }

    int bullet_hit = loadSound("bullet_hit.mp3");
    if(bullet_hit == -1){
        printf("Failed to laod bullet hit sound \n");
    }

    int bgMusic = loadMusic("BGMusic.mp3");
    if (bgMusic == -1) {
        printf("Failed to load background music\n");
    }

          // Create a window
    SDL_Window* win = SDL_CreateWindow("Matcha Mayhem",
                                       SDL_WINDOWPOS_CENTERED,
                                       SDL_WINDOWPOS_CENTERED,
                                       1440, 700, 0);
    if (!win) {
        printf("error creating window: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    // Create a renderer
    Uint32 render_flags = SDL_RENDERER_ACCELERATED;
    SDL_Renderer* rend = SDL_CreateRenderer(win, -1, render_flags);
    if (!rend) {
        printf("error creating renderer: %s\n", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
        // Clear screen
        SDL_RenderClear(rend);

        int font_size = 24;

        // Initialize SDL_ttf
if (TTF_Init() == -1) {
    printf("error initializing SDL_ttf: %s\n", TTF_GetError());
    SDL_DestroyRenderer(rend);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 1;
}


        TTF_Font* font = TTF_OpenFont("pixel.ttf", font_size);
        if (!font) {
            printf("Failed to load font: %s\n", TTF_GetError());
            // Handle error
        }

         // Load player 1 texture
    SDL_Surface* player1Surface = IMG_Load("tank1.png");
    if (!player1Surface) {
        printf("error loading player 1 image: %s\n", IMG_GetError());
        SDL_DestroyRenderer(rend);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    SDL_Texture* tex1 = SDL_CreateTextureFromSurface(rend, player1Surface);
    SDL_FreeSurface(player1Surface);
    if (!tex1) {
        printf("error creating player 1 texture: %s\n", SDL_GetError());
        SDL_DestroyRenderer(rend);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

    // Load player 2 texture
    SDL_Surface* player2Surface = IMG_Load("tank2.png");
    if (!player2Surface) {
        printf("error loading player 2 image: %s\n", IMG_GetError());
        SDL_DestroyRenderer(rend);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    SDL_Texture* tex2 = SDL_CreateTextureFromSurface(rend, player2Surface);
    SDL_FreeSurface(player2Surface);
    if (!tex2) {
        printf("error creating player 2 texture: %s\n", SDL_GetError());
        SDL_DestroyRenderer(rend);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

    SDL_Surface* backgroundSurface = IMG_Load("BGgrass.png");

        if (!backgroundSurface) {
    printf("error loading background image: %s\n", IMG_GetError());
    SDL_DestroyRenderer(rend);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 1;

    }

    SDL_Texture* backgroundTexture = SDL_CreateTextureFromSurface(rend, backgroundSurface);
    SDL_FreeSurface(backgroundSurface);
    if (!backgroundTexture) {
        printf("error creating background texture: %s\n", SDL_GetError());
        SDL_DestroyRenderer(rend);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }



    // Load bullet image
    SDL_Surface* bulletSurface = IMG_Load("bullet.png");
    if (!bulletSurface) {
        printf("error loading bullet image: %s\n", IMG_GetError());
        SDL_DestroyRenderer(rend);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    SDL_Texture* bulletTexture = SDL_CreateTextureFromSurface(rend, bulletSurface);
    SDL_FreeSurface(bulletSurface);
    if (!bulletTexture) {
        printf("error creating bullet texture: %s\n", SDL_GetError());
        SDL_DestroyRenderer(rend);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

        // Load wall texture
    SDL_Surface* wallSurface = IMG_Load("wall.png");
    if (!wallSurface) {
        printf("error loading wall image: %s\n", IMG_GetError());
        SDL_DestroyRenderer(rend);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    SDL_Texture* wallTexture = SDL_CreateTextureFromSurface(rend, wallSurface);
    SDL_FreeSurface(wallSurface);
    if (!wallTexture) {
        printf("error creating wall texture: %s\n", SDL_GetError());
        SDL_DestroyRenderer(rend);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

    // Load the texture for the new wall
    SDL_Surface* centerWallSurface = IMG_Load("wall.png");
    if (!centerWallSurface) {
        printf("error loading center wall image: %s\n", IMG_GetError());
        SDL_DestroyRenderer(rend);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    SDL_Texture* centerWallTexture = SDL_CreateTextureFromSurface(rend, centerWallSurface);
    SDL_FreeSurface(centerWallSurface);
    if (!centerWallTexture) {
        printf("error creating center wall texture: %s\n", SDL_GetError());
        SDL_DestroyRenderer(rend);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

    // Load water texture
    SDL_Surface* waterSurface = IMG_Load("water.png");
    if (!waterSurface) {
        printf("error loading water image: %s\n", IMG_GetError());
        SDL_DestroyRenderer(rend);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    SDL_Texture* waterTexture = SDL_CreateTextureFromSurface(rend, waterSurface);
    SDL_FreeSurface(waterSurface);
    if (!waterTexture) {
        printf("error creating water texture: %s\n", SDL_GetError());
        SDL_DestroyRenderer(rend);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

    // Load water textures for additional areas
        SDL_Surface* waterSurface2 = IMG_Load("water.png");
        SDL_Surface* waterSurface3 = IMG_Load("water.png");

        // Check if loading was successful
        if (!waterSurface2 || !waterSurface3) {
            printf("error loading water image: %s\n", IMG_GetError());
            SDL_DestroyRenderer(rend);
            SDL_DestroyWindow(win);
            SDL_Quit();
            return 1;
        }

        // Create textures from surfaces
        SDL_Texture* waterTexture2 = SDL_CreateTextureFromSurface(rend, waterSurface2);
        SDL_Texture* waterTexture3 = SDL_CreateTextureFromSurface(rend, waterSurface3);

        // Free surfaces
        SDL_FreeSurface(waterSurface2);
        SDL_FreeSurface(waterSurface3);

        // Check if texture creation was successful
        if (!waterTexture2 || !waterTexture3) {
            printf("error creating water texture: %s\n", SDL_GetError());
            SDL_DestroyRenderer(rend);
            SDL_DestroyWindow(win);
            SDL_Quit();
            return 1;
        }

    // Set initial object position for player 1
    SDL_Rect dest1;
    SDL_QueryTexture(tex1, NULL, NULL, &dest1.w, &dest1.h);
    dest1.w /= 2;
    dest1.h /= 2;
    dest1.x = (WINDOW_WIDTH - dest1.w) / 2;
    dest1.y = WINDOW_HEIGHT - dest1.h - 5; // Adjust the buffer value as needed

    // Set initial object position for player 2
    SDL_Rect dest2;
    SDL_QueryTexture(tex2, NULL, NULL, &dest2.w, &dest2.h);
    dest2.w /= 2;
    dest2.h /= 2;
    dest2.x = (WINDOW_WIDTH - dest2.w) / 2;
    dest2.y = 100 - dest2.h - 5;

    // Menu loop
    bool inMenu = true;
    SDL_Event menuEvent;
    while (inMenu) {

   

        // Display menu text
        SDL_Color textColor = {255, 255, 255, 255}; // White color
        SDL_Surface* textSurface = TTF_RenderText_Solid(font, "Press Enter to Start", textColor);
        SDL_Texture* textTexture = SDL_CreateTextureFromSurface(rend, textSurface);
        SDL_Rect textRect;
        textRect.x = (WINDOW_WIDTH - textSurface->w) / 2;
        textRect.y = (WINDOW_HEIGHT - textSurface->h) / 2;
        textRect.w = textSurface->w;
        textRect.h = textSurface->h;
        SDL_RenderCopy(rend, textTexture, NULL, &textRect);
        SDL_FreeSurface(textSurface);
        SDL_DestroyTexture(textTexture);
        SDL_RenderPresent(rend);

        // Check for events
        while (SDL_PollEvent(&menuEvent)) {
            if (menuEvent.type == SDL_QUIT) {
                inMenu = false;
                break;
            }
            else if (menuEvent.type == SDL_KEYDOWN && menuEvent.key.keysym.sym == SDLK_RETURN) {
                inMenu = false;
                break;
            }
        }

        // Delay for smoother menu display
        SDL_Delay(1000 / 60);
    }

    // Main game loop
    bool quit = false;
    while (!quit) {
        // Existing game loop code...

        // Play background music
    playMusic(bgMusic);

    
    // Initialize SDL
    if (SDL_Init(SDL_INIT_EVERYTHING) != 0) {
        printf("error initializing SDL: %s\n", SDL_GetError());
        return 1;
    }



    // Define a new SDL_Rect for the center wall
    SDL_Rect centerWall;
    centerWall.w = 200; // Adjust width as needed
    centerWall.h = 50; // Adjust height as needed
    centerWall.x = (WINDOW_WIDTH - centerWall.w) / 2;
    centerWall.y = (WINDOW_HEIGHT - centerWall.h) / 2;

    // Create obstacle
    SDL_Rect obstacle;
    obstacle.w = 300;
    obstacle.h = 70;
    obstacle.x = 950;
    obstacle.y = 200;

    SDL_Rect waterRect;
    waterRect.w = 200;
    waterRect.h = 100; // Adjust height as needed
    waterRect.x = -50;
    waterRect.y = 100;

    // Define rectangles for additional water areas
        SDL_Rect waterRect2;
        SDL_Rect waterRect3;

        // Set sizes and positions
        waterRect2.w = 200; // Adjust width as needed
        waterRect2.h = 100; // Adjust height as needed
        waterRect2.x = 200; // Adjust X position as needed
        waterRect2.y = 400;

        waterRect3.w = 200; // Adjust width as needed
        waterRect3.h = 100; // Adjust height as needed
        waterRect3.x = 1040; // Adjust X position as needed
        waterRect3.y = 450;



    // Variables for bullet
    SDL_Rect bullet1Rect = {0, 0, BULLET_WIDTH, BULLET_HEIGHT};
    SDL_Rect bullet2Rect = {0, 0, BULLET_WIDTH, BULLET_HEIGHT};
    int bullet_speed = 30;
    int bullet1_exists = 0;
    int bullet2_exists = 0;

    // Health variables
    int health1 = MAX_HEALTH;
    int health2 = MAX_HEALTH;

    // Velocity variables
    int vel1_x = 0;
    int vel1_y = 0;
    int vel2_x = 0;
    int vel2_y = 0;

    // Main loop
    int close = 0;
    int speed = 300;

      


    while (!close) {

        
        // Skip updating player movement and shooting if health is zero
        if (health1 <= 0) {
            vel1_x = 0;
            vel1_y = 0;
        }
        if (health2 <= 0) {
            vel2_x = 0;
            vel2_y = 0;
        }

        // Event handling
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                close = 1;
            }
            else if (event.type == SDL_KEYDOWN) {
                if (health1 > 0) { // Check if player 1 is still alive
                    switch (event.key.keysym.sym) {
                        case SDLK_w:
                            playSound(engine);
                            vel1_y = -MAX_VELOCITY;
                            break;
                        case SDLK_a:
                        playSound(engine);
                            vel1_x = -MAX_VELOCITY;
                            break;
                        case SDLK_s:
                        playSound(engine);
                            vel1_y = MAX_VELOCITY;
                            break;
                        case SDLK_d:
                        playSound(engine);
                            vel1_x = MAX_VELOCITY;
                            break;
                        case SDLK_SPACE:

                            playSound(bullet);
                            if (!bullet1_exists) {
                                bullet1Rect.x = dest1.x + dest1.w / 2 - bullet1Rect.w / 2;
                                bullet1Rect.y = dest1.y;
                                bullet1_exists = 1;
                            }
                            break;
                        default:
                            break;
                    }
                }
                if (health2 > 0) { // Check if player 2 is still alive
                    switch (event.key.keysym.sym) {
                        case SDLK_UP:
                        playSound(engine);
                            vel2_y = -MAX_VELOCITY;
                            break;
                        case SDLK_LEFT:
                        playSound(engine);
                            vel2_x = -MAX_VELOCITY;
                            break;
                        case SDLK_DOWN:
                        playSound(engine);
                            vel2_y = MAX_VELOCITY;
                            break;
                        case SDLK_RIGHT:
                        playSound(engine);
                            vel2_x = MAX_VELOCITY;
                            break;
                        // case SDLK_KP_0:
                        case SDLK_0:
                        playSound(bullet);
                            if (!bullet2_exists) {
                                bullet2Rect.x = dest2.x + dest2.w / 2 - bullet2Rect.w / 2;
                                bullet2Rect.y = dest2.y;
                                bullet2_exists = 1;
                            }
                            break;
                        default:
                            break;
                    }
                }
            }
            else if (event.type == SDL_KEYUP) {
                if (health1 > 0) { // Check if player 1 is still alive
                    switch (event.key.keysym.sym) {
                        case SDLK_w:
                        case SDLK_s:
                            vel1_y = 0;
                            break;
                        case SDLK_a:
                        case SDLK_d:
                            vel1_x = 0;
                            break;
                        default:
                            break;
                    }
                }
                if (health2 > 0) { // Check if player 2 is still alive
                    switch (event.key.keysym.sym) {
                        case SDLK_UP:
                        case SDLK_DOWN:
                            vel2_y = 0;
                            break;
                        case SDLK_LEFT:
                        case SDLK_RIGHT:
                            vel2_x = 0;
                            break;
                        default:
                            break;
                    }
                }
            }
        }

        // Update player positions based on velocity and keep them within window boundaries
        if (dest1.x + vel1_x >= 0 && dest1.x + vel1_x <= WINDOW_WIDTH - dest1.w) {
            dest1.x += vel1_x;
        }
        if (dest1.y + vel1_y >= 0 && dest1.y + vel1_y <= WINDOW_HEIGHT - dest1.h) {
            dest1.y += vel1_y;
        }

        if (dest2.x + vel2_x >= 0 && dest2.x + vel2_x <= WINDOW_WIDTH - dest2.w) {
            dest2.x += vel2_x;
        }
        if (dest2.y + vel2_y >= 0 && dest2.y + vel2_y <= WINDOW_HEIGHT - dest2.h) {
            dest2.y += vel2_y;
        }

        // Update bullet positions
        if (bullet1_exists) {
            bullet1Rect.y -= bullet_speed;
            // Check collision with window boundary
            if (bullet1Rect.y <= 0) {
                bullet1_exists = 0;
            }
            // Check collision with obstacle
            if (checkCollision(bullet1Rect, obstacle)) {
                bullet1_exists = 0;
            }
            // Check collision with player 2
            if (bullet1_exists && checkCollision(bullet1Rect, dest2)) {
                playSound(bullet_hit);
                bullet1_exists = 0;
                health2 -= 1;
            }
        }
        if (bullet2_exists) {
            bullet2Rect.y += bullet_speed;
            // Check collision with window boundary
            if (bullet2Rect.y >= WINDOW_HEIGHT) {
                bullet2_exists = 0;
            }
            // Check collision with obstacle
            if (checkCollision(bullet2Rect, obstacle)) {
                bullet2_exists = 0;
            }
            // Check collision with player 1
            if (bullet2_exists && checkCollision(bullet2Rect, dest1)) {
                
                bullet2_exists = 0;
                health1 -= 1;
            }
        }

        // Check collision between players and center wall
        if (checkCollision(dest1, centerWall)) {
            // If player 1 collides with center wall, reset its position
            dest1.x -= vel1_x;
            dest1.y -= vel1_y;
        }
        if (checkCollision(dest2, centerWall)) {
            // If player 2 collides with center wall, reset its position
            dest2.x -= vel2_x;
            dest2.y -= vel2_y;
        }


        // Check collision between players and obstacle
        if (checkCollision(dest1, obstacle)) {
            // If player 1 collides with obstacle, reset its position
            dest1.x -= vel1_x;
            dest1.y -= vel1_y;
        }
        if (checkCollision(dest2, obstacle)) {
            // If player 2 collides with obstacle, reset its position
            dest2.x -= vel2_x;
            dest2.y -= vel2_y;
        }

        
         // Check collision between players and bullets
        if (bullet1_exists && checkCollision(bullet1Rect, dest2)) {
            playSound(bullet_hit);
            bullet1_exists = 0;
            health2 -= 1;
        }
        if (bullet2_exists && checkCollision(bullet2Rect, dest1)) {
            playSound(bullet_hit);
            bullet2_exists = 0;
            health1 -= 1;
        }

        // Check collision between bullets and center wall
        if (bullet1_exists && checkCollision(bullet1Rect, centerWall)) {
            bullet1_exists = 0;
        }
        if (bullet2_exists && checkCollision(bullet2Rect, centerWall)) {
            bullet2_exists = 0;
        }

        // Check collision between players and water
        if (checkCollision(dest1, waterRect)) {
            // If player 1 collides with water, reset its position
            dest1.x -= vel1_x;
            dest1.y -= vel1_y;
        }
        if (checkCollision(dest2, waterRect)) {
            // If player 2 collides with water, reset its position
            dest2.x -= vel2_x;
            dest2.y -= vel2_y;
        }

        // Check collision between players and additional water areas
        if (checkCollision(dest1, waterRect2)) {
            dest1.x -= vel1_x;
            dest1.y -= vel1_y;
        }
        if (checkCollision(dest1, waterRect3)) {
            dest1.x -= vel1_x;
            dest1.y -= vel1_y;
        }
        if (checkCollision(dest2, waterRect2)) {
            dest2.x -= vel2_x;
            dest2.y -= vel2_y;
        }
        if (checkCollision(dest2, waterRect3)) {
            dest2.x -= vel2_x;
            dest2.y -= vel2_y;
        }
      
        // Clear screen with background image
        SDL_RenderCopy(rend, backgroundTexture, NULL, NULL);
        SDL_RenderCopy(rend, centerWallTexture, NULL, &centerWall);
        SDL_RenderCopy(rend, waterTexture, NULL, &waterRect);
        SDL_RenderCopy(rend, waterTexture2, NULL, &waterRect2);
        SDL_RenderCopy(rend, waterTexture3, NULL, &waterRect3);
        SDL_RenderCopy(rend, wallTexture, NULL, &obstacle);
        SDL_RenderPresent(rend);
    

        // Clear screen
        //SDL_SetRenderDrawColor(rend, 247, 223, 160, 0.85);
        //SDL_RenderClear(rend);

        // Draw rectangle
        // SDL_SetRenderDrawColor(rend, 105, 60, 0, 0.8);
        // SDL_RenderFillRect(rend, &obstacle);

        SDL_RendererFlip flip = SDL_FLIP_VERTICAL; // Define flip mode
        // Draw objects
        SDL_RenderCopyEx(rend, tex1, NULL, &dest1, 0, NULL, flip); 
        SDL_RenderCopyEx(rend, tex2, NULL, &dest2, 0, NULL, SDL_FLIP_NONE);

        // Draw bullets
        if (bullet1_exists) {
            SDL_RenderCopy(rend, bulletTexture, NULL, &bullet1Rect);
        }
        if (bullet2_exists) {
            SDL_RenderCopy(rend, bulletTexture, NULL, &bullet2Rect);
        }

        // Draw health bars
        SDL_Rect healthBar1 = {20, 20, HEALTH_BAR_WIDTH * health1 / MAX_HEALTH, HEALTH_BAR_HEIGHT};
        SDL_Rect healthBar2 = {WINDOW_WIDTH - 20 - HEALTH_BAR_WIDTH * health2 / MAX_HEALTH, 20, HEALTH_BAR_WIDTH * health2 / MAX_HEALTH, HEALTH_BAR_HEIGHT};
        SDL_SetRenderDrawColor(rend, 0, 0, 255, 255); // Blue for player 1 health bar
        SDL_RenderFillRect(rend, &healthBar1);
        SDL_SetRenderDrawColor(rend, 255, 0, 0, 255); // Red for player 2 health bar
        SDL_RenderFillRect(rend, &healthBar2);

        // Render
        SDL_RenderPresent(rend);

        // Delay for 60 fps
        SDL_Delay(1000 / 60);

       

        // Check for game over
        if (health1 <= 0 || health2 <= 0) {
            
            // Display winner
           
            SDL_Texture* winnerTexture;
            if (health1 > 0) {
                playSound(explosion);
                
                winnerTexture = SDL_CreateTextureFromSurface(rend, IMG_Load("p1win.png"));
                playSound(game_over);
            } else {
                 playSound(explosion);
                
                winnerTexture = SDL_CreateTextureFromSurface(rend, IMG_Load("p2win.png"));
                playSound(game_over);
            }
            SDL_Rect winnerRect = {0, 0, WINDOW_WIDTH, WINDOW_HEIGHT};
            SDL_RenderCopy(rend, winnerTexture, NULL, &winnerRect);
            SDL_RenderPresent(rend);
             // Pause for 3 seconds before closing

            // Wait for user input
    bool inputProcessed = false;
    while (!inputProcessed) {
        SDL_Event inputEvent;
        if (SDL_PollEvent(&inputEvent)) {
            if (inputEvent.type == SDL_KEYDOWN) {
                if (inputEvent.key.keysym.sym == SDLK_RETURN) {
                    // Restart the game
                    SDL_DestroyTexture(winnerTexture);
                    close = 0;
                    health1 = MAX_HEALTH;
                    health2 = MAX_HEALTH;
                    vel1_x = 0;
                    vel1_y = 0;
                    vel2_x = 0;
                    vel2_y = 0;
                    bullet1_exists = 0;
                    bullet2_exists = 0;
                    // dest1.w /= 2;
                    // dest1.h /= 2;
                    dest1.x = (WINDOW_WIDTH - dest1.w) / 2;
                     dest1.y = WINDOW_HEIGHT - dest1.h - 5; 

                    // dest2.w /= 2;
                    // dest2.h /= 2;
                    dest2.x = (WINDOW_WIDTH - dest2.w) / 2;
                    dest2.y = 100 - dest2.h - 5;
                    inputProcessed = true;
                } else if (inputEvent.key.keysym.sym == SDLK_ESCAPE) {
                    // Close the window
                    quit = true;
                    close = 1;
                    inputProcessed = true;

                    // Cleanup
                    SDL_DestroyTexture(winnerTexture);
                    SDL_DestroyTexture(backgroundTexture);
                    SDL_DestroyTexture(wallTexture);
                    SDL_DestroyTexture(tex1);
                    SDL_DestroyTexture(tex2);
                    SDL_DestroyTexture(bulletTexture);
                    SDL_DestroyRenderer(rend);
                    SDL_DestroyWindow(win);
                    SDL_Quit();
                    quitMixer();
                }
            }
        }
    }
            
            break;
        }
    }


    
    
   
    }

    
    return 0;
}