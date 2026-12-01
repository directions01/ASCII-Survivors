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
