#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>
#include <math.h>
#include <stdio.h>

#define PI 3.14159265f


struct Piece {
    float x, y;
    float vx, vy;
    float r;
    int   type;
    bool  on;
};

Piece p[20];
float strikerX = 300;
float angle = 90;
float power = 50;
bool  moving = false;
int   score[2] = {0, 0};
int   turn = 0;
bool  gotPoint = false;
float baseY() { return turn == 0 ? 95 : 505; }

bool spotFree(float x, float y) {
    for (int i = 1; i < 20; i++) {
        if (!p[i].on) continue;
        float dx = p[i].x - x, dy = p[i].y - y;
        if (sqrt(dx * dx + dy * dy) < 17 + p[i].r) return false;
    }
    return true;
}

float pocketX[4] = {45, 555, 45, 555};
float pocketY[4] = {45, 45, 555, 555};
const float POCKET_R = 24;

void drawCircle(float cx, float cy, float r, bool fill) {
    glBegin(fill ? GL_TRIANGLE_FAN : GL_LINE_LOOP);
    for (int i = 0; i < 40; i++) {
        float a = 2 * PI * i / 40;
        glVertex2f(cx + r * cos(a), cy + r * sin(a));
    }
    glEnd();
}

void drawText(float x, float y, const char* s) {
    glRasterPos2f(x, y);
    while (*s) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *s++);
}

void drawBaseline(float c, bool horiz) {
    float a = 130, b = 470;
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
    for (int i = 0; i < 2; i++) {
        float x = horiz ? ends[i] : c;
        float y = horiz ? c : ends[i];
        glColor3f(0.25f, 0.12f, 0.02f); drawCircle(x, y, 20, false);
        glColor3f(0.8f, 0.15f, 0.15f);  drawCircle(x, y, 14, true);
    }
}

void setup() {
    score[0] = score[1] = 0; turn = 0; gotPoint = false;
    moving = false; angle = 90; power = 50; strikerX = 300;

    p[0] = {strikerX, baseY(), 0, 0, 17, 0, true};

    p[1] = {300, 300, 0, 0, 14, 3, true};

    int n = 2;
    for (int i = 0; i < 6; i++) {
        float a = i * 60 * PI / 180;
        p[n++] = {300 + 30 * cos(a), 300 + 30 * sin(a), 0, 0, 14, (i % 2 == 0) ? 1 : 2, true};
    }
    for (int i = 0; i < 12; i++) {
        float a = i * 30 * PI / 180;
        p[n++] = {300 + 58 * cos(a), 300 + 58 * sin(a), 0, 0, 14, (i % 2 == 0) ? 2 : 1, true};
    }
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    glColor3f(0.4f, 0.2f, 0.05f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(600, 0); glVertex2f(600, 600); glVertex2f(0, 600);
    glEnd();

    glColor3f(0.93f, 0.8f, 0.55f);
    glBegin(GL_QUADS);
    glVertex2f(25, 25); glVertex2f(575, 25); glVertex2f(575, 575); glVertex2f(25, 575);
    glEnd();

    glLineWidth(2);
    drawBaseline(95, true);
    drawBaseline(505, true);
    drawBaseline(95, false);
    drawBaseline(505, false);

    glColor3f(0.7f, 0.1f, 0.1f);
    drawCircle(300, 300, 80, false);
    drawCircle(300, 300, 12, false);

    glColor3f(0, 0, 0);
    for (int i = 0; i < 4; i++) drawCircle(pocketX[i], pocketY[i], POCKET_R, true);

    for (int i = 0; i < 19 + 1; i++) {
        if (!p[i].on) continue;
        if      (p[i].type == 0) glColor3f(0.2f, 0.5f, 1.0f);
        else if (p[i].type == 1) glColor3f(1, 1, 1);
        else if (p[i].type == 2) glColor3f(0.1f, 0.1f, 0.1f);
        else                     glColor3f(0.9f, 0.1f, 0.1f);
        drawCircle(p[i].x, p[i].y, p[i].r, true);
        glColor3f(0.3f, 0.3f, 0.3f);
        drawCircle(p[i].x, p[i].y, p[i].r, false);
    }

    if (!moving) {
        float rad = angle * PI / 180;
        glColor3f(0, 0.6f, 0);
        glBegin(GL_LINES);
        glVertex2f(p[0].x, p[0].y);
        glVertex2f(p[0].x + 90 * cos(rad), p[0].y + 90 * sin(rad));
        glEnd();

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

    char buf[50];
    glColor3f(1, 1, 1);
    sprintf(buf, "P1 (White): %d", score[0]);  drawText(30, 8, buf);
    sprintf(buf, "P2 (Black): %d", score[1]);  drawText(30, 578, buf);
    sprintf(buf, "Turn: Player %d", turn + 1);
    drawText(turn == 0 ? 190 : 400, turn == 0 ? 8 : 578, buf);

    bool allGone = true;
    for (int i = 1; i < 20; i++) if (p[i].on) allGone = false;
    if (allGone) { glColor3f(1, 1, 0); drawText(190, 300, score[0] > score[1] ? "PLAYER 1 WINS! (R)" : score[1] > score[0] ? "PLAYER 2 WINS! (R)" : "DRAW! (R)"); }

    glutSwapBuffers();
}

void update(int v) {
    if (moving) {
        for (int i = 0; i < 20; i++) {
            if (!p[i].on) continue;
            p[i].x += p[i].vx;  p[i].y += p[i].vy;
            p[i].vx *= 0.985f;  p[i].vy *= 0.985f;

            if (p[i].x < 25 + p[i].r) { p[i].x = 25 + p[i].r; p[i].vx = -p[i].vx; }
            if (p[i].x > 575 - p[i].r) { p[i].x = 575 - p[i].r; p[i].vx = -p[i].vx; }
            if (p[i].y < 25 + p[i].r) { p[i].y = 25 + p[i].r; p[i].vy = -p[i].vy; }
            if (p[i].y > 575 - p[i].r) { p[i].y = 575 - p[i].r; p[i].vy = -p[i].vy; }
        }

        for (int i = 0; i < 20; i++) for (int j = i + 1; j < 20; j++) {
            if (!p[i].on || !p[j].on) continue;
            float dx = p[j].x - p[i].x, dy = p[j].y - p[i].y;
            float d = sqrt(dx * dx + dy * dy);
            if (d < p[i].r + p[j].r && d > 0) {
                float nx = dx / d, ny = dy / d;
                float ov = (p[i].r + p[j].r - d) / 2;
                p[i].x -= nx * ov; p[i].y -= ny * ov;
                p[j].x += nx * ov; p[j].y += ny * ov;
                float dvn = (p[i].vx - p[j].vx) * nx + (p[i].vy - p[j].vy) * ny;
                if (dvn > 0) {
                    p[i].vx -= dvn * nx; p[i].vy -= dvn * ny;
                    p[j].vx += dvn * nx; p[j].vy += dvn * ny;
                }
            }
        }

        for (int i = 0; i < 20; i++) {
            if (!p[i].on) continue;
            for (int k = 0; k < 4; k++) {
                float dx = p[i].x - pocketX[k], dy = p[i].y - pocketY[k];
                if (sqrt(dx * dx + dy * dy) < POCKET_R) {
                    p[i].on = false; p[i].vx = p[i].vy = 0;
                    if (i == 0) score[turn] -= 1;
                    else if (p[i].type == 3) {
                        score[turn] += 3; gotPoint = true;
                    } else {
                        int owner = (p[i].type == 1) ? 0 : 1;
                        score[owner] += 1;
                        if (owner == turn) gotPoint = true;
                    }
                }
            }
        }

        bool still = true;
        for (int i = 0; i < 20; i++)
            if (p[i].on && (fabs(p[i].vx) > 0.05f || fabs(p[i].vy) > 0.05f)) still = false;
        if (still) {
            moving = false;
            for (int i = 0; i < 20; i++) p[i].vx = p[i].vy = 0;
            if (!gotPoint) turn = 1 - turn;
            gotPoint = false;
            angle = (turn == 0) ? 90 : 270;
            for (int d = 0; d <= 340; d += 5) {
                if (strikerX + d <= 470 && spotFree(strikerX + d, baseY())) { strikerX += d; break; }
                if (strikerX - d >= 130 && spotFree(strikerX - d, baseY())) { strikerX -= d; break; }
            }
            p[0] = {strikerX, baseY(), 0, 0, 17, 0, true};
        }
    }
    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

void keyboard(unsigned char k, int x, int y) {
    if (k == 'r' || k == 'R') setup();
    if (moving) return;
    float nx = strikerX;
    if (k == 'a' || k == 'A') nx -= 5;
    if (k == 'd' || k == 'D') nx += 5;
    if (nx >= 130 && nx <= 470 && spotFree(nx, baseY())) { strikerX = nx; p[0].x = nx; }
    if (k == ' ') {
        float rad = angle * PI / 180, speed = power * 0.2f;
        p[0].vx = speed * cos(rad);
        p[0].vy = speed * sin(rad);
        moving = true;
    }
}

void special(int k, int x, int y) {
    if (moving) return;
    int dir = (turn == 0) ? 1 : -1;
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
    gluOrtho2D(0, 600, 0, 600);
    setup();
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(special);
    glutTimerFunc(16, update, 0);
    glutMainLoop();
    return 0;
}