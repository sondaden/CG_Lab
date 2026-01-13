#include <GL/glut.h>
#include <vector>
#include <cmath>
#include <iostream>
using namespace std;

int winW = 800, winH = 600;
int mode = 0; 

vector<pair<int,int>> points;

//-------------------------------------------
void putPixel(int x, int y) {
    glBegin(GL_POINTS);
    glVertex2i(x, y);
    glEnd();
}

//-------------------------------------------
void drawLine(int x1, int y1, int x2, int y2) {
    int dx = abs(x2 - x1), dy = abs(y2 - y1);
    int sx = (x1 < x2 ? 1 : -1);
    int sy = (y1 < y2 ? 1 : -1);
    int err = dx - dy;

    while (true) {
        putPixel(x1, y1);
        if (x1 == x2 && y1 == y2) break;

        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x1 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y1 += sy;
        }
    }
}

//-------------------------------------------
void drawCircle(int xc, int yc, int r) {
    int x = 0, y = r;
    int d = 1 - r;

    while (x <= y) {
        putPixel(xc + x, yc + y);
        putPixel(xc - x, yc + y);
        putPixel(xc + x, yc - y);
        putPixel(xc - x, yc - y);
        putPixel(xc + y, yc + x);
        putPixel(xc - y, yc + x);
        putPixel(xc + y, yc - x);
        putPixel(xc - y, yc - x);

        if (d < 0)
            d += 2*x + 3;
        else {
            d += 2*(x - y) + 5;
            y--;
        }
        x++;
    }
}

//-------------------------------------------
void drawEllipse(int xc, int yc, int rx, int ry) {
    float x = 0, y = ry;
    float d1 = ry*ry - rx*rx*ry + rx*rx/4;

    while (2*ry*ry*x <= 2*rx*rx*y) {
        putPixel(xc + x, yc + y);
        putPixel(xc - x, yc + y);
        putPixel(xc + x, yc - y);
        putPixel(xc - x, yc - y);

        if (d1 < 0)
            d1 += 2*ry*ry*x + ry*ry;
        else {
            d1 += 2*ry*ry*x - 2*rx*rx*y + ry*ry;
            y--;
        }
        x++;
    }

    float d2 = ry*ry*(x+0.5f)*(x+0.5f) + rx*rx*(y-1)*(y-1)
               - rx*rx*ry*ry;

    while (y >= 0) {
        putPixel(xc + x, yc + y);
        putPixel(xc - x, yc + y);
        putPixel(xc + x, yc - y);
        putPixel(xc - x, yc - y);

        if (d2 > 0)
            d2 += -2*rx*rx*y + rx*rx;
        else {
            d2 += 2*ry*ry*x - 2*rx*rx*y + rx*rx;
            x++;
        }
        y--;
    }
}

//-------------------------------------------
void drawSin() {
    for (float x=0; x<800; x+=0.5f) {
        float y = 100 * sin(x*0.01);
        putPixel(x, y + 300);
    }
}

void drawCos() {
    for (float x=0; x<800; x+=0.5f) {
        float y = 100 * cos(x*0.01);
        putPixel(x, y + 300);
    }
}

void drawParabola() {
    for (int x=-200; x<=200; x++) {
        int y = (x*x)/40;
        putPixel(x + 400, 300 - y);
    }
}

void drawHyperbola() {
    for (float x=1; x<300; x+=0.5f) {
        float y = 200/x;
        putPixel(x + 400, 300 + y);
        putPixel(x + 400, 300 - y);
    }
}

//-------------------------------------------
void renderScene() {
    glClear(GL_COLOR_BUFFER_BIT);

    glColor3f(1,1,1);

    if (mode == 1 && points.size() == 2)
        drawLine(points[0].first, points[0].second,
                 points[1].first, points[1].second);

    if (mode == 2 && points.size() == 2) {
        int xc = points[0].first;
        int yc = points[0].second;
        int r = abs(points[1].first - xc);
        drawCircle(xc, yc, r);
    }

    if (mode == 3 && points.size() == 3) {
        int xc = points[0].first;
        int yc = points[0].second;
        int rx = abs(points[1].first - xc);
        int ry = abs(points[2].second - yc);
        drawEllipse(xc, yc, rx, ry);
    }

    if (mode == 4) drawParabola();
    if (mode == 5) drawHyperbola();
    if (mode == 6) drawSin();
    if (mode == 7) drawCos();

    glFlush();
}

//-------------------------------------------
void mouse(int btn, int state, int x, int y) {
    if (btn == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        points.push_back({x, winH - y});
        glutPostRedisplay();
    }
}

//-------------------------------------------
void menu(int id) {
    points.clear();
    mode = id;
    glutPostRedisplay();
}

//-------------------------------------------
void init() {
    glClearColor(0,0,0,1);

    glPointSize(2);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, winW, 0, winH);
}

//-------------------------------------------
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitWindowSize(winW, winH);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutCreateWindow("LAB 1 - Computer Graphics");

    init();

    glutDisplayFunc(renderScene);
    glutMouseFunc(mouse);

    glutCreateMenu(menu);
    glutAddMenuEntry("Line (Bresenham)", 1);
    glutAddMenuEntry("Circle (Midpoint)", 2);
    glutAddMenuEntry("Ellipse (Midpoint)", 3);
    glutAddMenuEntry("Parabola", 4);
    glutAddMenuEntry("Hyperbola", 5);
    glutAddMenuEntry("Sin(x)", 6);
    glutAddMenuEntry("Cos(x)", 7);
    glutAttachMenu(GLUT_RIGHT_BUTTON);

    glutMainLoop();
}
