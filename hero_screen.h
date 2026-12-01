#ifndef HERO_SCREEN_H
#define HERO_SCREEN_H

#include "weapons.h"

inline void mark(vector<string>& field, int x, int y, char symbol) {
    if (x >= 0 && y >= 0 && y < int(field.size()) && x < int(field[y].size()))
        field[y][x] = symbol;
}

inline void drawWeapons(vector<string>& field, const Battle& b) {
    const double rad = acos(-1.0)/180;
    for (const Effect& effect : b.effects) {
        if (effect.slash) {
            double facing = atan2(effect.facingY,effect.facingX)/rad;
            double angle = facing - effect.angle + 2*effect.angle*effect.age/270.0;
            for (int r=1; r<=min(effect.radius,WIDTH+HEIGHT); r++)
                mark(field,effect.x+int(lround(r*cos(angle*rad))),
                     effect.y+int(lround(r*sin(angle*rad))),r==effect.radius?'*':'/');
        } else {
            double radius = (1+effect.age/65)*effect.radius/5.0;
            for (int a=0; a<360; a+=8)
                mark(field,effect.x+int(lround(radius*cos(a*rad))),
                     effect.y+int(lround(radius*sin(a*rad))),'*');
        }
    }
    for (const Shot& shot : b.shots) {
        if (shot.untilStep > shot.delay) continue;
        char symbol = 'o';
        if (shot.arrow) {
            if (abs(shot.dx) > abs(shot.dy)) symbol = shot.dx > 0 ? '>' : '<';
            else symbol = shot.dy > 0 ? 'v' : '^';
        }
        mark(field,int(lround(shot.x-shot.dx)),int(lround(shot.y-shot.dy)),shot.arrow?'-':':');
        mark(field,int(lround(shot.x)),int(lround(shot.y)),symbol);
    }
}

// Цвета несут тот же смысл, что символы, и отключаются через NO_COLOR.
inline void paintField(const string& row, bool menu) {
    static const bool color = getenv("NO_COLOR")==nullptr;
    if (!color) { cout << row; return; }
    int last = -1;
    for (char ch : row) {
        int ink = 250;
        if (ch=='@') ink=117;
        else if (ch=='e' || ch=='z' || ch=='b') ink=210;
        else if (!menu && (ch=='o' || ch==':' || ch=='*')) ink=177;
        else if (!menu && (ch=='/' || ch=='>' || ch=='<' || ch=='-' || ch=='v' || ch=='^')) ink=222;
        else if (menu && (ch=='|' || ch=='[' || ch==']')) ink=79;
        if (ch!=' ' && ink!=last) {
            cout << "\033[38;5;" << ink << "m";
            last=ink;
        }
        cout << ch;
    }
    cout << "\033[0m";
}

inline void centerText(int row, const string& line) {
    int left = max(0,(WIDTH-int(line.size()))/2);
    cout << "\033[" << row << ";1H\033[2K" << string(left,' ') << line.substr(0,WIDTH);
}

inline string gauge(int value, int limit) {
    int length = min(14,max(4,(WIDTH-26)/2));
    int full = length * max(0,min(limit,value))/limit;
    return "["+string(full,'=')+string(length-full,'-')+"] "+to_string(max(0,value))+"/"+to_string(limit);
}

inline string specialUpgrade(const Player& p, char key) {
    if (key=='5') {
        if (p.hero==Mage) return p.blastRadius>=8 ? "Blast radius MAX" : "Blast radius +1";
        if (p.hero==Archer) return p.arrowStepMs<=10 ? "Arrow speed MAX" : "Arrows: -5 ms/cell";
        return p.arcDegrees>=90 ? "Sword arc MAX" : "Sword arc +30 deg";
    }
    if (p.hero==Swordsman) return p.push>=4 ? "Knockback MAX" : "Knockback +1 cell";
    return p.shots>=4 ? "Projectiles MAX" : "Projectiles +1";
}

inline void upgradePanel(vector<string>& field, const Player& p) {
    vector<string> lines = {
        "L E V E L   U P", string(heroName(p.hero))+" / LV "+to_string(p.level),
        "[1] Damage +1     [2] Max HP +3",
        attackDelay(p)>100 ? "[3] Faster attack" : "[3] Attack speed MAX",
        "[4] Attack range +2",
        "[5] "+specialUpgrade(p,'5'), "[6] "+specialUpgrade(p,'6')
    };
    int width = min(42,WIDTH);
    int left = (WIDTH-width)/2, top = max(0,(HEIGHT-int(lines.size())-2)/2);
    for (int i=0; i<int(lines.size())+2 && top+i<HEIGHT; i++) {
        string row(width,' ');
        if (i==0 || i==int(lines.size())+1) row.assign(width,'-');
        else {
            string text=lines[i-1].substr(0,width-2);
            row.replace((width-text.size())/2,text.size(),text);
        }
        row.front()=row.back()='|';
        field[top+i].replace(left,width,row);
    }
}
#endif