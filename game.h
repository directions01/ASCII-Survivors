#ifndef GAME_H
#define GAME_H

struct Game {
    int playerX;
    int playerY;

    int width;
    int height;

    int startTime;

    int kills;
    int level;
    int experience;
    int experienceToNext;

    bool running;
};

void initGame(Game &game);
void updateGame(Game &game, char key);
void drawGame(Game &game);

void addExperience(Game &game, int amount);

#endif
