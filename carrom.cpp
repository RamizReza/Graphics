// ============================================================
//  Simple Carrom Game (Bangladesh style) - GLUT OpenGL (macOS)
//  9 White + 9 Black + 1 Red (Queen) + 1 Striker
//
//  Compile : g++ carrom.cpp -framework OpenGL -framework GLUT -o carrom
//  Run     : ./carrom
//
//  Controls:
//    2 Player: P1 = White (niche), P2 = Black (upore), turn by turn
//    A / D        -> striker left / right (baseline-e)
//    Left / Right -> aim angle ghurano
//    Up / Down    -> power barano / komano
//    Space        -> shoot
//    R            -> restart
// ============================================================
#define GL_SILENCE_DEPRECATION      // Mac-er deprecated warning off
#include <GLUT/glut.h>              // Mac-e GL/glut.h na, GLUT/glut.h
#include <math.h>
#include <stdio.h>

#define PI 3.14159265f

// ---------- Ekta piece (striker ba coin) ----------
struct Piece {
    float x, y;      // position
    float vx, vy;    // velocity
    float r;         // radius
    int   type;      // 0=striker, 1=white, 2=black, 3=red(queen)
    bool  on;        // board-e ache kina (pocket-e porle false)
};

Piece p[20];                 // p[0] = striker, baki 19 ta coin
float strikerX = 300;        // striker-er baseline position
float angle = 90;            // aim angle (degree), 90 = upore
float power = 50;            // shoot power (10 - 100)
bool  moving = false;        // piece cholche kina
int   score[2] = {0, 0};     // score[0] = Player 1 (White), score[1] = Player 2 (Black)
int   turn = 0;              // 0 = Player 1 (niche), 1 = Player 2 (upore)
bool  gotPoint = false;      // ei shot-e nijer coin/queen pocket holo kina
float baseY() { return turn == 0 ? 95 : 505; }   // jar turn tar baseline-er y

// Striker (x,y)-te rakha jabe kina? Kono coin-er upor porle false
bool spotFree(float x, float y) {
    for (int i = 1; i < 20; i++) {
        if (!p[i].on) continue;
        float dx = p[i].x - x, dy = p[i].y - y;
        if (sqrt(dx * dx + dy * dy) < 17 + p[i].r) return false;
    }
    return true;
}

// 4 ta pocket-er position (board-er 4 kone)
float pocketX[4] = {45, 555, 45, 555};
float pocketY[4] = {45, 45, 555, 555};
const float POCKET_R = 24;

// ---------- Circle draw korar function ----------
void drawCircle(float cx, float cy, float r, bool fill) {
    glBegin(fill ? GL_TRIANGLE_FAN : GL_LINE_LOOP);
    for (int i = 0; i < 40; i++) {
        float a = 2 * PI * i / 40;
        glVertex2f(cx + r * cos(a), cy + r * sin(a));
    }
    glEnd();
}

// ---------- Text likhar function ----------
void drawText(float x, float y, const char* s) {
    glRasterPos2f(x, y);
    while (*s) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *s++);
}

// ---------- Striker baseline: 2 ta line + dui pashe 2 ta gol circle ----------
// c = baseline-er center-line, horiz = true hole ashe-pashe (niche/upore), false hole bam/dan
void drawBaseline(float c, bool horiz) {
    float a = 130, b = 470;                              // strip-er shuru ar shesh
    glColor3f(0.25f, 0.12f, 0.02f);
    glBegin(GL_LINES);
    if (horiz) {
        glVertex2f(a, c - 20); glVertex2f(b, c - 20);
        glVertex2f(a, c + 20); glVertex2f(b, c + 20);
    } else {
        glVertex2f(c - 20, a); glVertex2f(c - 20, b);
        glVertex2f(c + 20, a); glVertex2f(c + 20, b);
    }
    glEnd();
    float ends[2] = {a, b};
    for (int i = 0; i < 2; i++) {                        // dui pashe gol circle
        float x = horiz ? ends[i] : c;
        float y = horiz ? c : ends[i];
        glColor3f(0.25f, 0.12f, 0.02f); drawCircle(x, y, 20, false);
        glColor3f(0.8f, 0.15f, 0.15f);  drawCircle(x, y, 14, true);
    }
}

// ---------- Game shuru / restart ----------
void setup() {
    score[0] = score[1] = 0; turn = 0; gotPoint = false;
    moving = false; angle = 90; power = 50; strikerX = 300;

    // Striker (baseline-e)
    p[0] = {strikerX, baseY(), 0, 0, 17, 0, true};

    // Queen (red) - thik majhkhane
    p[1] = {300, 300, 0, 0, 14, 3, true};

    int n = 2;
    // Vitorer ring: 6 ta coin (white-black alternate)
    for (int i = 0; i < 6; i++) {
        float a = i * 60 * PI / 180;
        p[n++] = {300 + 30 * cos(a), 300 + 30 * sin(a), 0, 0, 14, (i % 2 == 0) ? 1 : 2, true};
    }
    // Bahirer ring: 12 ta coin (white-black alternate)
    for (int i = 0; i < 12; i++) {
        float a = i * 30 * PI / 180;
        p[n++] = {300 + 58 * cos(a), 300 + 58 * sin(a), 0, 0, 14, (i % 2 == 0) ? 2 : 1, true};
    }
}

// ---------- Sob kichu draw ----------
void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    // Board-er kath-er frame (dark brown)
    glColor3f(0.4f, 0.2f, 0.05f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(600, 0); glVertex2f(600, 600); glVertex2f(0, 600);
    glEnd();

    // Khelar jaygа (light wood)
    glColor3f(0.93f, 0.8f, 0.55f);
    glBegin(GL_QUADS);
    glVertex2f(25, 25); glVertex2f(575, 25); glVertex2f(575, 575); glVertex2f(25, 575);
    glEnd();

    // Dui player-er baseline
    glLineWidth(2);
    drawBaseline(95, true);     // niche  (Player 1)
    drawBaseline(505, true);    // upore  (Player 2)
    drawBaseline(95, false);    // bam
    drawBaseline(505, false);   // dan

    // Majhkhaner circle design (red/black line)
    glColor3f(0.7f, 0.1f, 0.1f);
    drawCircle(300, 300, 80, false);
    drawCircle(300, 300, 12, false);

    // 4 ta pocket (black)
    glColor3f(0, 0, 0);
    for (int i = 0; i < 4; i++) drawCircle(pocketX[i], pocketY[i], POCKET_R, true);

    // Sob piece draw
    for (int i = 0; i < 19 + 1; i++) {
        if (!p[i].on) continue;
        if      (p[i].type == 0) glColor3f(0.2f, 0.5f, 1.0f);   // striker = blue
        else if (p[i].type == 1) glColor3f(1, 1, 1);            // white
        else if (p[i].type == 2) glColor3f(0.1f, 0.1f, 0.1f);   // black
        else                     glColor3f(0.9f, 0.1f, 0.1f);   // queen = red
        drawCircle(p[i].x, p[i].y, p[i].r, true);
        glColor3f(0.3f, 0.3f, 0.3f);                            // coin-er border
        drawCircle(p[i].x, p[i].y, p[i].r, false);
    }

    // Aim line + power bar (shudhu jokhon kichu cholche na)
    if (!moving) {
        float rad = angle * PI / 180;
        glColor3f(0, 0.6f, 0);
        glBegin(GL_LINES);
        glVertex2f(p[0].x, p[0].y);
        glVertex2f(p[0].x + 90 * cos(rad), p[0].y + 90 * sin(rad));
        glEnd();

        // Power bar: border + filled part
        glColor3f(0, 0, 0);
        glBegin(GL_LINE_LOOP);
        glVertex2f(420, 5); glVertex2f(570, 5); glVertex2f(570, 20); glVertex2f(420, 20);
        glEnd();
        glColor3f(1, 0.3f, 0);
        float w = power * 150 / 100;
        glBegin(GL_QUADS);
        glVertex2f(420, 5); glVertex2f(420 + w, 5); glVertex2f(420 + w, 20); glVertex2f(420, 20);
        glEnd();
    }

    // Score
    char buf[50];
    glColor3f(1, 1, 1);
    sprintf(buf, "P1 (White): %d", score[0]);  drawText(30, 8, buf);     // niche
    sprintf(buf, "P2 (Black): %d", score[1]);  drawText(30, 578, buf);   // upore
    sprintf(buf, "Turn: Player %d", turn + 1);
    drawText(turn == 0 ? 190 : 400, turn == 0 ? 8 : 578, buf);           // ke khelbe

    // Sob coin pocket hole win message
    bool allGone = true;
    for (int i = 1; i < 20; i++) if (p[i].on) allGone = false;
    if (allGone) { glColor3f(1, 1, 0); drawText(190, 300, score[0] > score[1] ? "PLAYER 1 WINS! (R)" : score[1] > score[0] ? "PLAYER 2 WINS! (R)" : "DRAW! (R)"); }

    glutSwapBuffers();
}

// ---------- Physics update (prottek 16ms por por) ----------
void update(int v) {
    if (moving) {
        // 1) Move + friction + wall bounce
        for (int i = 0; i < 20; i++) {
            if (!p[i].on) continue;
            p[i].x += p[i].vx;  p[i].y += p[i].vy;
            p[i].vx *= 0.985f;  p[i].vy *= 0.985f;           // friction

            if (p[i].x < 25 + p[i].r) { p[i].x = 25 + p[i].r; p[i].vx = -p[i].vx; }
            if (p[i].x > 575 - p[i].r) { p[i].x = 575 - p[i].r; p[i].vx = -p[i].vx; }
            if (p[i].y < 25 + p[i].r) { p[i].y = 25 + p[i].r; p[i].vy = -p[i].vy; }
            if (p[i].y > 575 - p[i].r) { p[i].y = 575 - p[i].r; p[i].vy = -p[i].vy; }
        }

        // 2) Collision: protita jora piece check
        for (int i = 0; i < 20; i++) for (int j = i + 1; j < 20; j++) {
            if (!p[i].on || !p[j].on) continue;
            float dx = p[j].x - p[i].x, dy = p[j].y - p[i].y;
            float d = sqrt(dx * dx + dy * dy);
            if (d < p[i].r + p[j].r && d > 0) {              // dhakka legeche
                float nx = dx / d, ny = dy / d;              // collision direction
                float ov = (p[i].r + p[j].r - d) / 2;        // overlap theke sorano
                p[i].x -= nx * ov; p[i].y -= ny * ov;
                p[j].x += nx * ov; p[j].y += ny * ov;
                float dvn = (p[i].vx - p[j].vx) * nx + (p[i].vy - p[j].vy) * ny;
                if (dvn > 0) {                               // velocity binimoy
                    p[i].vx -= dvn * nx; p[i].vy -= dvn * ny;
                    p[j].vx += dvn * nx; p[j].vy += dvn * ny;
                }
            }
        }

        // 3) Pocket check
        for (int i = 0; i < 20; i++) {
            if (!p[i].on) continue;
            for (int k = 0; k < 4; k++) {
                float dx = p[i].x - pocketX[k], dy = p[i].y - pocketY[k];
                if (sqrt(dx * dx + dy * dy) < POCKET_R) {
                    p[i].on = false; p[i].vx = p[i].vy = 0;
                    if (i == 0) score[turn] -= 1;            // striker pocket = foul
                    else if (p[i].type == 3) {               // queen = 3 point
                        score[turn] += 3; gotPoint = true;
                    } else {
                        int owner = (p[i].type == 1) ? 0 : 1;  // white = P1, black = P2
                        score[owner] += 1;
                        if (owner == turn) gotPoint = true;    // nijer coin hole abar khelbe
                    }
                }
            }
        }

        // 4) Sob thamle abar aim korar jonno ready
        bool still = true;
        for (int i = 0; i < 20; i++)
            if (p[i].on && (fabs(p[i].vx) > 0.05f || fabs(p[i].vy) > 0.05f)) still = false;
        if (still) {
            moving = false;
            for (int i = 0; i < 20; i++) p[i].vx = p[i].vy = 0;
            if (!gotPoint) turn = 1 - turn;                  // point na pele turn change
            gotPoint = false;
            angle = (turn == 0) ? 90 : 270;                  // P2 niche dike aim kore
            // Coin porle okhane na rekhe kachhakachhi faka jaygay striker rakho
            for (int d = 0; d <= 340; d += 5) {
                if (strikerX + d <= 470 && spotFree(strikerX + d, baseY())) { strikerX += d; break; }
                if (strikerX - d >= 130 && spotFree(strikerX - d, baseY())) { strikerX -= d; break; }
            }
            p[0] = {strikerX, baseY(), 0, 0, 17, 0, true};   // striker nijer baseline-e
        }
    }
    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

// ---------- Normal key (A, D, Space, R) ----------
void keyboard(unsigned char k, int x, int y) {
    if (k == 'r' || k == 'R') setup();
    if (moving) return;
    float nx = strikerX;
    if (k == 'a' || k == 'A') nx -= 5;
    if (k == 'd' || k == 'D') nx += 5;
    // Border-er moddhe thakbe ar kono coin thakle okhane jabe na
    if (nx >= 130 && nx <= 470 && spotFree(nx, baseY())) { strikerX = nx; p[0].x = nx; }
    if (k == ' ') {                                          // SHOOT
        float rad = angle * PI / 180, speed = power * 0.2f;
        p[0].vx = speed * cos(rad);
        p[0].vy = speed * sin(rad);
        moving = true;
    }
}

// ---------- Arrow key ----------
void special(int k, int x, int y) {
    if (moving) return;
    int dir = (turn == 0) ? 1 : -1;              // P2 ulta dike mukh kore ache
    if (k == GLUT_KEY_LEFT)  angle += 3 * dir;
    if (k == GLUT_KEY_RIGHT) angle -= 3 * dir;
    if (turn == 0) { if (angle > 170) angle = 170; if (angle < 10)  angle = 10;  }
    else           { if (angle > 350) angle = 350; if (angle < 190) angle = 190; }
    if (k == GLUT_KEY_UP    && power < 100) power += 5;
    if (k == GLUT_KEY_DOWN  && power > 10)  power -= 5;
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(600, 600);
    glutCreateWindow("Carrom Game");
    glClearColor(0, 0, 0, 1);
    gluOrtho2D(0, 600, 0, 600);                              // 2D coordinate system
    setup();
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(special);
    glutTimerFunc(16, update, 0);
    glutMainLoop();
    return 0;
}