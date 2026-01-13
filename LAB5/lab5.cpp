#include <GL/glut.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <string>

using namespace std;

// --- Định nghĩa các hằng số và cấu trúc ---
const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;
const float PI = 3.14159265358979323846f;

// Trạng thái chương trình
enum ShapeType { 
    CYLINDER, CONE, 
    SPHERE, ELLIPSOID, TOROID, 
    BEZIER_CURVE, BEZIER_SURFACE 
};
ShapeType g_shape = CYLINDER; 

// Tham số camera/view
GLfloat g_theta = 30.0f;     
GLfloat g_phi = 45.0f;       
GLfloat g_distance = 5.0f;   

// --- Màu nền mới: Xanh lam nhạt (Cyan/Light Blue) ---
float g_background_color[3] = {0.85f, 0.95f, 1.0f};

// -------------------------------------------------------------
//                          HÀM VẼ CHÚ THÍCH (OVERLAY)
// -------------------------------------------------------------

void renderBitmapString(float x, float y, void *font, const string& str) {
    glRasterPos2f(x, y);
    for (char c : str) {
        glutBitmapCharacter(font, c);
    }
}

void drawInstructions() {
    // Chuyển sang chế độ 2D Overlay
    glMatrixMode(GL_PROJECTION);
    glPushMatrix(); 
    glLoadIdentity();
    gluOrtho2D(0, WINDOW_WIDTH, 0, WINDOW_HEIGHT); 

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST); 
    glDisable(GL_LIGHTING); // Tắt ánh sáng khi vẽ chữ

    glColor3f(0.0f, 0.0f, 0.0f); // Màu đen cho chữ (tương phản tốt với nền sáng)

    // Vị trí bắt đầu (Góc trên bên trái)
    float startX = 10.0f;
    float startY = WINDOW_HEIGHT - 20.0f;
    float lineHeight = 18.0f;

    // Hiển thị trạng thái hiện tại
    string currentShape;
    switch (g_shape) {
        case CYLINDER: currentShape = "1. CYLINDER (Mat co quy tac)"; break;
        case CONE: currentShape = "2. CONE (Mat co quy tac)"; break;
        case SPHERE: currentShape = "3. SPHERE (Mat tron xoay)"; break;
        case ELLIPSOID: currentShape = "4. ELLIPSOID (Mat tron xoay)"; break;
        case TOROID: currentShape = "5. TOROID (Mat tron xoay)"; break;
        case BEZIER_CURVE: currentShape = "6. BEZIER CURVE"; break;
        case BEZIER_SURFACE: currentShape = "7. BEZIER SURFACE"; break;
    }

    renderBitmapString(startX, startY, GLUT_BITMAP_HELVETICA_12, "LAB 5: DUONG/MAT CONG");
    renderBitmapString(startX, startY - 1 * lineHeight, GLUT_BITMAP_HELVETICA_12, "------------------------------------");
    renderBitmapString(startX, startY - 2 * lineHeight, GLUT_BITMAP_HELVETICA_12, "HINH DANG HIEN TAI:");
    renderBitmapString(startX, startY - 3 * lineHeight, GLUT_BITMAP_HELVETICA_12, currentShape);
    renderBitmapString(startX, startY - 5 * lineHeight, GLUT_BITMAP_HELVETICA_12, "NHAP PHIM 1-7 DE CHON HINH DANG");
    renderBitmapString(startX, startY - 6 * lineHeight, GLUT_BITMAP_HELVETICA_12, "QUAY: Mui ten");

    // Khôi phục trạng thái 3D
    glEnable(GL_DEPTH_TEST); 
    glEnable(GL_LIGHTING);
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

// -------------------------------------------------------------
//                          CÁC PHẦN 3D VÀ LOGIC
// -------------------------------------------------------------
GLfloat ctrlpoints_curve[4][3] = {
    {-2.0, -1.0, 0.0}, {-0.5, 2.0, 0.0}, {0.5, -2.0, 0.0}, {2.0, 1.0, 0.0}
};
GLfloat ctrlpoints_surface[4][4][3] = {
    { {-1.5, -1.5, -1.0}, {-0.5, -1.5, -1.0}, {0.5, -1.5, -1.0}, {1.5, -1.5, -1.0} },
    { {-1.5, -0.5, 1.0}, {-0.5, -0.5, 2.0}, {0.5, -0.5, 2.0}, {1.5, -0.5, 1.0} },
    { {-1.5, 0.5, 1.0}, {-0.5, 0.5, 2.0}, {0.5, 0.5, 2.0}, {1.5, 0.5, 1.0} },
    { {-1.5, 1.5, -1.0}, {-0.5, 1.5, -1.0}, {0.5, 1.5, -1.0}, {1.5, 1.5, -1.0} }
};

void setupLighting() {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    GLfloat light_pos[] = {1.0, 1.0, 1.0, 0.0};
    glLightfv(GL_LIGHT0, GL_POSITION, light_pos);
    GLfloat ambient[] = {0.2, 0.2, 0.2, 1.0};
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
}

void setMaterialColor(float r, float g, float b) {
    // Điều chỉnh Diffuse cao hơn để màu sáng hơn
    GLfloat ambient[] = {r*0.3f, g*0.3f, b*0.3f, 1.0f};
    GLfloat diffuse[] = {r, g, b, 1.0f}; // Màu nguyên bản
    GLfloat specular[] = {1.0f, 1.0f, 1.0f, 1.0f};
    GLfloat shininess = 50.0f;
    
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);
    
    // Reset glColor về trắng để không ảnh hưởng material
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

void drawQuadrics() {
    GLUquadricObj *quadric = gluNewQuadric();
    gluQuadricDrawStyle(quadric, GLU_FILL); 
    gluQuadricNormals(quadric, GLU_SMOOTH); 
    
    switch (g_shape) {
        case CYLINDER:
            setMaterialColor(0.3f, 0.7f, 1.0f); // Màu xanh dương sáng
            glPushMatrix(); glTranslatef(0.0, -0.5, 0.0); gluCylinder(quadric, 0.5, 0.5, 1.0, 32, 32); 
            gluDisk(quadric, 0, 0.5, 32, 1); glTranslatef(0.0, 1.0, 0.0); gluDisk(quadric, 0, 0.5, 32, 1); glPopMatrix();
            break;
        case CONE:
            setMaterialColor(1.0f, 0.5f, 0.2f); // Màu cam
            glPushMatrix(); glTranslatef(0.0, -0.5, 0.0); gluCylinder(quadric, 0.5, 0.0, 1.0, 32, 32); 
            gluDisk(quadric, 0, 0.5, 32, 1); glPopMatrix();
            break;
        case SPHERE: 
            setMaterialColor(1.0f, 0.2f, 0.2f); // Màu đỏ sáng
            gluSphere(quadric, 0.8, 32, 32); 
            break;
        case ELLIPSOID:
            setMaterialColor(0.2f, 1.0f, 0.2f); // Màu xanh lá sáng
            glPushMatrix(); glScalef(1.5, 1.0, 0.8); gluSphere(quadric, 0.5, 32, 32); glPopMatrix();
            break;
        case TOROID:
            setMaterialColor(1.0f, 0.2f, 1.0f); // Màu tím sáng
            glutSolidTorus(0.2, 0.6, 32, 32); 
            break;
        default: break;
    }
    gluDeleteQuadric(quadric);
}

void drawBezierCurve() {
    glMap1f(GL_MAP1_VERTEX_3, 0.0, 1.0, 3, 4, &ctrlpoints_curve[0][0]);
    glEnable(GL_MAP1_VERTEX_3);
    
    glDisable(GL_LIGHTING); // Tắt ánh sáng cho đường kẻ
    
    // Vẽ đường cong Bezier
    glColor3f(1.0, 0.3, 0.0); // Màu cam đỏ
    glLineWidth(3.0f);
    glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= 100; i++) {
            glEvalCoord1f((GLfloat)i / 100.0);
        }
    glEnd();
    
    // Vẽ các điểm điều khiển
    glColor3f(0.0, 1.0, 0.0); // Màu xanh lá
    glPointSize(8.0f);
    glBegin(GL_POINTS);
        for (int i = 0; i < 4; i++) {
            glVertex3fv(ctrlpoints_curve[i]);
        }
    glEnd();
    
    // Reset màu về trắng và bật lại lighting
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glEnable(GL_LIGHTING);
}

void drawBezierSurface() {
    setMaterialColor(0.3f, 0.6f, 1.0f); // Màu xanh dương sáng
    glMap2f(GL_MAP2_VERTEX_3, 0.0, 1.0, 3, 4, 0.0, 1.0, 3 * 4, 4, &ctrlpoints_surface[0][0][0]);
    glEnable(GL_MAP2_VERTEX_3);
    
    glMapGrid2f(20, 0.0, 1.0, 20, 0.0, 1.0); 
    glEvalMesh2(GL_FILL, 0, 20, 0, 20); 
    
    // Vẽ các điểm điều khiển
    glDisable(GL_LIGHTING);
    glColor3f(1.0, 0.0, 0.0); // Màu đỏ cho control points
    glPointSize(5.0f);
    glBegin(GL_POINTS);
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                glVertex3fv(ctrlpoints_surface[i][j]);
            }
        }
    glEnd();
    
    // Reset màu về trắng và bật lại lighting
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glEnable(GL_LIGHTING);
}

void applyViewTransformations() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (GLfloat)WINDOW_WIDTH / (GLfloat)WINDOW_HEIGHT, 0.1, 100.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    GLfloat thetaRad = g_theta * PI / 180.0f;
    GLfloat phiRad = g_phi * PI / 180.0f;

    GLfloat camX = g_distance * cos(thetaRad) * sin(phiRad);
    GLfloat camY = g_distance * cos(phiRad);
    GLfloat camZ = g_distance * sin(thetaRad) * sin(phiRad);
    
    gluLookAt(
        camX, camY, camZ,       
        0.0f, 0.0f, 0.0f, 
        0.0f, 1.0f, 0.0f        
    );
}

void renderScene() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    applyViewTransformations();
    setupLighting();
    
    if (g_shape == BEZIER_CURVE) {
        drawBezierCurve();
    } else if (g_shape == BEZIER_SURFACE) {
        drawBezierSurface();
    } else {
        drawQuadrics();
    }
    
    // VẼ CHÚ THÍCH OVERLAY
    drawInstructions();

    glutSwapBuffers();
}

void keyboard(unsigned char key, int x, int y) {
    switch (key) {
        case '1': g_shape = CYLINDER; break;
        case '2': g_shape = CONE; break;
        case '3': g_shape = SPHERE; break;
        case '4': g_shape = ELLIPSOID; break;
        case '5': g_shape = TOROID; break;
        case '6': g_shape = BEZIER_CURVE; break;
        case '7': g_shape = BEZIER_SURFACE; break;
        
        case 27: exit(0);
    }
    glutPostRedisplay();
}

void specialKeys(int key, int x, int y) {
    const GLfloat angle_step = 5.0f;
    
    switch (key) {
        case GLUT_KEY_UP: g_phi -= angle_step; break;
        case GLUT_KEY_DOWN: g_phi += angle_step; break;
        case GLUT_KEY_LEFT: g_theta -= angle_step; break;
        case GLUT_KEY_RIGHT: g_theta += angle_step; break;
    }
    
    // Normalize cả hai góc để quay vô tận
    g_theta = fmod(g_theta, 360.0f);
    if (g_theta < 0) g_theta += 360.0f;
    
    g_phi = fmod(g_phi, 360.0f);
    if (g_phi < 0) g_phi += 360.0f;
    
    glutPostRedisplay();
}

void initGL() {
    glClearColor(g_background_color[0], g_background_color[1], g_background_color[2], 1.0f); 
    glEnable(GL_DEPTH_TEST);              
    glEnable(GL_COLOR_MATERIAL); 
    glShadeModel(GL_SMOOTH); 
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutCreateWindow("LAB 5 - Curves and Surfaces");

    initGL();
    
    glutDisplayFunc(renderScene);
    glutKeyboardFunc(keyboard);   
    glutSpecialFunc(specialKeys);

    cout << "--- LAB 5: DUONG/MAT CONG & MAT TRON XOAY ---" << endl;
    cout << "Su dung phím mũi tên để quan sát vật thể.\n";
    cout << "------------------------------------------" << endl;

    glutMainLoop();
    return 0;
}