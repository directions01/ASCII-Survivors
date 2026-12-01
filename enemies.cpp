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

    // Выбираем вид врага: 20% летучая мышь, 30% зомби, 50% обычный
    int roll = rand() % 100;

    if (roll < 20)
        enemy.type = BatEnemy;
    else if (roll < 50)
        enemy.type = ZombieEnemy;
    else
        enemy.type = NormalEnemy;

    // Базовое здоровье: у зомби 2, у остальных 1
    enemy.hp = (enemy.type == ZombieEnemy) ? 2 : 1;

    enemies.push_back(enemy);
}

// Движение врагов
// Вызывается каждые ENEMY_STEP_MS (175 мс).
// Обычный враг и зомби ходят на каждый второй вызов (раз в 350 мс),
// летучая мышь - на каждый вызов (раз в 175 мс), то есть вдвое быстрее.
void updateEnemies(Player& player,
                   vector<Enemy>& enemies) {

    for (int i = 0; i < (int)enemies.size(); i++) {

        enemies[i].moveCounter++;

        bool canMove = enemies[i].type == BatEnemy ||
                       enemies[i].moveCounter % 2 == 0;

        if (!canMove)
            continue;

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