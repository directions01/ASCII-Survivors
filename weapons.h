#ifndef WEAPONS_H
#define WEAPONS_H

#include "progression.h"
#include <algorithm>

struct Shot {
    double x, y, dx, dy;
    int steps, delay, untilStep, damage, radius;
    bool arrow;
    vector<unsigned> hit;
};

struct Effect {
    int x, y, radius, angle, facingX, facingY, age;
    bool slash;
};

struct Battle {
    vector<Shot> shots;
    vector<Effect> effects;
};

inline const char* heroName(Hero hero) {
    const char* names[] = {"Mage", "Archer", "Swordsman"};
    return names[hero];
}

inline void setHero(Player& p, Hero hero) {
    p.hero = hero;
    p.range = hero == Mage ? 15 : (hero == Archer ? 20 : 4);
}

inline int attackDelay(const Player& p) {
    int base = p.hero == Mage ? 950 : (p.hero == Archer ? 330 : 600);
    return max(100, base - p.attackBonusMs);
}

inline int classDamage(const Player& p) {
    return p.bonusDamage + (p.hero == Archer ? 1 : 2);
}

inline void damageEnemy(Player& p, vector<Enemy>& enemies, int i, int damage) {
    enemies[i].hp -= damage;
    if (enemies[i].hp <= 0) {
        enemies.erase(enemies.begin() + i);
        gainKillXp(p);
        p.kills++;
    }
}

inline void explode(Player& p, vector<Enemy>& enemies, Battle& b, int x, int y, const Shot& shot) {
    b.effects.push_back({x, y, shot.radius, 0, 0, 0, 0, false});
    for (int i = int(enemies.size()) - 1; i >= 0; i--) {
        if (hypot(enemies[i].x - x, enemies[i].y - y) <= shot.radius)
            damageEnemy(p, enemies, i, shot.damage);
    }
}

// Угол между направлением взгляда и клеткой цели, от -180 до 180.
inline double bearing(int dx, int dy, int facingX, int facingY) {
    return atan2(facingX * dy - facingY * dx, facingX * dx + facingY * dy) * 180.0 / acos(-1.0);
}

inline void swordAttack(Player& p, vector<Enemy>& enemies, Battle& b) {
    bool swung = false;
    for (int i = int(enemies.size()) - 1; i >= 0; i--) {
        int dx = enemies[i].x - p.x, dy = enemies[i].y - p.y;
        if (hypot(dx, dy) > p.range || abs(bearing(dx,dy,p.facingX,p.facingY)) > p.arcDegrees)
            continue;
        if (enemies[i].hp > classDamage(p)) {
            enemies[i].x = max(0, min(WIDTH - 1, enemies[i].x + p.facingX * p.push));
            enemies[i].y = max(0, min(HEIGHT - 1, enemies[i].y + p.facingY * p.push));
        }
        damageEnemy(p, enemies, i, classDamage(p));
        swung = true;
    }
    if (swung)
        b.effects.push_back({p.x,p.y,p.range,p.arcDegrees,p.facingX,p.facingY,0,true});
}

inline void fireWeapon(Player& p, vector<Enemy>& enemies, Battle& b) {
    if (p.hero == Swordsman) {
        swordAttack(p, enemies, b);
        return;
    }
    vector<int> targets;
    for (int i = 0; i < int(enemies.size()); i++) {
        if (hypot(enemies[i].x-p.x, enemies[i].y-p.y) <= p.range)
            targets.push_back(i);
    }
    if (targets.empty()) return;
    stable_sort(targets.begin(), targets.end(), [&](int a, int c) {
        return hypot(enemies[a].x-p.x,enemies[a].y-p.y) < hypot(enemies[c].x-p.x,enemies[c].y-p.y);
    });
    for (int n = 0; n < p.shots; n++) {
        const Enemy& target = enemies[targets[n % targets.size()]];
        int dx = target.x - p.x, dy = target.y - p.y;
        int cells = max(abs(dx), abs(dy));
        bool arrow = p.hero == Archer;
        int delay = arrow ? p.arrowStepMs : 60;
        double vx = cells ? double(dx)/cells : p.facingX;
        double vy = cells ? double(dy)/cells : p.facingY;
        int distance = arrow ? int(floor(p.range/hypot(vx,vy))) : cells;
        // Задержка разводит несколько снарядов даже при единственной цели.
        b.shots.push_back({double(p.x), double(p.y), vx, vy, distance, delay,
                           cells ? delay + n*60 : 0, classDamage(p), p.blastRadius, arrow, {}});
    }
}

inline bool stepShot(Shot& shot, Player& p, vector<Enemy>& enemies, Battle& b) {
    if (shot.steps > 0) {
        shot.x += shot.dx;
        shot.y += shot.dy;
        shot.steps--;
    }
    int x = int(lround(shot.x)), y = int(lround(shot.y));
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return false;
    for (int i = int(enemies.size()) - 1; i >= 0; i--) {
        const Enemy& e = enemies[i];
        if (e.x != x || e.y != y) continue;
        if (!shot.arrow) {
            explode(p,enemies,b,x,y,shot);
            return false;
        }
        if (find(shot.hit.begin(),shot.hit.end(),e.id) != shot.hit.end()) continue;
        shot.hit.push_back(e.id);
        damageEnemy(p,enemies,i,shot.damage);
    }
    if (shot.steps == 0 && !shot.arrow) explode(p,enemies,b,x,y,shot);
    return shot.steps > 0;
}

inline void tickBattle(Player& p, vector<Enemy>& enemies, Battle& b, int ms) {
    for (int i = int(b.effects.size())-1; i >= 0; i--) {
        b.effects[i].age += ms;
        if (b.effects[i].age >= 270) b.effects.erase(b.effects.begin()+i);
    }
    for (int i = int(b.shots.size())-1; i >= 0; i--) {
        Shot& shot = b.shots[i];
        shot.untilStep -= ms;
        while (shot.untilStep <= 0) {
            if (!stepShot(shot,p,enemies,b)) {
                b.shots.erase(b.shots.begin()+i);
                break;
            }
            shot.untilStep += shot.delay;
        }
    }
}
#endif
