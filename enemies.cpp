

#include <cstdlib>   // нужен для rand()

// ---------------------------------------------------------------------------
//  НАСТРОЙКИ
//  Размер поля должен совпадать с массивом char field[H][W] у 1-го участника!
// ---------------------------------------------------------------------------
const int FIELD_W = 60;
const int FIELD_H = 20;

const int MAX_ENEMIES     = 50;     // сколько врагов максимум одновременно
const int BOSS_SPAWN_TICK = 1800;   // на каком тике приходит босс
const int ATTACK_COOLDOWN = 10;     // пауза между ударами врага по игроку

// Типы врагов (просто числа с понятными именами)
const int ZOMBIE = 0;   // медленный и живучий
const int BAT    = 1;   // быстрый и хрупкий
const int BOSS   = 2;   // босс

// ---------------------------------------------------------------------------
//  СТРУКТУРА ВРАГА
// ---------------------------------------------------------------------------
struct Enemy {
    int  x, y;          // позиция на поле: x — столбец, y — строка
    int  hp;            // здоровье
    int  damage;        // сколько урона наносит игроку за удар
    int  speed;         // враг делает шаг раз в speed тиков (больше = медленнее)
    int  moveTimer;     // счётчик тиков до следующего шага
    int  attackTimer;   // кулдаун атаки (0 — можно бить)
    int  expReward;     // сколько опыта даёт при смерти
    char symbol;        // каким символом рисуем
    int  type;          // ZOMBIE / BAT / BOSS
    bool alive;         // true — враг существует, false — ячейка свободна
};

// ---------------------------------------------------------------------------
//  ПЕРЕМЕННЫЕ, КОТОРЫЕ ХРАНЯТ СОСТОЯНИЕ
//  Глобальные переменные автоматически стартуют с нуля (false),
//  поэтому в начале у всех врагов alive == false.
// ---------------------------------------------------------------------------
Enemy enemies[MAX_ENEMIES];
int   spawnTimer      = 0;       // считает тики до следующего спавна
bool  bossSpawned     = false;   // чтобы босс появился только один раз
bool  bossDead        = false;   // убит ли босс (условие победы)
int   bossSummonTimer = 0;       // босс иногда призывает зомби

// ---------------------------------------------------------------------------
//  СОЗДАНИЕ ВРАГА
//  Ищет свободную ячейку в массиве и заполняет её характеристиками.
//  Все характеристики врагов — только здесь, чтобы удобно менять баланс.
// ---------------------------------------------------------------------------
void addEnemy(int type, int x, int y) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].alive == false) {          // нашли свободное место
            enemies[i].x = x;
            enemies[i].y = y;
            enemies[i].type = type;
            enemies[i].alive = true;
            enemies[i].moveTimer = 0;
            enemies[i].attackTimer = 0;

            if (type == ZOMBIE) {
                enemies[i].hp = 3;
                enemies[i].damage = 1;
                enemies[i].speed = 4;
                enemies[i].expReward = 1;
                enemies[i].symbol = 'z';
            } else if (type == BAT) {
                enemies[i].hp = 1;
                enemies[i].damage = 1;
                enemies[i].speed = 2;
                enemies[i].expReward = 1;
                enemies[i].symbol = 'b';
            } else {   // BOSS
                enemies[i].hp = 100;
                enemies[i].damage = 5;
                enemies[i].speed = 5;
                enemies[i].expReward = 50;
                enemies[i].symbol = 'B';
            }
            return;   // враг создан — выходим, чтобы не занять все свободные ячейки
        }
    }
    // Если дошли сюда — свободных ячеек нет, врага просто не создаём.
}

// ---------------------------------------------------------------------------
//  СПАВН
//  Вызывать каждый тик. tick — счётчик тиков с начала игры.
// ---------------------------------------------------------------------------
void updateSpawner(int tick) {
    // --- Босс: один раз, когда наступил нужный тик ---
    if (bossSpawned == false && tick >= BOSS_SPAWN_TICK) {
        addEnemy(BOSS, FIELD_W / 2, 0);   // сверху по центру
        bossSpawned = true;
    }

    // --- Обычные враги ---
    spawnTimer++;

    // Чем дольше игра, тем чаще спавн: интервал уменьшается, но не ниже 5
    int interval = 20 - tick / 100;
    if (interval < 5) {
        interval = 5;
    }

    if (spawnTimer >= interval) {
        spawnTimer = 0;

        // Выбираем тип: первые 300 тиков только зомби, потом 30% шанс на мышь
        int type = ZOMBIE;
        if (tick > 300 && rand() % 100 < 30) {
            type = BAT;
        }

        // Выбираем случайный край поля
        int side = rand() % 4;   // 0 сверху, 1 снизу, 2 слева, 3 справа
        int x, y;
        if (side == 0) {
            x = rand() % FIELD_W;
            y = 0;
        } else if (side == 1) {
            x = rand() % FIELD_W;
            y = FIELD_H - 1;
        } else if (side == 2) {
            x = 0;
            y = rand() % FIELD_H;
        } else {
            x = FIELD_W - 1;
            y = rand() % FIELD_H;
        }

        addEnemy(type, x, y);
    }
}

// ---------------------------------------------------------------------------
//  ДВИЖЕНИЕ
//  Вызывать каждый тик. Передаём координаты игрока.
// ---------------------------------------------------------------------------
void updateEnemies(int playerX, int playerY) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].alive == false) {
            continue;   // пустую ячейку пропускаем
        }

        // Кулдаун атаки уменьшается каждый тик
        if (enemies[i].attackTimer > 0) {
            enemies[i].attackTimer--;
        }

        // Враг ходит не каждый тик, а раз в speed тиков — так задаётся скорость
        enemies[i].moveTimer++;
        if (enemies[i].moveTimer >= enemies[i].speed) {
            enemies[i].moveTimer = 0;

            int dx = playerX - enemies[i].x;   // >0 — игрок правее, <0 — левее
            int dy = playerY - enemies[i].y;   // >0 — игрок ниже,   <0 — выше

            // Модуль числа (расстояние без знака)
            int adx = dx;
            if (adx < 0) adx = -adx;
            int ady = dy;
            if (ady < 0) ady = -ady;

            // Шагаем по той оси, где до игрока дальше
            if (adx >= ady) {
                if (dx > 0) enemies[i].x++;
                else if (dx < 0) enemies[i].x--;
            } else {
                if (dy > 0) enemies[i].y++;
                else if (dy < 0) enemies[i].y--;
            }
        }

        // Босс раз в 50 тиков призывает двух зомби рядом с собой
        if (enemies[i].type == BOSS) {
            bossSummonTimer++;
            if (bossSummonTimer >= 50) {
                bossSummonTimer = 0;
                int bx = enemies[i].x;
                int by = enemies[i].y;
                // следим, чтобы не выйти за границы поля
                int left  = bx - 1;
                int right = bx + 1;
                if (left < 0) left = 0;
                if (right > FIELD_W - 1) right = FIELD_W - 1;
                addEnemy(ZOMBIE, left, by);
                addEnemy(ZOMBIE, right, by);
            }
        }
    }
}

// ---------------------------------------------------------------------------
//  АТАКА НА ИГРОКА
//  Возвращает урон, который игрок получил в этот тик.
//  В главном цикле: playerHp -= enemiesAttackPlayer(playerX, playerY);
// ---------------------------------------------------------------------------
int enemiesAttackPlayer(int playerX, int playerY) {
    int totalDamage = 0;

    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].alive == false) continue;

        // Бьёт, если стоит на клетке игрока и кулдаун закончился
        if (enemies[i].x == playerX && enemies[i].y == playerY
            && enemies[i].attackTimer == 0) {
            totalDamage += enemies[i].damage;
            enemies[i].attackTimer = ATTACK_COOLDOWN;
        }
    }
    return totalDamage;
}

// ---------------------------------------------------------------------------
//  ДЛЯ ОРУЖИЯ (это вызывает 2-й участник)
//  Наносит damage всем врагам, которые стоят в клетке (x, y).
//  Оружие перебирает клетки, которые оно задевает, и вызывает это для каждой.
// ---------------------------------------------------------------------------
void damageEnemiesAt(int x, int y, int damage) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].alive && enemies[i].x == x && enemies[i].y == y) {
            enemies[i].hp -= damage;
        }
    }
}

// ---------------------------------------------------------------------------
//  УБОРКА МЁРТВЫХ
//  Находит врагов с hp <= 0, освобождает их ячейки и возвращает опыт.
//  В главном цикле: playerExp += collectDeadEnemies();
// ---------------------------------------------------------------------------
int collectDeadEnemies() {
    int exp = 0;

    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].alive && enemies[i].hp <= 0) {
            exp += enemies[i].expReward;
            if (enemies[i].type == BOSS) {
                bossDead = true;
            }
            enemies[i].alive = false;   // ячейка снова свободна
        }
    }
    return exp;
}

// ---------------------------------------------------------------------------
//  ОТРИСОВКА
//  Ставит символы врагов в массив поля. Вызывать после очистки поля
//  и ДО рисования игрока (тогда игрок будет нарисован поверх врагов).
// ---------------------------------------------------------------------------
void drawEnemies(char field[FIELD_H][FIELD_W]) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].alive == false) continue;

        // Проверка границ, иначе можно записать за пределы массива
        if (enemies[i].x >= 0 && enemies[i].x < FIELD_W &&
            enemies[i].y >= 0 && enemies[i].y < FIELD_H) {
            field[enemies[i].y][enemies[i].x] = enemies[i].symbol;
        }
    }
}

// ---------------------------------------------------------------------------
//  ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ
// ---------------------------------------------------------------------------

// Сброс всех врагов — вызывать при начале новой игры
void resetEnemies() {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        enemies[i].alive = false;
    }
    spawnTimer = 0;
    bossSpawned = false;
    bossDead = false;
    bossSummonTimer = 0;
}

bool isBossAlive()    { return bossSpawned && !bossDead; }  // для надписи "BOSS!"
bool isBossDefeated() { return bossDead; }                  // условие победы

// ---------------------------------------------------------------------------
//  ТЕСТОВЫЙ main — работает только при сборке с -DENEMIES_TEST.
//  Игрок стоит в центре и "бьёт" клетки вокруг себя.
// ---------------------------------------------------------------------------
#ifdef ENEMIES_TEST
#include <iostream>
#include <ctime>
using namespace std;

int main() {
    srand(time(0));   // нужно вызвать один раз в начале игры, иначе rand() будет
                      // давать одни и те же числа при каждом запуске

    char field[FIELD_H][FIELD_W];
    int playerX = FIELD_W / 2;
    int playerY = FIELD_H / 2;
    int playerHp = 100;
    int playerExp = 0;

    resetEnemies();

    for (int tick = 0; tick < 2200 && playerHp > 0; tick++) {
        updateSpawner(tick);
        updateEnemies(playerX, playerY);
        playerHp -= enemiesAttackPlayer(playerX, playerY);

        // "Оружие": раз в 5 тиков бьём клетку игрока и 4 соседних
        if (tick % 5 == 0) {
            damageEnemiesAt(playerX, playerY, 1);
            damageEnemiesAt(playerX + 1, playerY, 1);
            damageEnemiesAt(playerX - 1, playerY, 1);
            damageEnemiesAt(playerX, playerY + 1, 1);
            damageEnemiesAt(playerX, playerY - 1, 1);
        }
        playerExp += collectDeadEnemies();

        // Раз в 300 тиков показываем поле
        if (tick % 300 == 0) {
            for (int y = 0; y < FIELD_H; y++)
                for (int x = 0; x < FIELD_W; x++)
                    field[y][x] = '.';
            drawEnemies(field);
            field[playerY][playerX] = '@';

            cout << "tick " << tick << "  hp=" << playerHp
                 << "  exp=" << playerExp << endl;
            for (int y = 0; y < FIELD_H; y++) {
                for (int x = 0; x < FIELD_W; x++)
                    cout << field[y][x];
                cout << endl;
            }
        }
    }
    cout << "Босс убит: " << isBossDefeated() << endl;
    return 0;
}
#endif