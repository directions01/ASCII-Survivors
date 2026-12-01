#ifndef PROGRESSION_H
#define PROGRESSION_H

#include "game.h"

inline void gainKillXp(Player& player) {
    player.xp += 5;
    if (player.xp >= player.xpNeeded) {
        player.xp -= player.xpNeeded;
        player.xpNeeded += 5;
        player.level++;
        player.upgrades++;
    }
}

inline bool chooseUpgrade(Player& player, char key) {
    if (player.upgrades == 0)
        return false;

    switch (key) {
        case '1':
            player.bonusDamage++;
            break;
        case '2':
            player.hp += 3;
            break;
        case '3':
            if (player.attackBonusMs >= 400)
                return false;
            player.attackBonusMs += 50;
            break;
        default:
            return false;
    }

    player.upgrades--;
    return true;
}

#endif
