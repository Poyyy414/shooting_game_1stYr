#include <iostream>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_mixer.h>  
#include <SDL2/SDL_ttf.h>
#include <vector>
#include <cmath>
#include <algorithm>

#include "mainmenu.hpp"

const int WINDOW_WIDTH = 1000;
const int WINDOW_HEIGHT = 1000;

struct Projectile {
    SDL_Rect rect;
    double dx;
    double dy;
    double speed;
    bool isActive;
};


// Function to calculate velocity components based on angle
void calculateVelocity(double angle, double& dx, double& dy, double speed) {
    dx = speed * cos(angle * M_PI / 180.0);
    dy = -speed * sin(angle * M_PI / 180.0);
}

int main(int argc, char* argv[]) {
    if (SDL_Init(SDL_INIT_EVERYTHING) != 0) {
        SDL_Log("Unable to initialize SDL: %s", SDL_GetError());
        return 1;
    }
    if(TTF_Init() != 0){
        SDL_Log("Unable to initialize SDL_ttf: %s", TTF_GetError());
        SDL_Quit();
        return 1;
    }
    // Make a font text
    TTF_Font* font = TTF_OpenFont("C:/Windows/Fonts/BAUHS93.ttf", 24);
    if(!font){
        SDL_Log("Failed to load font: %s", TTF_GetError());
        return 1;
    }

    if(Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2 , 2048) < 0){
        SDL_Log("Unable to initialize SDL: %s", SDL_GetError());
        return 1;
    }
    // Make a shooting sound for my projectile
    Mix_Chunk* shoot_sound = Mix_LoadWAV("C:/Users/student/Pictures/SDLPROJ/pewpew.wav");
    if (!shoot_sound) {
        SDL_Log("Failed to load sound effect: %s", Mix_GetError());
        return 1;
    }
    // Make a death sound for my tanks
    Mix_Chunk* death_sound = Mix_LoadWAV("C:/Users/student/Pictures/SDLPROJ/metalpipe.wav");
    if (!death_sound){
        SDL_Log("Failed to load death sound effect: %s", Mix_GetError());
        return 1;
    }
    // Main Game Theme
    Mix_Music* game_theme = Mix_LoadMUS("C:/Users/student/Pictures/SDLPROJ/cruisingdown8bitlane1.mp3");
    if (!game_theme){
        SDL_Log("Failed to load death sound effect: %s", Mix_GetError());
        return 1;
    }
    // Create Window for the Game
    SDL_Window* win = SDL_CreateWindow("Tank Warfare", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WINDOW_WIDTH, WINDOW_HEIGHT, 0);
    if (!win) {
        SDL_Log("Failed to create window: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    Uint32 render_flags = SDL_RENDERER_ACCELERATED;
    SDL_Renderer* rend = SDL_CreateRenderer(win, -1, render_flags);
    if (!rend) {
        SDL_Log("Failed to create renderer: %s", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    // Game Icon
    SDL_Surface* icon_surface = SDL_LoadBMP("C:/Users/student/Pictures/SDLPROJ/tankblue.bmp");
    if (!icon_surface) {
        SDL_Log("Failed to load bmp image : %s", SDL_GetError());
        SDL_DestroyRenderer(rend);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    // Set the window icon
    SDL_SetWindowIcon(win , icon_surface);
    // Once the icon is set , you can free the surface
    SDL_FreeSurface(icon_surface);

    // Game BackGround
    SDL_Surface* background_surface = IMG_Load("C:/Users/student/Pictures/space.png");
    if(!background_surface){
        SDL_Log("Failed to load background image: %s", SDL_GetError());
        SDL_DestroyRenderer(rend);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    SDL_Texture* background_tex = SDL_CreateTextureFromSurface(rend, background_surface);
    SDL_FreeSurface(background_surface);

    // Player 1 tank Sprite
    SDL_Surface* tank_surface;
    tank_surface = IMG_Load("C:/Users/student/Pictures/tankblue.png");
    if (!tank_surface) {
        SDL_Log("Failed to load image: %s", SDL_GetError());
        SDL_DestroyRenderer(rend);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    SDL_Texture* tank_tex = SDL_CreateTextureFromSurface(rend, tank_surface);
    SDL_FreeSurface(tank_surface);
    
    // Player 2 tank Sprite
    SDL_Surface* tank2_surface;
    tank2_surface = IMG_Load("C:/Users/student/Pictures/tankred.png");
    if (!tank2_surface) {
        SDL_Log("Failed to load image: %s", SDL_GetError());
        SDL_DestroyRenderer(rend);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    SDL_Texture* tank2_tex = SDL_CreateTextureFromSurface(rend, tank2_surface);
    SDL_FreeSurface(tank2_surface);

    // Player 1 tank
    SDL_Rect tank;
    SDL_QueryTexture(tank_tex, NULL, NULL, &tank.w, &tank.h);
    tank.w /= 6;
    tank.h /= 6;
    tank.x = 80; // Initial position of the tank
    tank.y = 80;
    double angle = 0;
    // Player 2 tank
    SDL_Rect tank2;
    SDL_QueryTexture(tank2_tex, NULL, NULL, &tank2.w, &tank2.h);
    tank2.w = tank.w;
    tank2.h = tank.h;
    tank2.x = 800;
    tank2.y = 800;
    double angle2 = 0;

    // Define a vector to store projectiles
    std::vector<Projectile> projectiles;

    SDL_Surface* wall_surface;
    wall_surface = IMG_Load("C:/Users/student/Pictures/wall2.png");
    if (!wall_surface) {
        SDL_Log("Failed to load image: %s", SDL_GetError());
        SDL_DestroyRenderer(rend);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }
    SDL_Texture* wall_tex = SDL_CreateTextureFromSurface(rend, wall_surface);
    SDL_FreeSurface(wall_surface);

    SDL_Rect wall;
    SDL_QueryTexture(wall_tex, NULL, NULL, &wall.w, &wall.h);
    wall.x = 130; // Position of the wall
    wall.y = 500;
    wall.w = 750; // Size of the wall
    wall.h = 70;

    int player1_hp = 10;
    int player2_hp = 10;
    bool player1_destroyed = false;
    bool player2_destroyed = false;
    int close = 0;
    int speed = 4;
    int cooldownTimer1 = 0;
    int cooldownTimer2 = 0;
    int prevx, prevy;
    int prevx2, prevy2;
    Projectile newProjectile;
    int projectileSpeed = 10;


    bool player1_up_pressed = false;
    bool player1_down_pressed = false;
    bool player1_left_pressed = false;
    bool player1_right_pressed = false;
    bool player1_shooting_pressed = false;
    bool player1_shooting_held = false;
    bool canPlayer1Shoot = true;

    bool player2_up_pressed = false;
    bool player2_down_pressed = false;
    bool player2_left_pressed = false;
    bool player2_right_pressed = false;
    bool player2_shooting_pressed = false;
    bool player2_shooting_held = false;
    bool canPlayer2Shoot = true;
    // Set a game over logic
    bool gameOver = false;
    bool gameOverRendered = false;
    // Create a Main Menu in the game
    bool quit = false; // Set to false initially
    bool play = false;
    while (!play && !quit){
         // Show the Main Menu
        showMainMenu(rend, font, quit, play);
    }
    if (play){
        // * Play the Game Theme sound
        Mix_PlayMusic(game_theme, -1); // ! -1 means loop indefinitely
    }

    while (!close && !gameOver && !quit && play) {
    if (cooldownTimer1 > 0){
        cooldownTimer1 -= 1000 / 60;
    }    
    if (cooldownTimer2 > 0){
        cooldownTimer2 -= 1000 / 60;
    }
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_QUIT:
                    close = 1;
                    break;
                case SDL_KEYDOWN:
                    switch (event.key.keysym.scancode) {
                        case SDL_SCANCODE_W:
                            player1_up_pressed = true;
                            break;
                        case SDL_SCANCODE_S:
                            player1_down_pressed = true;
                            break;
                        case SDL_SCANCODE_A:
                            player1_left_pressed = true;
                            break;
                        case SDL_SCANCODE_D:
                            player1_right_pressed = true;
                            break;
                        case SDL_SCANCODE_UP:
                            player2_up_pressed = true;
                            break;
                        case SDL_SCANCODE_DOWN:
                            player2_down_pressed = true;
                            break;
                        case SDL_SCANCODE_LEFT:
                            player2_left_pressed = true;
                            break;
                        case SDL_SCANCODE_RIGHT:
                            player2_right_pressed = true;
                            break;
                        case SDL_SCANCODE_SPACE: 
                            player1_shooting_pressed = true;
                            break;
                        case SDL_SCANCODE_KP_0:
                            player2_shooting_pressed = true;
                            break;

                        default:
                            break;
                    }
                    break;
                case SDL_KEYUP:
                    switch (event.key.keysym.scancode) {
                        case SDL_SCANCODE_W:
                            player1_up_pressed = false;
                            break;
                        case SDL_SCANCODE_S:
                            player1_down_pressed = false;
                            break;
                        case SDL_SCANCODE_A:
                            player1_left_pressed = false;
                            break;
                        case SDL_SCANCODE_D:
                            player1_right_pressed = false;
                            break;
                        case SDL_SCANCODE_UP:
                            player2_up_pressed = false;
                            break;
                        case SDL_SCANCODE_DOWN:
                            player2_down_pressed = false;
                            break;
                        case SDL_SCANCODE_LEFT:
                            player2_left_pressed = false;
                            break;
                        case SDL_SCANCODE_RIGHT:
                            player2_right_pressed = false;
                            break;
                        case SDL_SCANCODE_SPACE:
                            player1_shooting_pressed = false;
                            break;
                        case SDL_SCANCODE_KP_0:
                            player2_shooting_pressed = false;
                            break;
                        default:
                            break;
                    }
                    break;
            }
        }
        // Update tank positions based on key presses
        prevx = tank.x;
        prevy = tank.y;
        // Player 1 Movement
        if (player1_up_pressed && !player1_down_pressed && !player1_left_pressed && !player1_right_pressed) {
            angle = 180; // Tank facing up
            if (tank.y - speed >= 0 && !SDL_HasIntersection(&tank, &wall)) {
                tank.y -= speed;
            }
        }
        if (player1_down_pressed && !player1_up_pressed && !player1_left_pressed && !player1_right_pressed) {
            angle = 0; // Tank facing down
            if (tank.y + tank.h + speed <= 1000 && !SDL_HasIntersection(&tank, &wall)) {
                tank.y += speed;
            }
        }
        if (player1_left_pressed && !player1_right_pressed && !player1_up_pressed && !player1_down_pressed) {
            angle = 90; // Tank facing left
            if (tank.x - speed >= 0 && !SDL_HasIntersection(&tank, &wall)) {
                tank.x -= speed;
            }
        }
        if (player1_right_pressed && !player1_left_pressed && !player1_up_pressed && !player1_down_pressed) {
            angle = 270; // Tank facing right
            if (tank.x + tank.w + speed <= 1000 && !SDL_HasIntersection(&tank, &wall)) {
                tank.x += speed;
            }
        }
        if (player1_shooting_pressed && cooldownTimer1 <= 0 && canPlayer1Shoot) {
            player1_shooting_held = true;
        } else {
            player1_shooting_held = false;
        }
        if (player1_shooting_held) {
            // Check if the tank can shoot (cooldown timer has expired)
            if (canPlayer1Shoot) {
                Mix_PlayChannel(-1, shoot_sound, 0);
                // Calculate velocity components based on tank angle
                double dx, dy;
                calculateVelocity(angle, dx, dy, projectileSpeed);

                // Calculate the initial position of the projectile based on the tank's direction
                int projectileX, projectileY;
                if (angle == 0) { // Tank facing down
                    projectileX = tank.x + tank.w / 2 - newProjectile.rect.w / 2;
                    projectileY = tank.y + tank.h; // Adjusted position to appear in front of the tank
                } else if (angle == 180) { // Tank facing up
                    projectileX = tank.x + tank.w / 2 - newProjectile.rect.w / 2;
                    projectileY = tank.y - newProjectile.rect.h;
                } else if (angle == 90) { // Tank facing left
                    projectileX = tank.x - newProjectile.rect.w;
                    projectileY = tank.y + tank.h / 2 - newProjectile.rect.h / 2;
                } else if (angle == 270) { // Tank facing right
                    projectileX = tank.x + tank.w;
                    projectileY = tank.y + tank.h / 2 - newProjectile.rect.h / 2;
                }

                // Create a new projectile with the adjusted initial position and add it to the vector
                newProjectile.rect.w = 10; // Width of the projectile
                newProjectile.rect.h = 10; // Height of the projectile
                newProjectile.rect.x = projectileX; // Initial position of the projectile
                newProjectile.rect.y = projectileY;
                newProjectile.dx = dx; // Velocity in the x direction
                newProjectile.dy = dy; // Velocity in the y direction
                newProjectile.speed = projectileSpeed;
                newProjectile.isActive = true;

                // Set the velocity components based on the tank's angle
                if (angle == 0) { // Tank facing down
                    newProjectile.dx = 0;
                    newProjectile.dy = projectileSpeed;
                } else if (angle == 180) { // Tank facing up
                    newProjectile.dx = 0;
                    newProjectile.dy = -projectileSpeed;
                } else if (angle == 90) { // Tank facing left
                    newProjectile.dx = -projectileSpeed;
                    newProjectile.dy = 0;
                } else if (angle == 270) { // Tank facing right
                    newProjectile.dx = projectileSpeed;
                    newProjectile.dy = 0;
                }
                projectiles.push_back(newProjectile);

                // Reset the cooldown timer to its maximum value after shooting
                cooldownTimer1 = 400; // 0.4 cd time
                canPlayer1Shoot = false; // Prevent continuous shooting until the key is released
            }
        } else {
            canPlayer1Shoot = true; // Allow shooting when the key is pressed again
        }

        prevx2 = tank2.x;
        prevy2 = tank2.y;
        // Player 2 Movement
        if (player2_up_pressed && !player2_down_pressed && !player2_left_pressed && !player2_right_pressed) {
            angle2 = 180; // Tank facing up
            if (tank2.y - speed >= 0 && !SDL_HasIntersection(&tank2, &wall)) {
                tank2.y -= speed;
            }
        }
        if (player2_down_pressed && !player2_up_pressed && !player2_left_pressed && !player2_right_pressed) {
            angle2 = 0; // Tank facing down
            if (tank2.y + tank2.h + speed <= 1000 && !SDL_HasIntersection(&tank2, &wall)) {
                tank2.y += speed;
            }
        }
        if (player2_left_pressed && !player2_right_pressed && !player2_up_pressed && !player2_down_pressed) {
            angle2 = 90; // Tank facing left
            if (tank2.x - speed >= 0 && !SDL_HasIntersection(&tank2, &wall)) {
                tank2.x -= speed;
            }
        }
        if (player2_right_pressed && !player2_left_pressed && !player2_up_pressed && !player2_down_pressed) {
            angle2 = 270; // Tank facing right
            if (tank2.x + tank2.w + speed <= 1000 && !SDL_HasIntersection(&tank2, &wall)) {
                tank2.x += speed;
            }
        }
        if (player2_shooting_pressed && cooldownTimer2 <= 0 && canPlayer2Shoot) {
            player2_shooting_held = true;
        } else {
            player2_shooting_held = false;
        }

        if (player2_shooting_held) {
            // Check if the tank can shoot (cooldown timer has expired)
            if (canPlayer2Shoot) {
                Mix_PlayChannel(-1, shoot_sound, 0);
                // Calculate velocity components based on tank angle
                double dx, dy;
                calculateVelocity(angle2, dx, dy, projectileSpeed);

                // Calculate the initial position of the projectile based on the tank's direction
                int projectileX, projectileY;
                if (angle2 == 0) { // Tank facing down
                    projectileX = tank2.x + tank2.w / 2 - newProjectile.rect.w / 2;
                    projectileY = tank2.y + tank2.h; // Adjusted position to appear in front of the tank
                } else if (angle2 == 180) { // Tank facing up
                    projectileX = tank2.x + tank2.w / 2 - newProjectile.rect.w / 2;
                    projectileY = tank2.y - newProjectile.rect.h;
                } else if (angle2 == 90) { // Tank facing left
                    projectileX = tank2.x - newProjectile.rect.w;
                    projectileY = tank2.y + tank2.h / 2 - newProjectile.rect.h / 2;
                } else if (angle2 == 270) { // Tank facing right
                    projectileX = tank2.x + tank2.w;
                    projectileY = tank2.y + tank2.h / 2 - newProjectile.rect.h / 2;
                }

                // *Create a new projectile with the adjusted initial position and add it to the vector
                newProjectile.rect.w = 10; // Width of the projectile
                newProjectile.rect.h = 10; // Height of the projectile
                newProjectile.rect.x = projectileX; // Initial position of the projectile
                newProjectile.rect.y = projectileY;
                newProjectile.dx = dx; // Velocity in the x direction
                newProjectile.dy = dy; // Velocity in the y direction
                newProjectile.speed = projectileSpeed;
                newProjectile.isActive = true;

                // Set the velocity components based on the tank's angle
                if (angle2 == 0) { // Tank facing down
                    newProjectile.dx = 0;
                    newProjectile.dy = projectileSpeed;
                } else if (angle2 == 180) { // Tank facing up
                    newProjectile.dx = 0;
                    newProjectile.dy = -projectileSpeed;
                } else if (angle2 == 90) { // Tank facing left
                    newProjectile.dx = -projectileSpeed;
                    newProjectile.dy = 0;
                } else if (angle2 == 270) { // Tank facing right
                    newProjectile.dx = projectileSpeed;
                    newProjectile.dy = 0;
                }
                projectiles.push_back(newProjectile);

                // Reset the cooldown timer to its maximum value after shooting
                cooldownTimer2 = 400; // 0.4 cd time
                canPlayer2Shoot = false; // Prevent continuous shooting until the key is released
            }
        } else {
            canPlayer2Shoot = true; // Allow shooting when the key is pressed again
        }      
        // If tank get destoyed they can't shoot
        if(player1_hp <= 0){
            player1_destroyed = true;
            canPlayer1Shoot = false;
        }
        if(player2_hp <= 0){
            player2_destroyed = true;
            canPlayer2Shoot = false;
        }


        // Collision detection with walls
        if (SDL_HasIntersection(&tank, &wall)){
            tank.x = prevx;
            tank.y = prevy;
        }

         if (SDL_HasIntersection(&tank2, &wall)){
            tank2.x = prevx2;
            tank2.y = prevy2;
        }
        if (SDL_HasIntersection(&tank, &tank2)){
            tank.x = prevx;
            tank.y = prevy;
            tank2.x = prevx2;
            tank2.y = prevy2;
        }
         
        // Move existing projectiles and check for collisions
        for (Projectile& projectile : projectiles) {
            if (projectile.isActive) {
                projectile.rect.x += projectile.dx;
                projectile.rect.y += projectile.dy;
                // Collision detection with tanks
                if (SDL_HasIntersection(&projectile.rect, &tank)) {
                    projectile.isActive = false; // Deactivate projectile
                    // Handle tank hit by projectile (player 1)
                    std::cout << "Player 1 tank hit by projectile!" << std::endl;
                    player1_hp--; // Decrease HP bar
                    if (player1_hp <= 0){
                        player1_destroyed = true;
                    }
                }
                // Update position of projectiles and check if they are out of bounds
                for (Projectile& projectile : projectiles) {
                    projectile.rect.x += projectile.dx;
                    projectile.rect.y += projectile.dy;
                    
                    // Check if the projectile is out of bounds
                    if (projectile.rect.x < 0 || projectile.rect.x > WINDOW_WIDTH ||
                        projectile.rect.y < 0 || projectile.rect.y > WINDOW_HEIGHT) {
                        projectile.isActive = false; // Mark projectile as inactive
                    }
                }
                // Get the initial size of the projectiles vector
                int initialSize = projectiles.size();

                // Remove inactive projectiles
                projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(), [](const Projectile& p) {
                    return !p.isActive;
                }), projectiles.end());

                // Get the final size of the projectiles vector
                int finalSize = projectiles.size();

                // Check if any projectiles were removed
                if (initialSize != finalSize) {
                    int numRemoved = initialSize - finalSize;
                    std::cout << numRemoved << " inactive projectiles removed." << std::endl;
                }

                if (SDL_HasIntersection(&projectile.rect, &tank2)) {
                    projectile.isActive = false; // Deactivate projectile
                    // Handle tank hit by projectile (player 2)
                    std::cout << "Player 2 tank hit by projectile!" << std::endl;
                    player2_hp--;
                    if(player2_hp <= 0){
                        player2_destroyed = true;
                    }
                }
                // Collision detection with wall
                if (SDL_HasIntersection(&projectile.rect, &wall)) {
                    projectile.isActive = false; // Deactivate projectile
                    // Handle projectile hitting the wall
                    std::cout << "Projectile hit the wall!" << std::endl;
                }
            }
        }
        // Move existing projectiles
        for (Projectile& projectile : projectiles) {
            projectile.rect.x += projectile.dx;
            projectile.rect.y += projectile.dy;
        }

        // Ensure the tank stays within the window boundaries
        if (tank.x < 0)
            tank.x = 0;
        if (tank.x + tank.w > WINDOW_WIDTH)
            tank.x = WINDOW_WIDTH - tank.w;
        if (tank.y < 0)
            tank.y = 0;
        if (tank.y + tank.h > WINDOW_HEIGHT)
            tank.y = WINDOW_HEIGHT - tank.h;

        // Ensure the tank2 stays within the window boundaries
        if (tank2.x < 0)
            tank2.x = 0;
        if (tank2.x + tank2.w > WINDOW_WIDTH)
            tank2.x = WINDOW_WIDTH - tank.w;
        if (tank2.y < 0)
            tank2.y = 0;
        if (tank2.y + tank2.h > WINDOW_HEIGHT)
            tank2.y = WINDOW_HEIGHT - tank2.h;
        
        SDL_RenderCopy(rend, background_tex, NULL, NULL);
        SDL_SetRenderDrawColor(rend , 255, 255, 255, 255); // White Color
        SDL_Rect borderRect = {0, 0, WINDOW_WIDTH, WINDOW_HEIGHT};
        SDL_RenderDrawRect(rend, &borderRect);
        
        if (!player1_destroyed){
            SDL_RenderCopyEx(rend, tank_tex, NULL, &tank, angle, NULL, SDL_FLIP_NONE);
        } // Render the Player 1 tank
        if (!player2_destroyed) {
            SDL_RenderCopyEx(rend, tank2_tex, NULL, &tank2, angle2, NULL, SDL_FLIP_NONE); // Render the Player 2 tank
        } // Render the Player 2 tank

        // Render projectiles
        for (const Projectile& projectile : projectiles) {
            if (projectile.isActive){
            SDL_SetRenderDrawColor(rend, 255, 255, 255, 255); // Red color for projectiles
            SDL_RenderFillRect(rend, &projectile.rect);
            }
        }
        // Render HP bars and text for Player 1 and Player 2
        int p1_hb_bar_x = 1000 - player1_hp * 10 - 10;
        int p2_hb_bar_x = 1000 - player2_hp * 10 - 10;
        int hp_bar_y = 10;
        int p2_hp_bar_y = hp_bar_y + 30;
        // Render HP bars and wall
        SDL_SetRenderDrawColor(rend, 0, 0, 255, 0); // Blue for Player 1 HP bar
        SDL_Rect p1_hp_bar = {p1_hb_bar_x, hp_bar_y, player1_hp * 10, 20}; // Player 1 HP bar position and dimensions
        SDL_RenderFillRect(rend, &p1_hp_bar); // Render Player 1 HP bar

        SDL_SetRenderDrawColor(rend, 255, 0, 0, 0); // Red for Player 2 HP bar
        SDL_Rect p2_hp_bar = {p2_hb_bar_x, p2_hp_bar_y, player2_hp * 10, 20}; // Player 2 HP bar position and dimensions
        SDL_RenderFillRect(rend, &p2_hp_bar); // Render Player 2 HP bar
        // Render the wall
        SDL_RenderCopy(rend, wall_tex, NULL, &wall); 
        
        
        // Render the "PLAYER 1:" and "PLAYER 2:" text
        SDL_Color textColor = {255, 255, 255, 255}; // WHITE COLOR (RGBA)
        SDL_Surface* player1_surface = TTF_RenderText_Solid(font, "PLAYER 1: ", textColor);
        SDL_Texture* player1_texture = SDL_CreateTextureFromSurface(rend, player1_surface);
        SDL_Rect player1_rect = {p1_hb_bar_x - 90, hp_bar_y, 80, 20}; // Adjust position and size as needed
        SDL_RenderCopy(rend, player1_texture, NULL, &player1_rect);
        SDL_FreeSurface(player1_surface);
        SDL_DestroyTexture(player1_texture);

        SDL_Surface* player2_surface = TTF_RenderText_Solid(font, "PLAYER 2: ", textColor);
        SDL_Texture* player2_texture = SDL_CreateTextureFromSurface(rend, player2_surface);
        SDL_Rect player2_rect = {p2_hb_bar_x - 90, p2_hp_bar_y, 80, 20}; // Adjust position and size as needed
        SDL_RenderCopy(rend, player2_texture, NULL, &player2_rect);
        SDL_FreeSurface(player2_surface);
        SDL_DestroyTexture(player2_texture);
        // Set a game over if one of the player got destroyed 
        if (player1_hp <= 0 || player2_hp <= 0){
            gameOver = true;
            if (!gameOverRendered){
                gameOverRendered = true;
                // Player Death Sound
                Mix_PlayChannel(-1, death_sound, 0);

                // Render game over message
                SDL_Color textColor = {255, 255, 255, 255}; // White color
                SDL_Surface* game_over_surface = TTF_RenderText_Solid(font, "Game Over", textColor);
                SDL_Texture* game_over_texture = SDL_CreateTextureFromSurface(rend, game_over_surface);
                int text_width, text_height;
                SDL_QueryTexture(game_over_texture, NULL, NULL, &text_width, &text_height);
                SDL_Rect game_over_rect = {(WINDOW_WIDTH - text_width) / 2, (WINDOW_HEIGHT - text_height) / 2, text_width, text_height};
                SDL_RenderCopy(rend, game_over_texture, NULL, &game_over_rect);
                SDL_FreeSurface(game_over_surface);
                SDL_DestroyTexture(game_over_texture);

                SDL_RenderPresent(rend);
            }
            // Wait for a certain period of time before restarting the game
            SDL_Delay(3000); // 3 seconds

            // Reset the game state
            gameOver = false;
            player1_hp = 10;
            player2_hp = 10;
            player1_destroyed = false;
            player2_destroyed = false;
            projectiles.clear();
            tank.x = 80;
            tank.y = 80;
            angle = 0;
            tank2.x = 800;
            tank2.y = 800;
            angle2 = 0;
            cooldownTimer1 = 0;
            cooldownTimer2 = 0;
            canPlayer1Shoot = true;
            canPlayer2Shoot = true;
        }else{
            gameOverRendered = false;
        }

        SDL_RenderPresent(rend);
        SDL_RenderClear(rend);
        SDL_Delay(1000 / 60);
    }
    TTF_CloseFont(font);
    Mix_FreeChunk(shoot_sound);
    Mix_FreeChunk(death_sound);
    Mix_CloseAudio();
    SDL_DestroyTexture(background_tex);
    SDL_DestroyTexture(tank_tex);
    SDL_DestroyTexture(tank2_tex);
    SDL_DestroyTexture(wall_tex);
    SDL_DestroyRenderer(rend);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
