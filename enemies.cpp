
#include "progression.h"
#include "game.h"

// Создание противника
void spawnEnemy(vector<Enemy>& enemies) {
    Enemy enemy;

    int side = rand() % 4;

    if (side == 0) {
        enemy.x = rand() % WIDTH;
        enemy.y = 0;
    }
    else if (side == 1) {
        enemy.x = rand() % WIDTH;
        enemy.y = HEIGHT - 1;
    }
    else if (side == 2) {
        enemy.x = 0;
        enemy.y = rand() % HEIGHT;
    }
    else {
        enemy.x = WIDTH - 1;
        enemy.y = rand() % HEIGHT;
    }

    enemies.push_back(enemy);
}

// Движение врагов
void updateEnemies(Player& player,
                   vector<Enemy>& enemies) {

    for (int i = 0; i < (int)enemies.size(); i++) {

        // Направление движения к игроку
        if (enemies[i].x < player.x)
            enemies[i].x++;
        else if (enemies[i].x > player.x)
            enemies[i].x--;

        if (enemies[i].y < player.y)
            enemies[i].y++;
        else if (enemies[i].y > player.y)
            enemies[i].y--;

        // Столкновение с игроком
        if (enemies[i].x == player.x &&
            enemies[i].y == player.y) {

            player.hp--;

            enemies.erase(enemies.begin() + i);
            i--;
        }
    }
}

// Автоматическая атака
void playerAttack(Player& player,
                  vector<Enemy>& enemies) {

    int nearest = -1;
    int minDistance = 7;

    for (int i = 0; i < (int)enemies.size(); i++) {

        int dx = abs(enemies[i].x - player.x);
        int dy = abs(enemies[i].y - player.y);

        int distance = dx + dy;

        if (distance < minDistance) {
            minDistance = distance;
            nearest = i;
        }
    }

    if (nearest != -1) {

        enemies[nearest].hp -= player.bonusDamage;
        enemies[nearest].hp--;

        if (enemies[nearest].hp <= 0) {
            enemies.erase(enemies.begin() + nearest);
            gainKillXp(player);
            player.kills++;
        }
    }
}
