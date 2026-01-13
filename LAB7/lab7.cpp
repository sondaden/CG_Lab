#include <GL/glut.h>
#include <iostream>
#include <cmath>
#include <string>

using namespace std;

// --- Định nghĩa các hằng số và cấu trúc ---
const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;
const float PI = 3.14159265358979323846f;

// Trạng thái chương trình
enum ShadingModel { FLAT_LAMBERT, GOURAUD, PHONG_SIMULATED };
ShadingModel g_shading = FLAT_LAMBERT; 

// Tham số camera/view (Giữ từ Lab 6)
GLfloat g_theta = 30.0f;     
GLfloat g_phi = 45.0f;       
GLfloat g_distance = 5.0f;   

// --- Ánh sáng và Vật liệu ---
GLfloat g_light_pos[] = {1.0, 1.0, 1.0, 0.0}; // Ánh sáng định hướng (Directional Light)

GLfloat g_background_color[] = {0.8f, 0.8f, 0.8f}; // Màu nền xám nhạt

void setupLighting() {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    
    // Đặt vị trí ánh sáng
    glLightfv(GL_LIGHT0, GL_POSITION, g_light_pos);
    
    // Cài đặt ánh sáng Ambient cơ bản
    GLfloat ambient[] = {0.2, 0.2, 0.2, 1.0};
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
}

void setMaterialColor(float r, float g, float b) {
    // Vật liệu có tính chất khuếch tán (Diffuse) màu xanh lá
    GLfloat ambient[] = {r*0.2f, g*0.2f, b*0.2f, 1.0f};
    GLfloat diffuse[] = {r, g, b, 1.0f};
    GLfloat specular[] = {1.0f, 1.0f, 1.0f, 1.0f}; // Ánh sáng phản xạ (Specular) màu trắng
    GLfloat shininess = 50.0f; // Độ bóng (Shininess)
    
    glMaterialfv(GL_FRONT, GL_AMBIENT, ambient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT, GL_SHININESS, shininess);
}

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

    glColor3f(0.0f, 0.0f, 0.0f); // Màu đen cho chữ

    // Vị trí bắt đầu (Góc trên bên trái)
    float startX = 10.0f;
    float startY = WINDOW_HEIGHT - 20.0f;
    float lineHeight = 18.0f;

    string currentModel;
    switch (g_shading) {
        case FLAT_LAMBERT: currentModel = "1. Lambert (To bong hang / FLAT)"; break;
        case GOURAUD: currentModel = "2. Gouraud (Noi suy dinh / SMOOTH)"; break;
        case PHONG_SIMULATED: currentModel = "3. Phong (Noi suy vector phap tuyen - Sim)"; break;
    }

    renderBitmapString(startX, startY, GLUT_BITMAP_HELVETICA_12, "LAB 7: THUAT TOAN TO BONG");
    renderBitmapString(startX, startY - 1 * lineHeight, GLUT_BITMAP_HELVETICA_12, "------------------------------------");
    renderBitmapString(startX, startY - 2 * lineHeight, GLUT_BITMAP_HELVETICA_12, "MODEL HIEN TAI:");
    renderBitmapString(startX, startY - 3 * lineHeight, GLUT_BITMAP_HELVETICA_12, currentModel);
    renderBitmapString(startX, startY - 5 * lineHeight, GLUT_BITMAP_HELVETICA_12, "NHAP PHIM 1-3 DE CHON THUAT TOAN");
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
//                          HÀM TÔ BÓNG VÀ VẼ HÌNH CẦU
// -------------------------------------------------------------

void applyShadingModel() {
    // 7.1. Tô bóng hằng (Lambert / FLAT Shading)
    if (g_shading == FLAT_LAMBERT) {
        // FLAT Shading: Màu được tính một lần trên mỗi đa giác
        glShadeModel(GL_FLAT); 
        // Lambert là mô hình chỉ dùng Diffuse, ta mô phỏng bằng cách set Specular = 0
        GLfloat zero_specular[] = {0.0, 0.0, 0.0, 1.0};
        glMaterialfv(GL_FRONT, GL_SPECULAR, zero_specular);
        
    } 
    // 7.2. Tô bóng nội suy Gouraud (SMOOTH Shading)
    else if (g_shading == GOURAUD) {
        // SMOOTH Shading: Màu được nội suy trên mỗi đỉnh
        glShadeModel(GL_SMOOTH); 
        // Gouraud thường không có thành phần Specular sắc nét
        GLfloat low_shininess[] = {10.0f};
        glMaterialf(GL_FRONT, GL_SHININESS, low_shininess[0]);
        
    } 
    // 7.3. Tô bóng nội suy Phong (Mô phỏng bằng SMOOTH)
    else if (g_shading == PHONG_SIMULATED) {
        // OpenGL không hỗ trợ Phong Shading trực tiếp.
        // Ta mô phỏng Phong Shading bằng cách sử dụng SMOOTH Shading (Gouraud) 
        // nhưng với Specular và Shininess cao, vì Phong tính Specular trên mỗi pixel.
        glShadeModel(GL_SMOOTH); 
        GLfloat high_specular[] = {1.0, 1.0, 1.0, 1.0};
        GLfloat high_shininess[] = {100.0f};
        glMaterialfv(GL_FRONT, GL_SPECULAR, high_specular);
        glMaterialf(GL_FRONT, GL_SHININESS, high_shininess[0]);
    }
}

void drawSceneObject() {
    applyShadingModel();
    setMaterialColor(0.2f, 0.7f, 0.2f); // Màu xanh lá cho vật thể

    // Vẽ hình cầu (Sphere) làm vật thể mẫu
    GLUquadricObj *quadric = gluNewQuadric();
    gluQuadricDrawStyle(quadric, GLU_FILL); 
    gluQuadricNormals(quadric, GLU_SMOOTH); // Cần normals cho ánh sáng
    
    // Vẽ hình cầu với độ phân giải cao để thấy rõ hiệu ứng tô bóng
    gluSphere(quadric, 1.0, 64, 64); 

    gluDeleteQuadric(quadric);
}

// -------------------------------------------------------------
//                          HÀM QUAN SÁT VÀ HIỂN THỊ
// -------------------------------------------------------------

void applyViewTransformations() {
    // Đặt phép chiếu (Perspective)
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (GLfloat)WINDOW_WIDTH / (GLfloat)WINDOW_HEIGHT, 0.1, 100.0);

    // Đặt camera
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Tính toán vị trí camera từ g_theta và g_phi
    GLfloat thetaRad = g_theta * PI / 180.0f;
    GLfloat phiRad = g_phi * PI / 180.0f;

    GLfloat camX = g_distance * cos(thetaRad) * sin(phiRad);
    GLfloat camY = g_distance * cos(phiRad);
    GLfloat camZ = g_distance * sin(thetaRad) * sin(phiRad);
    
    gluLookAt(
        camX, camY, camZ,       
        0.0f, 0.0f, 0.0f, // Hướng nhìn vào gốc
        0.0f, 1.0f, 0.0f        
    );
}

void renderScene() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    applyViewTransformations();
    setupLighting();
    
    // Vẽ vật thể và áp dụng mô hình tô bóng
    drawSceneObject();
    
    // VẼ CHÚ THÍCH OVERLAY
    drawInstructions();

    glutSwapBuffers();
}

// -------------------------------------------------------------
//                          XỬ LÝ TƯƠNG TÁC
// -------------------------------------------------------------

void keyboard(unsigned char key, int x, int y) {
    switch (key) {
        case '1': g_shading = FLAT_LAMBERT; break;
        case '2': g_shading = GOURAUD; break;
        case '3': g_shading = PHONG_SIMULATED; break;
        
        case 27: exit(0);
    }
    glutPostRedisplay();
}

void specialKeys(int key, int x, int y) {
    // Phím mũi tên để xoay camera
    const GLfloat angle_step = 5.0f;
    
    switch (key) {
        case GLUT_KEY_UP: g_phi -= angle_step; break;
        case GLUT_KEY_DOWN: g_phi += angle_step; break;
        case GLUT_KEY_LEFT: g_theta -= angle_step; break;
        case GLUT_KEY_RIGHT: g_theta += angle_step; break;
    }
    g_theta = fmod(g_theta, 360.0f);
    glutPostRedisplay();
}

void initGL() {
    glClearColor(g_background_color[0], g_background_color[1], g_background_color[2], 1.0f); 
    glEnable(GL_DEPTH_TEST);              
    glEnable(GL_COLOR_MATERIAL); 
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutCreateWindow("LAB 7 - Shading Algorithms");

    initGL();
    
    glutDisplayFunc(renderScene);
    glutKeyboardFunc(keyboard);   
    glutSpecialFunc(specialKeys);

    cout << "--- LAB 7: THUAT TOAN TO BONG ---" << endl;
    cout << "Chon thuat toan (1: Lambert, 2: Gouraud, 3: Phong)." << endl;
    cout << "------------------------------------------" << endl;

    glutMainLoop();
    return 0;
}