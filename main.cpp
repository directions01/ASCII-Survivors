
#include "progression.h"
#include "game.h"
#include "hero_screen.h"
#include <sys/ioctl.h>
#include <csignal>

#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#include <chrono>
#include <thread>
#include <sys/select.h>

int WIDTH = 80;
int HEIGHT = 18;
int screenRows = 24;
Battle battle;
volatile sig_atomic_t stopGame = 0;

void stopSignal(int) { stopGame = 1; }

void screenSize() {
    winsize size{};
    if (ioctl(STDOUT_FILENO,TIOCGWINSZ,&size)==0 && size.ws_col && size.ws_row) {
        WIDTH = size.ws_col;
        screenRows = size.ws_row;
        HEIGHT = max(1,screenRows-5);
    }
}

bool smallWindow() { return WIDTH<38 || screenRows<16; }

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

        cout << "\033[?1049h\033[?7l\033[?25l";
        cout << "\033[2J";
        cout.flush();
    }

    ~Terminal() {
        tcsetattr(STDIN_FILENO, TCSANOW, &oldSettings);

        cout << "\033[0m\033[?25h\033[?7h\033[?1049l" << endl;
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

bool selectHero(Player& p) {
    int previousWidth=0, previousRows=0;
    while (!stopGame) {
        screenSize();
        if (WIDTH!=previousWidth || screenRows!=previousRows) {
            previousWidth=WIDTH;
            previousRows=screenRows;
            cout << "\033[2J";
            int y=max(1,screenRows/2-4);
            if (smallWindow()) centerText(y,"Resize to 38x16 | Q quit");
            else {
                centerText(y,"A S C I I   S U R V I V O R S");
                centerText(y+2,"Choose your class");
                centerText(y+4,"[1] Mage       /  Explosive orbs");
                centerText(y+5,"[2] Archer     /  Piercing arrows");
                centerText(y+6,"[3] Swordsman  /  Frontal sweep");
                centerText(y+8,"Press 1, 2 or 3 to start   |   Q quit");
            }
            cout.flush();
        }
        char key;
        if (readKey(key)) {
            if (key=='q' || key=='Q') return false;
            if (!smallWindow() && key>='1' && key<='3') {
                setHero(p,static_cast<Hero>(key-'1'));
                p.x=WIDTH/2; p.y=HEIGHT/2;
                cout << "\033[2J";
                return true;
            }
        }
        this_thread::sleep_for(chrono::milliseconds(15));
    }
    return false;
}

// Отрисовка игрового поля
void drawGame(const Player& player,
              const vector<Enemy>& enemies) {

    cout << "\033[H";

    if (smallWindow()) {
        cout << "\033[2J";
        centerText(max(1,screenRows/2),"Resize to 38x16 | Q quit");
        cout.flush();
        return;
    }
    vector<string> field(HEIGHT,string(WIDTH,' '));

    for (const Enemy& enemy : enemies) {
        field[enemy.y][enemy.x] = 'e';
    }

    drawWeapons(field,battle);
    field[player.y][player.x] = '@';

    if (player.upgrades) upgradePanel(field,player);
    for (int y = 0; y < HEIGHT; y++) {
        paintField(field[y],player.upgrades>0);
        cout << "\r\n";
    }
    centerText(HEIGHT+1,"HP "+gauge(player.hp,player.maxHp)+"   XP "+gauge(player.xp,player.xpNeeded));
    centerText(HEIGHT+2,string(heroName(player.hero))+"  Lv "+to_string(player.level)
        +"  DMG "+to_string(classDamage(player))+"  Range "+to_string(player.range)
        +"  ATK "+to_string(attackDelay(player))+"ms");
    string detail;
    if (player.hero==Mage)
        detail="Orbs "+to_string(player.shots)+"  Blast radius "+to_string(player.blastRadius);
    else if (player.hero==Archer)
        detail="Arrows "+to_string(player.shots)+"  Speed "+to_string(1000/player.arrowStepMs)+" cells/s";
    else
        detail="Arc "+to_string(2*player.arcDegrees)+" deg  Knockback "+to_string(player.push);
    centerText(HEIGHT+3,detail+"  Kills "+to_string(player.kills));
    centerText(HEIGHT+4,player.upgrades ? "Choose upgrade: 1 - 6" : "WASD Move   SPACE Dash   Q Quit");
    centerText(HEIGHT+5,"@ You     e Enemy");
    cout.flush();
}

bool playRound() {
    battle.shots.clear();
    battle.effects.clear();
    screenSize();

    Player player;
    if (!selectHero(player)) return false;
    vector<Enemy> enemies;

    for (int i = 0; i < 3; i++) {
        spawnEnemy(enemies);
    }

    using Clock = chrono::steady_clock;

    auto lastEnemyMove = Clock::now();
    auto lastAttack = Clock::now();
    auto lastSpawn = Clock::now();
    auto lastFrame = Clock::now();

    auto lastStep = Clock::now();
    auto dashReady = Clock::now();
    bool running = true;

    drawGame(player, enemies);

    while (running && !stopGame && player.hp > 0) {

        auto now = Clock::now();

        if (now-lastFrame >= chrono::milliseconds(30)) {
            screenSize();
            if (!smallWindow()) {
                player.x=min(player.x,WIDTH-1); player.y=min(player.y,HEIGHT-1);
                for (Enemy& e : enemies) {
                    e.x=min(e.x,WIDTH-1); e.y=min(e.y,HEIGHT-1);
                }
            }
            drawGame(player,enemies);
            lastFrame=now;
        }

        // Чтение клавиатуры
        char key;

        while (readKey(key)) {

            if (smallWindow() && key!='q' && key!='Q') continue;
            if (player.upgrades > 0 && key != 'q' && key != 'Q') {
                if (chooseUpgrade(player, key)) {
                    lastEnemyMove = lastAttack = lastSpawn = Clock::now();
                    lastStep = lastAttack;
                    drawGame(player, enemies);
                }
                continue;
            }

            switch (key) {
                case 'w':
                case 'W':
                    player.facingX = 0; player.facingY = -1;
                    if (player.y > 0)
                        player.y--;
                    break;

                case 's':
                case 'S':
                    player.facingX = 0; player.facingY = 1;
                    if (player.y < HEIGHT - 1)
                        player.y++;
                    break;

                case 'a':
                case 'A':
                    player.facingX = -1; player.facingY = 0;
                    if (player.x > 0)
                        player.x--;
                    break;

                case 'd':
                case 'D':
                    player.facingX = 1; player.facingY = 0;
                    if (player.x < WIDTH - 1)
                        player.x++;
                    break;

                case ' ':
                    if (now>=dashReady) {
                        player.x=max(0,min(WIDTH-1,player.x+5*player.facingX));
                        player.y=max(0,min(HEIGHT-1,player.y+5*player.facingY));
                        dashReady=now+chrono::seconds(2);
                    }
                    break;

                case 'q':
                case 'Q':
                    running = false;
                    break;
            }
        }

        if (!running)
            break;

        if (smallWindow() || player.upgrades > 0) {
            lastStep = now;
            this_thread::sleep_for(chrono::milliseconds(5));
            continue;
        }

        now = Clock::now();

        int ms = int(chrono::duration_cast<chrono::milliseconds>(now-lastStep).count());
        lastStep += chrono::milliseconds(ms);
        tickBattle(player,enemies,battle,min(ms,100));
        if (player.upgrades) {
            drawGame(player,enemies);
            continue;
        }

        // Движение врагов
        if (chrono::milliseconds(350) <= now - lastEnemyMove) {
            updateEnemies(player, enemies);
            lastEnemyMove = now;
        }

        if (player.hp <= 0)
            break;

        // Атака
        if (chrono::milliseconds(attackDelay(player)) <= now - lastAttack) {
            fireWeapon(player, enemies, battle);
            lastAttack = now;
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

        this_thread::sleep_for(chrono::milliseconds(5));
    }

    if (!running || stopGame) return false;
    cout << "\033[2J\033[H";
    cout << "===== GAME OVER =====\n";
    cout << "Your kills: " << player.kills << "\n";

    cout << "R - choose class again | Q - quit" << flush;
    while (!stopGame) {
        char key;
        if (readKey(key)) {
            if (key=='r' || key=='R') return true;
            if (key=='q' || key=='Q') return false;
        }
        this_thread::sleep_for(chrono::milliseconds(15));
    }
    return false;
}

int main() {
    srand(time(nullptr));
    signal(SIGINT,stopSignal);
    signal(SIGTERM,stopSignal);
    Terminal terminal;
    while (playRound()) {}
    return 0;
}
