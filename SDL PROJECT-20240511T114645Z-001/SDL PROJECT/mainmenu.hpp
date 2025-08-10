#pragma once
#ifndef MAINMENU_HPP
#define MAINMENU_HPP

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
void renderButton(SDL_Renderer* renderer, TTF_Font* font, const char* text, SDL_Rect& rect, SDL_Color textColor);
// Function to display the main menu with a start button
void showMainMenu(SDL_Renderer* renderer, TTF_Font* font, bool& quit, bool& play);


#endif // MAINMENU_HPP
