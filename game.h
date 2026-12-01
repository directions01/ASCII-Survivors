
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
    int level = 1;
    int xp = 0;
    int xpNeeded = 10;
    int upgrades = 0;
    int bonusDamage = 0;
    int attackBonusMs = 0;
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

#endif
