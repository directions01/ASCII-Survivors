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
            player.maxHp += 3;
            player.hp += 3;
            break;
        case '3':
            if (player.attackBonusMs >= (player.hero == Mage ? 850 : (player.hero == Archer ? 230 : 500)))
                return false;
            player.attackBonusMs += 50;
            break;
        case '4':
            player.range += 2;
            break;
        case '5':
            if (player.hero == Mage) {
                if (player.blastRadius >= 8) return false;
                player.blastRadius++;
            } else if (player.hero == Archer) {
                if (player.arrowStepMs <= 10) return false;
                player.arrowStepMs -= 5;
            } else {
                if (player.arcDegrees >= 90) return false;
                player.arcDegrees += 15;
            }
            break;
        case '6':
            if (player.hero == Swordsman) {
                if (player.push >= 4) return false;
                player.push++;
            } else {
                if (player.shots >= 4) return false;
                player.shots++;
            }
            break;
        default:
            return false;
    }

    player.upgrades--;
    return true;
}

#endif
