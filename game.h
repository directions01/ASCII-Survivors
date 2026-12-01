#ifndef GAME_H
#define GAME_H

#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <string>

using namespace std;

extern int WIDTH;
extern int HEIGHT;

enum Hero { Mage, Archer, Swordsman };

inline unsigned nextEnemyId() {
    static unsigned id = 0;
    return ++id;
}

// Виды врагов
enum EnemyType { NormalEnemy, ZombieEnemy, BatEnemy };

// Как часто (в мс) вызывается updateEnemies. Обычный враг и зомби делают шаг
// на каждый второй вызов (раз в 350 мс), летучая мышь - на каждый (раз в 175 мс).
const int ENEMY_STEP_MS = 175;

// Символ врага на поле
inline char enemySymbol(EnemyType type) {
    if (type == ZombieEnemy) return 'z';
    if (type == BatEnemy) return 'b';
    return 'e';
}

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
    Hero hero = Swordsman;
    int maxHp = 10;
    int range = 4;
    int facingX = 1, facingY = 0;
    int shots = 1;
    int blastRadius = 2;
    int arrowStepMs = 40;
    int arcDegrees = 45;
    int push = 0;
};

struct Enemy {
    int x;
    int y;
    int hp = 1;
    unsigned id = nextEnemyId();
    EnemyType type = NormalEnemy;
    int moveCounter = 0;   // сколько раз враг "получал право" на ход
};

void drawGame(const Player& player,
              const vector<Enemy>& enemies);

void spawnEnemy(vector<Enemy>& enemies);

void updateEnemies(Player& player,
                   vector<Enemy>& enemies);

void playerAttack(Player& player,
                  vector<Enemy>& enemies);

#endif