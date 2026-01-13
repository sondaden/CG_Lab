#include <GL/glut.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <string> // Thêm thư viện string

using namespace std;

// --- Định nghĩa các hằng số và cấu trúc (Giữ nguyên) ---
const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;
const float PI = 3.14159265358979323846f;

enum ProjectionType { PERSPECTIVE, ORTHOGRAPHIC };
ProjectionType g_proj_type = PERSPECTIVE;

// --- Tham số quan sát (Viewing Parameters) ---
GLfloat g_theta = 20.0f;     // Góc quay quanh trục Y (Horizontal)
GLfloat g_phi = 15.0f;       // Góc quay quanh trục X (Vertical)
GLfloat g_distance = 5.0f;   // Khoảng cách camera (Zoom/Điểm nhìn)
GLfloat g_scale = 1.0f;      // Phóng to/Thu nhỏ vật thể

const GLfloat LOOK_AT_X = 0.0f;
const GLfloat LOOK_AT_Y = 0.0f;
const GLfloat LOOK_AT_Z = 0.0f;

// -------------------------------------------------------------
//                          DỮ LIỆU VẬT THỂ (KHỐI LẬP PHƯƠNG)
// -------------------------------------------------------------

// Tọa độ 8 đỉnh
const GLfloat vertices[8][3] = {
    {-0.5, -0.5, 0.5}, {-0.5, 0.5, 0.5}, {0.5, 0.5, 0.5}, {0.5, -0.5, 0.5},
    {-0.5, -0.5, -0.5}, {-0.5, 0.5, -0.5}, {0.5, 0.5, -0.5}, {0.5, -0.5, -0.5}
};

void quad(int a, int b, int c, int d, float r, float g, float bb) {
    glColor3f(r, g, bb);
    glBegin(GL_QUADS);
        glVertex3fv(vertices[a]);
        glVertex3fv(vertices[b]);
        glVertex3fv(vertices[c]);
        glVertex3fv(vertices[d]);
    glEnd();
}

void colorCube() {
    // Đã sửa thứ tự đỉnh để Back-face culling hoạt động đúng (CCW)
    quad(0, 3, 2, 1, 1.0, 0.0, 0.0);    // Front face (Red)
    quad(4, 5, 6, 7, 0.0, 1.0, 1.0);    // Back face (Cyan)
    quad(3, 7, 6, 2, 0.0, 1.0, 0.0);    // Top face (Green)
    quad(0, 4, 7, 3, 1.0, 0.0, 1.0);    // Left face (Magenta)
    quad(1, 2, 6, 5, 0.0, 0.0, 1.0);    // Right face (Blue)
    quad(0, 1, 5, 4, 1.0, 1.0, 0.0);    // Bottom face (Yellow)
}

// -------------------------------------------------------------
//                          HÀM VẼ CHÚ THÍCH (MỚI)
// -------------------------------------------------------------

void renderBitmapString(float x, float y, void *font, const string& str) {
    glRasterPos2f(x, y);
    for (char c : str) {
        glutBitmapCharacter(font, c);
    }
}

void drawInstructions() {
    // Chuyển sang chế độ 2D Overlay (Phép chiếu Orthographic tạm thời)
    glMatrixMode(GL_PROJECTION);
    glPushMatrix(); // Lưu trạng thái ma trận Projection hiện tại
    glLoadIdentity();
    // Thiết lập hệ tọa độ 2D (0,0 ở góc dưới trái, WINDOW_WIDTH, WINDOW_HEIGHT ở góc trên phải)
    gluOrtho2D(0, WINDOW_WIDTH, 0, WINDOW_HEIGHT); 

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix(); // Lưu trạng thái ma trận Modelview hiện tại
    glLoadIdentity();

    // Tắt kiểm tra chiều sâu để chú thích luôn hiển thị trên cùng
    glDisable(GL_DEPTH_TEST); 
    
    glColor3f(0.0f, 0.0f, 0.0f); // Màu đen cho chữ

    // Vị trí bắt đầu (Góc trên bên trái, cách mép 10px)
    float startX = 10.0f;
    float startY = WINDOW_HEIGHT - 20.0f;
    float lineHeight = 20.0f;

    // Chú thích
    renderBitmapString(startX, startY, GLUT_BITMAP_HELVETICA_12, "LAB 4: VIEWING CONTROL");
    renderBitmapString(startX, startY - 1 * lineHeight, GLUT_BITMAP_HELVETICA_12, "--------------------------------");
    renderBitmapString(startX, startY - 2 * lineHeight, GLUT_BITMAP_HELVETICA_12, "QUAY (CAMERA): ^ (Len), V (Xuong), < (Trai), > (Phai)");
    renderBitmapString(startX, startY - 3 * lineHeight, GLUT_BITMAP_HELVETICA_12, "ZOOM (DISTANCE): LMB (Zoom ra), RMB (Zoom vao)");
    renderBitmapString(startX, startY - 4 * lineHeight, GLUT_BITMAP_HELVETICA_12, "CHIEU: P (Phoi canh), O (Song song)");
    renderBitmapString(startX, startY - 5 * lineHeight, GLUT_BITMAP_HELVETICA_12, "SCALE: '+' (Phong to), '-' (Thu nho)");
    renderBitmapString(startX, startY - 6 * lineHeight, GLUT_BITMAP_HELVETICA_12, "ESC: Thoat");


    // Khôi phục trạng thái ma trận 3D
    glEnable(GL_DEPTH_TEST); 
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}


void applyViewTransformations() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    if (g_proj_type == PERSPECTIVE) {
        gluPerspective(60.0, (GLfloat)WINDOW_WIDTH / (GLfloat)WINDOW_HEIGHT, 0.1, 100.0);
    } else {
        GLfloat ratio = (GLfloat)WINDOW_WIDTH / (GLfloat)WINDOW_HEIGHT;
        glOrtho(-3.0 * ratio, 3.0 * ratio, -3.0, 3.0, 0.1, 100.0);
    }

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    GLfloat thetaRad = g_theta * PI / 180.0f;
    GLfloat phiRad = g_phi * PI / 180.0f;

    GLfloat camX = g_distance * cos(thetaRad) * sin(phiRad);
    GLfloat camY = g_distance * cos(phiRad);
    GLfloat camZ = g_distance * sin(thetaRad) * sin(phiRad);
    
    gluLookAt(
        camX, camY, camZ,       
        LOOK_AT_X, LOOK_AT_Y, LOOK_AT_Z, 
        0.0f, 1.0f, 0.0f        
    );
}

void renderScene() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // 1. Áp dụng Phép chiếu và Phép quan sát
    applyViewTransformations();

    // 2. Phóng to/thu nhỏ vật thể
    glScalef(g_scale, g_scale, g_scale); 

    // 3. Vẽ vật thể
    colorCube();

    // 4. VẼ CHÚ THÍCH (Overlay)
    drawInstructions();

    glutSwapBuffers();
}

// -------------------------------------------------------------
//                          XỬ LÝ TƯƠNG TÁC (Giữ nguyên)
// -------------------------------------------------------------

void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    // Cập nhật tỷ lệ khung hình
    glutPostRedisplay();
}

void specialKeys(int key, int x, int y) {
    const GLfloat angle_step = 5.0f;
    
    switch (key) {
        case GLUT_KEY_UP: g_phi -= angle_step; if (g_phi < 5.0f) g_phi = 5.0f; break;
        case GLUT_KEY_DOWN: g_phi += angle_step; if (g_phi > 175.0f) g_phi = 175.0f; break;
        case GLUT_KEY_LEFT: g_theta -= angle_step; break;
        case GLUT_KEY_RIGHT: g_theta += angle_step; break;
    }
    g_theta = fmod(g_theta, 360.0f);
    
    glutPostRedisplay();
}

void keyboard(unsigned char key, int x, int y) {
    const GLfloat scale_step = 0.1f;
    
    switch (key) {
        case 'p': case 'P': g_proj_type = PERSPECTIVE; break;
        case 'o': case 'O': g_proj_type = ORTHOGRAPHIC; break;
        case '+': g_scale += scale_step; break;
        case '-': g_scale -= scale_step; if (g_scale < 0.1f) g_scale = 0.1f; break;
        case 27: exit(0);
    }
    glutPostRedisplay();
}

void mouse(int button, int mState, int x, int y) {
    const GLfloat zoom_step = 0.5f;

    if (mState == GLUT_DOWN) {
        if (button == GLUT_LEFT_BUTTON) { g_distance += zoom_step; } 
        else if (button == GLUT_RIGHT_BUTTON) { g_distance -= zoom_step; if (g_distance < 1.0f) g_distance = 1.0f; }
    }
    
    glutPostRedisplay();
}


void initGL() {
    glClearColor(0.8f, 0.8f, 0.8f, 1.0f); 
    glEnable(GL_DEPTH_TEST);              
    glEnable(GL_CULL_FACE);               
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutCreateWindow("LAB 4 - 3D Viewing Transformations");

    initGL();
    
    glutDisplayFunc(renderScene);
    glutReshapeFunc(reshape);
    glutSpecialFunc(specialKeys); 
    glutKeyboardFunc(keyboard);   
    glutMouseFunc(mouse);         

    cout << "--- LAB 4: PHEP QUAN SAT VAT THE 3D ---" << endl;
    cout << "------------------------------------------" << endl;

    glutMainLoop();
    return 0;
}