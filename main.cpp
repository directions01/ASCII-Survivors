
#include "game.h"

#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#include <chrono>
#include <thread>
#include <sys/select.h>

// Управление настройками терминала
class Terminal {
private:
    termios oldSettings{};

public:
    Terminal() {
        tcgetattr(STDIN_FILENO, &oldSettings);

        termios newSettings = oldSettings;

        // Отключаем ожидание Enter и отображение символов
        newSettings.c_lflag &= ~(ICANON | ECHO);

        // Читаем по одному символу
        newSettings.c_cc[VMIN] = 1;
        newSettings.c_cc[VTIME] = 0;

        tcsetattr(STDIN_FILENO, TCSANOW, &newSettings);

        cout << "\033[?25l";
        cout << "\033[2J";
        cout.flush();
    }

    ~Terminal() {
        tcsetattr(STDIN_FILENO, TCSANOW, &oldSettings);

        cout << "\033[?25h" << endl;
    }
};

bool readKey(char& key) {
    fd_set set;

    FD_ZERO(&set);
    FD_SET(STDIN_FILENO, &set);

    timeval timeout{};
    timeout.tv_sec = 0;
    timeout.tv_usec = 0;

    int result = select(
        STDIN_FILENO + 1,
        &set,
        nullptr,
        nullptr,
        &timeout
    );

    if (result > 0) {
        return read(STDIN_FILENO, &key, 1) == 1;
    }

    return false;
}

// Отрисовка игрового поля
void drawGame(const Player& player,
              const vector<Enemy>& enemies) {

    cout << "\033[H";

    cout << "===== ASCII SURVIVORS =====\n";
    cout << "HP: " << player.hp
         << " | Kills: " << player.kills
         << " | Enemies: " << enemies.size()
         << "                  \n\n";

    char field[HEIGHT][WIDTH];

    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            field[y][x] = '.';
        }
    }

    for (const Enemy& enemy : enemies) {
        field[enemy.y][enemy.x] = 'e';
    }

    field[player.y][player.x] = '@';

    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            cout << field[y][x] << ' ';
        }
        cout << '\n';
    }

    cout << "\nWASD - Move | Q - Quit       \n";
    cout << "Auto attack enabled         \n";

    cout.flush();
}

int main() {

    srand(time(nullptr));

    Terminal terminal;

    Player player;
    vector<Enemy> enemies;

    for (int i = 0; i < 3; i++) {
        spawnEnemy(enemies);
    }

    using Clock = chrono::steady_clock;

    auto lastEnemyMove = Clock::now();
    auto lastAttack = Clock::now();
    auto lastSpawn = Clock::now();
    auto lastFrame = Clock::now();

    bool running = true;

    drawGame(player, enemies);

    while (running && player.hp > 0) {

        auto now = Clock::now();

        // Чтение клавиатуры
        char key;

        while (readKey(key)) {

            switch (key) {
                case 'w':
                case 'W':
                    if (player.y > 0)
                        player.y--;
                    break;

                case 's':
                case 'S':
                    if (player.y < HEIGHT - 1)
                        player.y++;
                    break;

                case 'a':
                case 'A':
                    if (player.x > 0)
                        player.x--;
                    break;

                case 'd':
                case 'D':
                    if (player.x < WIDTH - 1)
                        player.x++;
                    break;

                case 'q':
                case 'Q':
                    running = false;
                    break;
            }
        }

        if (!running)
            break;

        now = Clock::now();

        // Движение врагов
        if (chrono::milliseconds(350) <= now - lastEnemyMove) {
            updateEnemies(player, enemies);
            lastEnemyMove = now;
        }

        // Атака
        if (chrono::milliseconds(500) <= now - lastAttack) {
            playerAttack(player, enemies);
            lastAttack = now;
        }

        // Появление врагов
        if (chrono::seconds(3) <= now - lastSpawn) {
            spawnEnemy(enemies);
            lastSpawn = now;
        }

        // Отрисовка
        if (chrono::milliseconds(100) <= now - lastFrame) {
            drawGame(player, enemies);
            lastFrame = now;
        }

        this_thread::sleep_for(chrono::milliseconds(5));
    }

    cout << "\033[2J\033[H";
    cout << "===== GAME OVER =====\n";
    cout << "Your kills: " << player.kills << "\n";

#include <iostream>
#include <ctime>
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>
#include "game.h"

using namespace std;

termios oldSettings;

// Настройка клавиатуры
void setupKeyboard() {
    termios newSettings;

    tcgetattr(0, &oldSettings);

    newSettings = oldSettings;
    newSettings.c_lflag &= ~(ICANON | ECHO);

    tcsetattr(0, TCSANOW, &newSettings);

    fcntl(0, F_SETFL, O_NONBLOCK);
}

// Возвращение обычной клавиатуры
void resetKeyboard() {
    tcsetattr(0, TCSANOW, &oldSettings);
    fcntl(0, F_SETFL, 0);
}

// Получение клавиши
char getKey() {
    char key = 0;
    read(0, &key, 1);
    return key;
}

// Начало игры
void initGame(Game &game) {
    game.width = 100;
    game.height = 100;

    game.playerX = 50;
    game.playerY = 50;

    game.startTime = time(0);

    game.kills = 0;
    game.level = 1;

    game.experience = 0;
    game.experienceToNext = 10;

    game.running = true;
}

// Передвижение игрока
void updateGame(Game &game, char key) {
    if (key == 'w' || key == 'W') {
        if (game.playerY > 0)
            game.playerY--;
    }

    if (key == 's' || key == 'S') {
        if (game.playerY < game.height - 1)
            game.playerY++;
    }

    if (key == 'a' || key == 'A') {
        if (game.playerX > 0)
            game.playerX--;
    }

    if (key == 'd' || key == 'D') {
        if (game.playerX < game.width - 1)
            game.playerX++;
    }

    if (key == 'q' || key == 'Q')
        game.running = false;
}

// Добавление опыта
void addExperience(Game &game, int amount) {
    game.experience += amount;

    while (game.experience >= game.experienceToNext) {
        game.experience -= game.experienceToNext;
        game.level++;
        game.experienceToNext += 5;
    }
}

// Отображение игры
void drawGame(Game &game) {
    int timer = time(0) - game.startTime;

    cout << "\033[2J\033[H";

    cout << "========== TERMINAL SURVIVORS ==========\n\n";

    cout << "Time: " << timer << " sec";
    cout << "     Kills: " << game.kills;
    cout << "     Level: " << game.level << "\n\n";

    // Полоса опыта
    cout << "EXP: [";

    int filled = game.experience * 20 / game.experienceToNext;

    for (int i = 0; i < 20; i++) {
        if (i < filled)
            cout << "#";
        else
            cout << " ";
    }

    cout << "] " << game.experience;
    cout << "/" << game.experienceToNext << "\n\n";

    // Верхняя граница карты
    cout << "+";

    for (int i = 0; i < game.width; i++)
        cout << "-";

    cout << "+\n";

    // Игровое поле
    for (int y = 0; y < game.height; y++) {
        cout << "|";

        for (int x = 0; x < game.width; x++) {
            if (x == game.playerX && y == game.playerY)
                cout << "@";
            else
                cout << " ";
        }

        cout << "|\n";
    }

    // Нижняя граница карты
    cout << "+";

    for (int i = 0; i < game.width; i++)
        cout << "-";

    cout << "+\n";

    cout << "\nWASD - Move | Q - Exit\n";
    cout.flush();
}

// Основной игровой цикл
int main() {
    Game game;

    initGame(game);
    setupKeyboard();

    cout << "\033[?25l";

    while (game.running) {
        char key = getKey();

        updateGame(game, key);
        drawGame(game);

        usleep(100000);
    }

    resetKeyboard();

    cout << "\033[?25h";
    cout << "\nGame over!\n";

    return 0;
}
