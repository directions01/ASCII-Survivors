
#include "progression.h"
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

    cout << "Level: " << player.level << " | XP: " << player.xp << "/" << player.xpNeeded
         << " | Damage: " << 1 + player.bonusDamage << "\033[K\n";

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

    cout << "\033[K";
    if (player.upgrades > 0) {
        cout << "Level up! 1: +1 damage | 2: +3 HP";
        if (player.attackBonusMs < 400)
            cout << " | 3: faster attack";
    }
    cout << '\n';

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

            if (player.upgrades > 0 && key != 'q' && key != 'Q') {
                if (chooseUpgrade(player, key)) {
                    lastEnemyMove = lastAttack = lastSpawn = Clock::now();
                    lastAttack -= chrono::milliseconds(player.attackBonusMs);
                    drawGame(player, enemies);
                }
                continue;
            }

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

        if (player.upgrades > 0) {
            this_thread::sleep_for(chrono::milliseconds(5));
            continue;
        }

        now = Clock::now();

        // Движение врагов
        if (chrono::milliseconds(350) <= now - lastEnemyMove) {
            updateEnemies(player, enemies);
            lastEnemyMove = now;
        }

        if (player.hp <= 0)
            break;

        // Атака
        if (chrono::milliseconds(500) <= now - lastAttack) {
            playerAttack(player, enemies);
            lastAttack = now;
            lastAttack -= chrono::milliseconds(player.attackBonusMs);
            if (player.upgrades > 0) {
                drawGame(player, enemies);
                continue;
            }
        }

        // Появление врагов
        if (chrono::seconds(3) <= now - lastSpawn) {
            spawnEnemy(enemies);
            enemies.back().hp = player.level;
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

    return 0;
}
