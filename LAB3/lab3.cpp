#include <GL/glut.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <iomanip> // Dùng cho cout

using namespace std;

// --- Định nghĩa các hằng số và cấu trúc ---
const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;
const float PI = 3.14159265358979323846f;

// Trạng thái chương trình
enum State { NONE, TRANSLATE, SCALE, ROTATE, REFLECT_LINE };
State g_state = NONE;

struct Point {
    double x, y;
};

// --- Dữ liệu đầu vào: Tam giác ABC ---
// Đỉnh A(100, 100), B(200, 300), C(300, 100)
vector<Point> g_original_triangle = {
    {100.0, 100.0},
    {200.0, 300.0},
    {300.0, 100.0}
};

// Dữ liệu hình ảnh (Image) sau biến đổi
vector<Point> g_transformed_triangle;

// Dữ liệu thu thập từ chuột (Tham số biến đổi)
vector<Point> g_input_points;

// --- Tham số biến đổi hiện tại ---
double g_tx = 0.0, g_ty = 0.0;     // Translation vector (Tịnh tiến)
double g_sx = 1.5, g_sy = 1.5;     // Scaling factors (Tỉ lệ)
double g_angle = 45.0;             // Rotation angle (Quay)
double g_cx = 0.0, g_cy = 0.0;     // Center (Tâm tỉ lệ/quay)
double g_line_a = 0.0, g_line_b = 0.0; // Reflection line y = ax + b

// -------------------------------------------------------------
//                          CÁC PHÉP BIẾN ĐỔI 2D (Sử dụng Ma trận)
// -------------------------------------------------------------

// Áp dụng ma trận biến đổi M lên một điểm P(x, y)
Point applyMatrix(const Point& p, const float M[3][3]) {
    double newX = M[0][0] * p.x + M[0][1] * p.y + M[0][2] * 1.0;
    double newY = M[1][0] * p.x + M[1][1] * p.y + M[1][2] * 1.0;
    
    return {newX, newY};
}

// Hàm khởi tạo ma trận đồng nhất (Identity Matrix)
void identityMatrix(float M[3][3]) {
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            M[i][j] = (i == j) ? 1.0f : 0.0f;
        }
    }
}

// -----------------------------------
// 1. Tịnh tiến (Translation)
// -----------------------------------
void translateMatrix(float M[3][3], double tx, double ty) {
    identityMatrix(M);
    M[0][2] = tx; // Tx
    M[1][2] = ty; // Ty
}

// -----------------------------------
// 2. Tỉ lệ với tâm (Scaling)
// -----------------------------------
void scaleMatrix(float M[3][3], double sx, double sy, double cx, double cy) {
    // T = T(-cx, -cy) * S(sx, sy) * T(cx, cy)
    identityMatrix(M);
    
    // Scaling
    M[0][0] = sx;
    M[1][1] = sy;
    
    // Tịnh tiến kết hợp
    M[0][2] = cx * (1 - sx);
    M[1][2] = cy * (1 - sy);
}

// -----------------------------------
// 3. Quay với tâm (Rotation)
// -----------------------------------
void rotationMatrix(float M[3][3], double angleDeg, double cx, double cy) {
    // T = T(-cx, -cy) * R(theta) * T(cx, cy)
    double theta = angleDeg * PI / 180.0;
    double cosT = cos(theta);
    double sinT = sin(theta);

    identityMatrix(M);

    // Rotation
    M[0][0] = cosT;
    M[0][1] = -sinT;
    M[1][0] = sinT;
    M[1][1] = cosT;

    // Tịnh tiến kết hợp
    M[0][2] = cx * (1 - cosT) + cy * sinT;
    M[1][2] = cy * (1 - cosT) - cx * sinT;
}

// -----------------------------------
// 4. Đối xứng qua đường thẳng y = ax + b
// -----------------------------------
void reflectLineMatrix(float M[3][3], double a, double b) {
    // Công thức ma trận đối xứng phức tạp, thường tính bằng T(-0,-b) * R(-theta) * ReflectionX * R(theta) * T(0, b)
    // Hoặc sử dụng công thức trực tiếp cho đường thẳng y = ax + b.

    double a2 = a * a;
    double b2 = b * b;
    double one_plus_a2 = 1 + a2;

    identityMatrix(M);

    // Ma trận phản chiếu R(a, b)
    M[0][0] = (1 - a2) / one_plus_a2;
    M[0][1] = (2 * a) / one_plus_a2;
    M[0][2] = (-2 * a * b) / one_plus_a2;
    
    M[1][0] = (2 * a) / one_plus_a2;
    M[1][1] = (a2 - 1) / one_plus_a2;
    M[1][2] = (2 * b) / one_plus_a2;
    
    M[2][2] = 1.0f; // Vẫn giữ 1
}


// -------------------------------------------------------------
//                          ÁP DỤNG VÀ VẼ
// -------------------------------------------------------------

void applyTransformation() {
    g_transformed_triangle.clear();
    float M[3][3];
    
    // Khởi tạo ma trận biến đổi dựa trên trạng thái
    switch (g_state) {
        case TRANSLATE:
            translateMatrix(M, g_tx, g_ty);
            cout << "Thuc hien Tinh tien (Tx=" << g_tx << ", Ty=" << g_ty << ")" << endl;
            break;
        case SCALE:
            scaleMatrix(M, g_sx, g_sy, g_cx, g_cy);
            cout << "Thuc hien Ti le (Sx=" << g_sx << ", Sy=" << g_sy << ") tam (" << g_cx << ", " << g_cy << ")" << endl;
            break;
        case ROTATE:
            rotationMatrix(M, g_angle, g_cx, g_cy);
            cout << "Thuc hien Quay (" << g_angle << " do) tam (" << g_cx << ", " << g_cy << ")" << endl;
            break;
        case REFLECT_LINE:
            reflectLineMatrix(M, g_line_a, g_line_b);
            cout << "Thuc hien Doi xung qua y = " << g_line_a << "x + " << g_line_b << endl;
            break;
        case NONE:
            identityMatrix(M);
            break;
    }

    // Áp dụng ma trận lên từng đỉnh của tam giác gốc
    for (const auto& p : g_original_triangle) {
        g_transformed_triangle.push_back(applyMatrix(p, M));
    }
}

void drawTriangle(const vector<Point>& triangle, float r, float g, float b) {
    glColor3f(r, g, b);
    glBegin(GL_LINE_LOOP);
    for (const auto& p : triangle) {
        glVertex2d(p.x, p.y);
    }
    glEnd();
}

void renderScene() {
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    // 1. Vẽ Tam giác gốc (ABC) - Màu đỏ
    drawTriangle(g_original_triangle, 1.0f, 0.0f, 0.0f);
    
    // 2. Áp dụng phép biến đổi và vẽ Hình ảnh (A'B'C') - Màu xanh lá
    applyTransformation();
    drawTriangle(g_transformed_triangle, 0.0f, 0.8f, 0.0f);

    // 3. Vẽ đường thẳng đối xứng (nếu ở chế độ REFLECT_LINE)
    if (g_state == REFLECT_LINE && g_input_points.size() >= 2) {
        glColor3f(0.0f, 0.0f, 1.0f); // Màu xanh dương cho đường thẳng
        glBegin(GL_LINES);
            // Sử dụng 2 điểm đầu vào để vẽ đường thẳng
            glVertex2d(g_input_points[0].x, g_input_points[0].y);
            glVertex2d(g_input_points[1].x, g_input_points[1].y);
        glEnd();
    }
    
    // 4. Vẽ Tâm (nếu ở chế độ SCALE hoặc ROTATE)
    if ((g_state == SCALE || g_state == ROTATE) && g_input_points.size() >= 1) {
        glColor3f(0.8f, 0.8f, 0.0f); // Màu vàng
        glPointSize(5.0f);
        glBegin(GL_POINTS);
            glVertex2d(g_cx, g_cy);
        glEnd();
    }

    glutSwapBuffers();
}

// -------------------------------------------------------------
//                          XỬ LÝ CHUỘT VÀ BÀN PHÍM
// -------------------------------------------------------------

// Tính toán tham số đường thẳng y = ax + b từ 2 điểm
void calculateLineParams(const Point& p1, const Point& p2) {
    if (abs(p1.x - p2.x) < 1e-6) { // Đường thẳng đứng (x = const)
        g_line_a = 1e6; // Giá trị lớn (để mô phỏng vô cùng)
        g_line_b = -g_line_a * p1.x;
    } else {
        g_line_a = (p2.y - p1.y) / (p2.x - p1.x);
        g_line_b = p1.y - g_line_a * p1.x;
    }
}

void mouse(int button, int mState, int x, int y) {
    // Chuyển đổi tọa độ Y từ màn hình sang OpenGL
    y = WINDOW_HEIGHT - y; 
    Point click = {(double)x, (double)y};

    if (button == GLUT_LEFT_BUTTON && mState == GLUT_DOWN) {
        g_input_points.push_back(click);
        
        switch (g_state) {
            case TRANSLATE:
                // Cần 2 điểm (start point, end point) để xác định vector tịnh tiến
                if (g_input_points.size() == 2) {
                    g_tx = g_input_points[1].x - g_input_points[0].x;
                    g_ty = g_input_points[1].y - g_input_points[0].y;
                    g_input_points.clear();
                    glutPostRedisplay();
                }
                break;

            case SCALE:
            case ROTATE:
                // Cần 1 điểm làm tâm (cx, cy)
                if (g_input_points.size() == 1) {
                    g_cx = click.x;
                    g_cy = click.y;
                    glutPostRedisplay();
                    
                    // Để nhập các tham số khác (góc quay/tỉ lệ), người dùng sẽ dùng bàn phím
                }
                break;

            case REFLECT_LINE:
                // Cần 2 điểm để xác định đường thẳng y = ax + b
                if (g_input_points.size() == 2) {
                    calculateLineParams(g_input_points[0], g_input_points[1]);
                    glutPostRedisplay();
                } else if (g_input_points.size() > 2) {
                    g_input_points.clear();
                    g_input_points.push_back(click);
                }
                break;

            default:
                g_input_points.clear();
                break;
        }
    }
}

void keyboard(unsigned char key, int x, int y) {
    // Reset tham số và trạng thái khi chuyển chế độ
    g_input_points.clear();
    g_tx = g_ty = 0.0; 
    g_sx = g_sy = 1.0; 
    g_angle = 0.0;
    g_cx = g_cy = 0.0;

    switch (key) {
        case 't': // Tịnh tiến (Translation)
        case 'T': g_state = TRANSLATE; cout << "\n--- Chon TRANSLATE: Click 2 diem de xac dinh vector (diem cu -> diem moi)." << endl; break;
        
        case 's': // Tỉ lệ (Scaling)
        case 'S': g_state = SCALE; 
            cout << "\n--- Chon SCALE: Click 1 diem lam TAM ti le. (Sx=" << g_sx << ", Sy=" << g_sy << ")" << endl; 
            // Đặt các tham số tỉ lệ mặc định (đã được định nghĩa ở trên)
            g_sx = 1.5; g_sy = 1.5;
            break;
            
        case 'r': // Quay (Rotation)
        case 'R': g_state = ROTATE; 
            cout << "\n--- Chon ROTATE: Click 1 diem lam TAM quay. (Goc=" << g_angle << " do)" << endl; 
            // Đặt góc quay mặc định
            g_angle = 45.0;
            break;
            
        case 'd': // Đối xứng (Reflection)
        case 'D': g_state = REFLECT_LINE; 
            cout << "\n--- Chon REFLECT: Click 2 diem de xac dinh duong thang y=ax+b." << endl; 
            break;

        case 'z': // Reset về trạng thái gốc
        case 'Z': g_state = NONE; break; 

        case 27: // ESC
            exit(0);
    }
    glutPostRedisplay();
}


void initGL() {
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f); // Nền trắng
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // Thiết lập hệ tọa độ 2D
    gluOrtho2D(0, WINDOW_WIDTH, 0, WINDOW_HEIGHT);
    glMatrixMode(GL_MODELVIEW);
    
    // Khởi tạo tam giác sau biến đổi
    g_transformed_triangle = g_original_triangle;
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutCreateWindow("LAB 3 - 2D Transformations (Homogeneous)");

    initGL();
    
    glutDisplayFunc(renderScene);
    glutMouseFunc(mouse);
    glutKeyboardFunc(keyboard);

    cout << "--- LAB 3: PHEP BIEN DOI 2D (Toa do dong nhat) ---" << endl;
    cout << "Chon che do: [T]inh tien, [S]cale, [R]otate, [D]oi xung." << endl;
    cout << "---------------------------------------------------" << endl;

    glutMainLoop();
    return 0;
}