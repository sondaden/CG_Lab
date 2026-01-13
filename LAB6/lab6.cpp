#include <GL/glut.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>

using namespace std;

// --- Định nghĩa các hằng số và cấu trúc ---
const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;

// Trạng thái chương trình
enum Algorithm { BACK_FACE, DEPTH_BUFFER, DEPTH_SORTING };
Algorithm g_algorithm = BACK_FACE;

// Tham số camera/view
GLfloat g_theta = 30.0f;     
GLfloat g_phi = 45.0f;       
GLfloat g_distance = 5.0f;   

// --- Dữ liệu Khối lập phương ---
const GLfloat vertices[8][3] = {
    {-0.5, -0.5, 0.5}, {0.5, -0.5, 0.5}, {0.5, 0.5, 0.5}, {-0.5, 0.5, 0.5},
    {-0.5, -0.5, -0.5}, {0.5, -0.5, -0.5}, {0.5, 0.5, -0.5}, {-0.5, 0.5, -0.5}
};

// Định nghĩa 6 mặt (CW/CCW quan trọng cho Back-face culling)
const int faces[6][4] = {
    {0, 3, 2, 1}, // Front (Red)
    {4, 5, 6, 7}, // Back (Cyan)
    {3, 7, 6, 2}, // Top (Green)
    {0, 4, 5, 1}, // Bottom (Yellow)
    {1, 2, 6, 5}, // Right (Blue)
    {0, 4, 7, 3}  // Left (Magenta)
};

// Màu cho 6 mặt
const GLfloat colors[6][3] = {
    {1.0, 0.0, 0.0}, {0.0, 1.0, 1.0}, {0.0, 1.0, 0.0},
    {1.0, 1.0, 0.0}, {0.0, 0.0, 1.0}, {1.0, 0.0, 1.0}
};

// -------------------------------------------------------------
//                          CÁC HÀM VẼ CƠ BẢN
// -------------------------------------------------------------

void quad(int index) {
    glColor3fv(colors[index]);
    glBegin(GL_QUADS);
        glVertex3fv(vertices[faces[index][0]]);
        glVertex3fv(vertices[faces[index][1]]);
        glVertex3fv(vertices[faces[index][2]]);
        glVertex3fv(vertices[faces[index][3]]);
    glEnd();
}

// -------------------------------------------------------------
//                          6.1. THUẬT TOÁN BACK-FACE CULLING
// -------------------------------------------------------------
void drawBackFaceCulling() {
    // Kích hoạt tính năng Back-face culling
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK); // Loại bỏ mặt sau
    glFrontFace(GL_CCW); // Định nghĩa mặt trước là ngược chiều kim đồng hồ (CCW)
    
    // Vẽ khối lập phương
    for (int i = 0; i < 6; ++i) {
        quad(i);
    }
    
    glDisable(GL_CULL_FACE); // Tắt culling sau khi vẽ
}

// -------------------------------------------------------------
//                          6.2. THUẬT TOÁN DEPTH-BUFFER (Z-BUFFER)
// -------------------------------------------------------------
void drawDepthBuffer() {
    // Thao tác này thường được thực hiện trong hàm initGL, 
    // nhưng ta gọi ở đây để minh họa rõ ràng
    glEnable(GL_DEPTH_TEST); 
    
    // Đảm bảo không có culling ảnh hưởng
    glDisable(GL_CULL_FACE); 

    // Vẽ khối lập phương
    for (int i = 0; i < 6; ++i) {
        quad(i);
    }
    
    // KHÔNG TẮT GL_DEPTH_TEST: nó cần hoạt động liên tục trong Modelview
}

// -------------------------------------------------------------
//                          6.3. THUẬT TOÁN DEPTH-SORTING (PAINTER'S ALGORITHM)
// -------------------------------------------------------------

// Cấu trúc để lưu trữ thông tin mặt
struct Face {
    int index;
    GLfloat avgZ;
};

// Hàm so sánh cho thuật toán sắp xếp (sắp xếp từ xa đến gần)
bool compareFaces(const Face& a, const Face& b) {
    return a.avgZ > b.avgZ; // Sắp xếp theo Z giảm dần (xa -> gần)
}

void drawDepthSorting() {
    // Tắt Z-Buffer (đây là thuật toán thay thế)
    glDisable(GL_DEPTH_TEST); 
    glDisable(GL_CULL_FACE); 

    vector<Face> faces_to_draw;
    
    // 1. Tính toán Z trung bình cho mỗi mặt
    for (int i = 0; i < 6; ++i) {
        GLfloat sumZ = 0.0f;
        // Tính Z trung bình của 4 đỉnh
        for (int j = 0; j < 4; ++j) {
            sumZ += vertices[faces[i][j]][2]; // Lấy tọa độ Z
        }
        faces_to_draw.push_back({i, sumZ / 4.0f});
    }

    // 2. Sắp xếp các mặt từ xa đến gần
    // Lưu ý: Thuật toán Depth Sorting thực tế phức tạp hơn (cần chuyển tọa độ sang hệ Camera
    // và xử lý các trường hợp chồng lấn/xuyên thủng). Ở đây ta chỉ mô phỏng bằng Z trung bình.
    sort(faces_to_draw.begin(), faces_to_draw.end(), compareFaces);

    // 3. Vẽ các mặt theo thứ tự đã sắp xếp (xa trước, gần sau)
    for (const auto& face : faces_to_draw) {
        quad(face.index);
    }
}

// -------------------------------------------------------------
//                          HÀM QUAN SÁT VÀ HIỂN THỊ
// -------------------------------------------------------------

void applyViewTransformations() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (GLfloat)WINDOW_WIDTH / (GLfloat)WINDOW_HEIGHT, 0.1, 100.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Tính toán vị trí camera (Giữ nguyên từ Lab 4)
    GLfloat PI = 3.14159265358979323846f;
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
    // Luôn xóa Color Buffer. Xóa Depth Buffer nếu dùng Z-Buffer.
    if (g_algorithm == DEPTH_BUFFER) {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    } else {
        glClear(GL_COLOR_BUFFER_BIT);
    }

    applyViewTransformations();

    // VẼ VẬT THỂ DỰA TRÊN THUẬT TOÁN ĐÃ CHỌN
    switch (g_algorithm) {
        case BACK_FACE:
            cout << "\rThuat toan: 6.1 Back-face Culling" << flush;
            drawBackFaceCulling();
            break;
        case DEPTH_BUFFER:
            cout << "\rThuat toan: 6.2 Depth Buffer (Z-Buffer)" << flush;
            drawDepthBuffer();
            break;
        case DEPTH_SORTING:
            cout << "\rThuat toan: 6.3 Depth Sorting (Painter)" << flush;
            drawDepthSorting();
            break;
    }

    glutSwapBuffers();
}

// -------------------------------------------------------------
//                          XỬ LÝ TƯƠNG TÁC
// -------------------------------------------------------------

void keyboard(unsigned char key, int x, int y) {
    // Tắt các thuật toán khác khi chuyển chế độ
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    
    switch (key) {
        case '1': g_algorithm = BACK_FACE; break;
        case '2': g_algorithm = DEPTH_BUFFER; break;
        case '3': g_algorithm = DEPTH_SORTING; break;
        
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
    glClearColor(0.8f, 0.8f, 0.8f, 1.0f); 
    // Mặc định BẬT Z-BUFFERING cho thuật toán 6.2
    glEnable(GL_DEPTH_TEST);              
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    // Cần GLUT_DEPTH để kích hoạt Depth Buffer
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH); 
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutCreateWindow("LAB 6 - Hidden Surface Removal");

    initGL();
    
    glutDisplayFunc(renderScene);
    glutKeyboardFunc(keyboard);   
    glutSpecialFunc(specialKeys);

    cout << "--- LAB 6: THUAT TOAN KHU KHUAT ---" << endl;
    cout << "Chon thuat toan:\n";
    cout << "1: Back-face Culling\n";
    cout << "2: Depth Buffer (Z-Buffer)\n";
    cout << "3: Depth Sorting (Painter's Algorithm)\n";
    cout << "------------------------------------------" << endl;

    glutMainLoop();
    return 0;
}