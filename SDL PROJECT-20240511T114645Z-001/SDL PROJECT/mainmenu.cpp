#include "mainmenu.hpp"
#include <SDL2/SDL_image.h>
// Function to render a button
void renderButton(SDL_Renderer* renderer, TTF_Font* font, const char* text, SDL_Rect& rect, SDL_Color textColor) {
    SDL_Surface* surface = TTF_RenderText_Solid(font, text, textColor);
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    rect.w = surface->w;
    rect.h = surface->h;
    SDL_RenderCopy(renderer, texture, NULL, &rect);
    SDL_FreeSurface(surface);
    SDL_DestroyTexture(texture);
}


void showMainMenu(SDL_Renderer* renderer, TTF_Font* font, bool& quit, bool &play) {
    SDL_Color textColor = {255, 255, 255, 255}; // White color (RGBA)

    // Load background image
    SDL_Surface* backgroundImage = IMG_Load("C:/Users/student/Pictures/SDLPROJ/tankpic.png");
    if (!backgroundImage) {
        // Handle error loading background image
    }

    // Convert surface to texture
    SDL_Texture* backgroundTexture = SDL_CreateTextureFromSurface(renderer, backgroundImage);
    if (!backgroundTexture) {
        // Handle error converting surface to texture
    }

    // Get dimensions of the window
    int windowWidth, windowHeight;
    SDL_GetRendererOutputSize(renderer, &windowWidth, &windowHeight);

    // Render background image to cover the entire window
    SDL_Rect backgroundRect = {0, 0, windowWidth, windowHeight};
    SDL_RenderCopy(renderer, backgroundTexture, NULL, &backgroundRect);
    SDL_SetRenderDrawColor(renderer, 255, 125, 255, 255);

    // Free resources
    SDL_FreeSurface(backgroundImage);
    SDL_DestroyTexture(backgroundTexture);

    // Render the "Play" button
    SDL_Surface* playSurface = TTF_RenderText_Solid(font, "Play", textColor);
    SDL_Texture* playTexture = SDL_CreateTextureFromSurface(renderer, playSurface);
    int playWidth, playHeight;
    SDL_QueryTexture(playTexture, NULL, NULL, &playWidth, &playHeight);
    SDL_Rect playRect = {windowWidth / 2 - playWidth / 2, windowHeight / 2 - playHeight / 2, playWidth, playHeight};
    SDL_RenderCopy(renderer, playTexture, NULL, &playRect);
    SDL_FreeSurface(playSurface);
    SDL_DestroyTexture(playTexture);

    // Render the "Quit" button
    SDL_Surface* quitSurface = TTF_RenderText_Solid(font, "Quit", textColor);
    SDL_Texture* quitTexture = SDL_CreateTextureFromSurface(renderer, quitSurface);
    int quitWidth, quitHeight;
    SDL_QueryTexture(quitTexture, NULL, NULL, &quitWidth, &quitHeight);
    SDL_Rect quitRect = {windowWidth / 2 - quitWidth / 2, windowHeight / 2 + 50, quitWidth, quitHeight};
    SDL_RenderCopy(renderer, quitTexture, NULL, &quitRect);
    SDL_FreeSurface(quitSurface);
    SDL_DestroyTexture(quitTexture);
    
    SDL_RenderPresent(renderer);

    // Handle events to check for button clicks
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_QUIT:
                quit = true;
                break;
            case SDL_MOUSEBUTTONDOWN:
                if (event.button.button == SDL_BUTTON_LEFT) {
                    int mouseX = event.button.x;
                    int mouseY = event.button.y;
                    // Check if the mouse click is within the bounds of the "Play" button
                    if (mouseX >= playRect.x && mouseX <= playRect.x + playRect.w &&
                        mouseY >= playRect.y && mouseY <= playRect.y + playRect.h) {
                        play = true;
                    }
                    // Check if the mouse click is within the bounds of the "Quit" button
                    if (mouseX >= quitRect.x && mouseX <= quitRect.x + quitRect.w &&
                        mouseY >= quitRect.y && mouseY <= quitRect.y + quitRect.h) {
                        quit = true;
                    }
                }
                break;
            default:
                break;
        }
    }
}

