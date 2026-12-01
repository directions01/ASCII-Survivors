
#ifndef GAME_H
#define GAME_H

#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cmath>

using namespace std;

const int WIDTH = 40;
const int HEIGHT = 18;

struct Player {
    int x = WIDTH / 2;
    int y = HEIGHT / 2;
    int hp = 10;
    int kills = 0;
};

struct Enemy {
    int x;
    int y;
    int hp = 1;
};

void drawGame(const Player& player,
              const vector<Enemy>& enemies);

void spawnEnemy(vector<Enemy>& enemies);

void updateEnemies(Player& player,
                   vector<Enemy>& enemies);

void playerAttack(Player& player,
                  vector<Enemy>& enemies);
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
